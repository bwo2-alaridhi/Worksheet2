#!/usr/bin/env python3
"""check_screen.py - reads the screen of the running OS and checks it.

QEMU is started by run_tests.sh with its monitor on a unix socket. Through
the monitor this script can:
  - read the video memory (xp /2000xh 0xb8000): 2000 cells of 16 bits,
    low byte = character, high byte = colour
  - press keys on the OS's keyboard (sendkey), which causes real keyboard
    interrupts in our OS, just like typing

Part 1: waits until the test kernel has drawn its screen, then checks the
        text and colours (Task 2 and Task 3).
Part 2: presses a key to start the terminal, types commands and checks
        what appears on the screen, and finally shuts the OS down.
"""
import re
import socket
import sys
import time

SOCK, OUT = sys.argv[1], sys.argv[2]
W, H = 80, 25


# ---------------------------------------------------------------- QEMU monitor

def connect():
    for _ in range(100):                      # wait up to 10 s for QEMU to start
        try:
            s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            s.connect(SOCK)
            s.settimeout(10)
            return s
        except OSError:
            time.sleep(0.1)
    sys.exit("could not connect to the QEMU monitor")


def read_prompt(s):
    data = b""
    while not data.rstrip().endswith(b"(qemu)"):
        chunk = s.recv(65536)
        if not chunk:                         # QEMU has closed the connection
            raise ConnectionError("qemu closed")
        data += chunk
    return data.decode(errors="replace")


def command(text):
    sock.sendall(text.encode() + b"\n")
    return read_prompt(sock)


def read_screen():
    cells = []
    for line in command("xp /2000xh 0xb8000").splitlines():
        line = re.sub(r"\x1b\[[0-9;]*[A-Za-z]", "", line)   # remove terminal codes
        m = re.match(r"^\s*([0-9a-f]+):(.*)$", line)
        if m:
            cells += [int(v, 16) for v in re.findall(r"0x([0-9a-f]+)", m.group(2))]
    chars = "".join(chr(c & 0xFF) if 32 <= (c & 0xFF) < 127 else " " for c in cells)
    return chars, [c >> 8 for c in cells]


def rows():
    chars, _ = read_screen()
    return [chars[y * W:(y + 1) * W].rstrip() for y in range(H)]


def wait_for(text, seconds=30):
    deadline = time.time() + seconds
    while time.time() < deadline:
        if text in read_screen()[0]:
            return True
        time.sleep(0.3)
    return False


# key names that QEMU's sendkey uses for characters that are not letters/digits
KEY_NAMES = {" ": "spc", "\n": "ret", "-": "minus", "=": "equal", ".": "dot",
             ",": "comma", "/": "slash", ";": "semicolon"}


def press(key):
    command("sendkey " + key)


def type_text(text, pause=0.03):
    # 0.03 s between keys is about 30 keys a second, faster than people type.
    # (With no pause at all, qemu's own sendkey queue can only hold about 30
    # keys and drops the rest before our OS ever sees them.)
    for ch in text:
        press(KEY_NAMES.get(ch, ch))
        time.sleep(pause)
    time.sleep(0.4)                           # give the OS time to react


# ---------------------------------------------------------------- results

results = []


def check(test_id, name, ok):
    results.append(bool(ok))
    print(f"{'PASS' if ok else 'FAIL'}  {test_id:<5} {name}")


def follows(lines, first, second):
    """True if a screen line equal to `first` is directly followed by `second`"""
    return any(lines[i] == first and lines[i + 1] == second for i in range(len(lines) - 1))


sock = connect()
read_prompt(sock)

# ================================================================ PART 1

wait_for("cursor ends here")
chars, attrs = read_screen()
with open(OUT, "w") as f:
    f.write("\n".join(chars[y * W:(y + 1) * W].rstrip() for y in range(H)) + "\n")


def text_at(x, y, n):
    return chars[y * W + x: y * W + x + n]


def attr_at(x, y):
    return attrs[y * W + x]


def has(x, y, text, attr=None):
    """True if text is at (x, y), and (optionally) every character has colour attr"""
    if text_at(x, y, len(text)) != text:
        return False
    if attr is not None:
        return all(attr_at(x + i, y) == attr for i in range(len(text)))
    return True


GREEN, GREY, YELLOW, WHITE_ON_BLUE = 0x0A, 0x07, 0x0E, 0x1F

print("==== Part 1 Task 2: C functions (tested by the kernel, results on the screen) ====")
for i, y in enumerate(range(3, 13), start=1):
    label = text_at(2, y, 24).strip()
    answer = text_at(27, y, 12).strip()
    check(f"F.{i}", f"{label} {answer}", has(41, y, "PASS", GREEN))
check("F.11", "summary says 10 of 10 tests passed", has(2, 14, "10 of 10 tests passed", GREEN))

print("==== Part 1 Task 3: framebuffer API (read back from video memory) ====")
check("S.1", "title text white on blue at (1,0)", has(1, 0, "Tiny OS - Worksheet 2 Part 1", WHITE_ON_BLUE))
check("S.2", "whole top row has a blue background", all(attr_at(x, 0) >> 4 == 1 for x in range(W)))
check("S.3", "fb_clear: unused cells are spaces, grey on black",
      all(text_at(x, y, 1) == " " and attr_at(x, y) == GREY for x, y in [(79, 1), (10, 21), (70, 16)]))
check("S.4", "fb_write_int smallest int", has(50, 3, "int  -2147483648 "))
check("S.5", "fb_write_int zero", has(50, 4, "int  0 "))
check("S.6", "fb_write_int biggest int", has(50, 5, "int  2147483647 "))
check("S.7", "fb_write_hex 0xCAFEBABE", has(50, 6, "hex  0xCAFEBABE "))
check("S.8", "all 16 background colours with their numbers",
      all(text_at(49 + 2 * c, 9, 1) == "0123456789ABCDEF"[c]
          and attr_at(49 + 2 * c, 9) == (c << 4) | (0x0F if c < 8 else 0x00) for c in range(16)))
check("S.9", "text colours red, green, blue, yellow",
      has(50, 10, "red", 0x0C) and has(54, 10, "green", 0x0A)
      and has(60, 10, "blue", 0x09) and has(65, 10, "yellow", YELLOW))
check("S.10", "fb_move(200,30) is kept on the screen at (79,24)", has(50, 11, "fb_move(200,30) -> (79,24)"))
check("S.11", "scrolling self test passed", has(66, 12, "PASS", GREEN))
check("S.12", "backspace self test passed", has(66, 13, "PASS", GREEN))
check("S.13", "box corners and edges drawn with fb_move",
      all(text_at(x, y, 1) == "+" for x, y in [(20, 18), (59, 18), (20, 22), (59, 22)])
      and text_at(21, 18, 38) == "-" * 38 and all(text_at(20, y, 1) == "|" for y in range(19, 22)))
check("S.14", "text inside the box at (28,20) in light cyan", has(28, 20, "a box drawn with fb_move", 0x0B))
check("S.15", "bottom left corner (0,24)", has(0, 24, "(0,24)"))
check("S.16", "bottom right corner: last cell written, no scroll", has(73, 24, "(79,24)") and has(1, 0, "Tiny OS"))
check("S.17", "the word FAIL is nowhere on the screen", "FAIL" not in chars)

# ================================================================ PART 2

PROMPT = "myos>"          # the prompt is "myos> ", lines are compared without the trailing space

print("==== Part 2 Task 1: keyboard interrupts and showing the keys ====")
check("K.1", "interrupts set up, OS waits for a key", wait_for("Press any key to start the terminal"))
press("x")
started = wait_for(PROMPT, 10)
lines = rows()
check("K.2", "a key press starts the terminal (prompt shown)",
      started and lines[0].startswith("Tiny OS terminal") and lines[2] == PROMPT)

type_text("abc")
check("K.3", "typed letters appear after the prompt", rows()[2] == "myos> abc")
press("backspace")
time.sleep(0.3)
check("K.4", "backspace removes the last letter", rows()[2] == "myos> ab")
for _ in range(5):
    press("backspace")
time.sleep(0.3)
check("K.5", "backspace can't delete the prompt", rows()[2] == PROMPT)
type_text("\n")
lines = rows()
check("K.6", "Enter moves to a new line (empty line: just a new prompt)",
      lines[2] == PROMPT and lines[3] == PROMPT and "Unknown" not in "".join(lines))

print("==== Part 2 Task 3: terminal commands ====")
type_text("help\n")
lines = rows()
check("T.1", "help lists all 5 commands",
      "Commands:" in lines and all(any(l.startswith("  " + c) for l in lines)
                                   for c in ["help", "echo", "clear", "version", "shutdown"]))
type_text("echo hello world\n")
check("T.2", "echo hello world prints hello world", follows(rows(), "myos> echo hello world", "hello world"))
type_text("echo\n")
lines = rows()
check("T.3", "echo with no text prints an empty line",
      any(lines[i] == "myos> echo" and lines[i + 1] == "" and lines[i + 2] == PROMPT
          for i in range(len(lines) - 2)))
type_text("version\n")
check("T.4", "version shows the OS version",
      follows(rows(), "myos> version", "Tiny OS version 0.2 (Worksheet 2 Part 2)"))
type_text("foo bar\n")
check("T.5", "unknown command gives a message",
      follows(rows(), "myos> foo bar", "Unknown command: foo (type help to see the commands)"))
type_text("   echo    spaced out\n")
check("T.6", "spaces before the command and the text are skipped",
      follows(rows(), "myos>    echo    spaced out", "spaced out"))
type_text("clear\n")
lines = rows()
check("T.7", "clear empties the screen (only the new prompt is left)",
      lines[0] == PROMPT and all(l == "" for l in lines[1:]))

print("==== Part 2 Task 2: input buffer (getc / readline) ====")
check("B.1", "getc: the first key press was read by getc (terminal started)", started)
type_text("echoo")
press("backspace")
type_text(" back\n")
check("B.2", "readline removes a character on backspace", follows(rows(), "myos> echo back", "back"))
type_text("echo 123-=.,/;\n")
check("B.3", "digits and symbols go through the buffer", follows(rows(), "myos> echo 123-=.,/;", "123-=.,/;"))
for key in ["up", "down", "left", "right"]:
    press(key)
type_text("echo ok\n")
check("B.4", "arrow keys don't put anything in the buffer (0xE0 codes skipped)",
      follows(rows(), "myos> echo ok", "ok"))
# type two commands without waiting: the second one is typed while the first
# is still being handled, so its keys have to wait in the buffer
type_text("echo one\necho two\n")
lines = rows()
check("B.5", "type-ahead: keys typed before the next prompt wait in the buffer",
      follows(lines, "myos> echo one", "one") and follows(lines, "myos> echo two", "two"))
type_text("clear\n")
type_text("a" * 80)
check("B.6", "a line can't be longer than 72 characters", rows()[0] == "myos> " + "a" * 72)
type_text("\n")

print("==== Part 2 Task 3: shutdown ====")
type_text("shutdown\n", pause=0.03)
stopped = False
deadline = time.time() + 10
while time.time() < deadline:
    try:
        command("info status")
        time.sleep(0.3)
    except (ConnectionError, OSError):
        stopped = True
        break
check("T.8", "shutdown switches qemu off", stopped)

if not stopped:
    try:
        sock.sendall(b"quit\n")
    except OSError:
        pass

sys.exit(results.count(False))
