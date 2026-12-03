# Worksheet 2 - Tiny OS

Name: ____________  
Student ID: ____________

This repo has both parts of Worksheet 2. In Part 1 I made a very small operating system that boots on its own (in the QEMU emulator), calls C code from assembler and writes to the screen. In Part 2 I added keyboard input with interrupts, an input buffer and a small terminal.

## Repository layout

```
worksheet2/
    README.md
    Makefile                        builds the kernel and the ISO, runs it in qemu, runs the tests
    .gitignore                      stops built files and the log going into git
    source/
        loader.asm                  first code that runs: header for GRUB, stack, calls kmain and the terminal
        link.ld                     linker script, puts the kernel at 1 MB
        io.s                        outb, inb and outw for the I/O ports
        io.h                        declarations of those for C
        kmain.c                     Part 1 test kernel
        functions.c / .h            Part 1 Task 2 C functions
        terminal.c / .h             Part 2 Task 3 terminal
    drivers/
        frame_buffer.c / .h         Part 1 Task 3 framebuffer driver
        type.h                      u8int, u32int ... (Part 2)
        pic.c / .h                  the interrupt controller (Part 2)
        interrupts.c / .h           the IDT and the keyboard interrupt handler (Part 2)
        interrupt_asm.s             assembler part of the interrupt handler (Part 2)
        interrupt_handlers.s        load_idt (Part 2)
        hardware_interrupt_enabler.s / .h    sti / cli (Part 2)
        keyboard.c / .h             scan codes to ASCII (Part 2)
        input_buffer.c / .h         Part 2 Task 2: getc and readline
    iso/
        boot/
            grub/
                menu.lst            GRUB settings
    tools/
        stage2_eltorito             GRUB itself (copied into iso/boot/grub by make)
    tests/
        run_tests.sh                test script (make test)
        check_screen.py             reads the screen memory, presses keys and checks the results
    screenshots/                    
```

When you run `make`, `kernel.elf`, `os.iso` and the `.o` files are created. They are not in the repo because `make` can make them again.

`stage2_eltorito` is part of GRUB Legacy. On csctcloud it is in `/opt/os`, and  Makefile copies it from there into `iso/boot/grub`. I also put a copy in `tools/` so the OS builds on my laptop too (GRUB 0.97, from QEMU's OpenBIOS project). The copy in `iso/boot/grub` is not in git, because `genisoimage -boot-info-table` writes some information about  CD into that file every time it builds the ISO, so git would think it changed after every build.

## How to build and run

```bash
make                # builds kernel.elf and os.iso
make run            # runs without a screen, stop with Ctrl-A then x, CPU log goes in logQ.txt
make run-curses     # runs and shows the screen in the terminal
make test           # boots the OS without a window, checks the log and the screen, types commands
make clean          # deletes everything that was built
```

With `make run-curses` the Part 1 test screen comes first. Pressing any key starts the terminal (Part 2), where `help` shows the commands. `shutdown` switches qemu off. Another way to stop it is from a second terminal, because in curses mode qemu can't get Ctrl-C:

```bash
telnet localhost 45454
quit
```

---

## Part 1 - Starting a Tiny OS

I followed chapters 1 to 4 of The Little Book of OS Development.

### Task 1 - Booting  machine

The first kernel only puts 0xCAFEBABE in  EAX register and then loops forever.

The computer doesn't load our kernel itself,  bootloader GRUB does. GRUB only jumps to code that starts with  multiboot header, which is the three numbers at top of `loader.asm`:

```nasm
MAGIC_NUMBER equ 0x1BADB002     ; GRUB looks for this number
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER  ; magic + flags + checksum = 0

section .text
align 4
    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE
```

`link.ld` tells the linker to put  kernel at address 0x00100000 (1 MB), because  memory below 1 MB is used by GRUB, the BIOS and memory-mapped I/O. `ENTRY(loader)` makes  `loader` label the start of  program.

To boot it,  kernel is copied to `iso/boot/kernel.elf` and `genisoimage` makes a CD image (`os.iso`) with GRUB on it. `menu.lst` tells GRUB where  kernel is:

```
default=0
timeout=0

title os
kernel /boot/kernel.elf
```

The Makefile does all of this. `make` builds  kernel and the ISO, and `make run` starts qemu:

```make
os.iso: kernel.elf iso/boot/grub/menu.lst iso/boot/grub/stage2_eltorito
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R -b boot/grub/stage2_eltorito ... -o os.iso iso

run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt
```

`-d cpu -D logQ.txt` makes qemu write the CPU registers into `logQ.txt` as it runs. After stopping qemu (Ctrl-A, then x) I searched the log for CAFEBABE:

```bash
grep -i -m 1 cafebabe logQ.txt
```

![EAX is CAFEBABE in the log](screenshots/p1_task1_cafebabe.png)

`EAX=cafebabe` is in the log, so GRUB found the kernel and ran it.

Things I noticed:

- The worksheet's code has `section .text:` with a colon. NASM then makes a section called `.text:` (with the colon), and `*(.text)` in the linker script doesn't pick it up. With only the loader it still works. But once the C files is aded, their code goes first and the multiboot header gets pushed after it. GRUB only looks in  first 8 KB, so the OS would stop booting once  C code got bigger. I removed the colon, and my test checks header is still at  start.
- The worksheet says to stop qemu with Ctrl-C, but that didn't work for me. With `-nographic` the newer qemu sends Ctrl-C to the OS running inside it. What worked was Ctrl-A, then x (or `pkill qemu` from another terminal).
- The log gets big very fast, about 175 MB in 6 seconds, so I stop qemu quickly. `logQ.txt` is in `.gitignore`.

---

### Task 2 - Calling C from assembler

C code needs a stack for function calls, local variables and return addresses, and when GRUB starts our kernel there isn't one. So `loader.asm` reserves 4 KB for a stack and points ESP at it before calling C:

```nasm
KERNEL_STACK_SIZE equ 4096

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE          ; reserve 4096 bytes

...
    mov esp, kernel_stack + KERNEL_STACK_SIZE   ; stack grows down, so start at the end
    call kmain
```

`esp` points at the end of the block because on x86 the stack grows down in memory. `call kmain` jumps into C. When `kmain` returns, its return value is in EAX, the same as in Worksheet 1.

The C files is compiled with extra flags because there is no C library in our OS:

```make
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie \
         -nostartfiles -nodefaultlibs -Wall -Wextra -Werror ...
```

I added `-fno-pie` to the flags from the book. Without it the newer gcc on my laptop adds extra code sections that the linker script doesn't expect.

My C functions are in `functions.c`:

| Function | What it does |
|----------|--------------|
| `sum_of_three(a, b, c)` | from  book, adds three numbers |
| `max_of_three(a, b, c)` | returns  biggest of three numbers |
| `factorial(n)` | n!, written with recursion, returns -1 if n is negative or n > 12 |
| `string_length(s)` | counts the characters in a string, like strlen |

I chose `factorial` because it calls itself, so it only works if the stack works. 13! is too big for an int, so it returns -1 then:

```c
int factorial(int n)
{
    if (n < 0 || n > 12) {
        return -1;
    }
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}
```

To test them, `kmain` calls each function with some inputs and prints PASS or FAIL next to  answer (left side of  screenshot in Task 3). All 10 pass:

| Call | Expected | Got |
|------|----------|-----|
| sum_of_three(1, 2, 3) | 6 | 6 |
| sum_of_three(-5, 10, 0) | 5 | 5 |
| max_of_three(4, 9, 2) | 9 | 9 |
| max_of_three(-1, -7, -3) | -1 | -1 |
| factorial(0) | 1 | 1 |
| factorial(5) | 120 | 120 |
| factorial(12) | 479001600 | 479001600 |
| factorial(13) | -1 (too big) | -1 |
| string_length("hello") | 5 | 5 |
| string_length("") | 0 | 0 |

`kmain` ends with `return sum_of_three(1, 2, 3);`, so after it finishes EAX should be 6. The last EAX in the log shows it:

```bash
grep -o 'EAX=[0-9a-f]*' logQ.txt | tail -1
```

![EAX is 6 after kmain returns](screenshots/p1_task2_eax.png)

That was at the end of Part 1, when nothing ran after `kmain`. In Part 2 the loader starts the terminal after `kmain`, so the last EAX in the log is not 6 any more. So I added a label `kmain_returned` in `loader.asm`, straight after `call kmain`, and the test now looks up its address with `nm` and checks EAX at that point in the log:

```bash
grep -m 1 -B 2 "EIP=$(nm kernel.elf | grep ' kmain_returned$' | cut -d' ' -f1)" logQ.txt
```

---

### Task 3 - Framebuffer driver

The screen is 80 x 25 characters. It is memory-mapped: whatever is written at address 0xB8000 shows up on the screen. Every character cell is 2 bytes, the ASCII character first and then the colour:

```c
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    fb[i * 2] = c;                                      /* the character */
    fb[i * 2 + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);   /* the colour */
}
```

In the colour byte the background is in the high 4 bits and the text colour in the low 4 bits. The book's version has them the other way round, which gives the wrong colours. This is also why the worksheet's example 0x410F gives a white A on black: the bytes are 0x41 ('A') and then 0x0F (black background, white text). x86 is little endian, though, so if you write it as one 16-bit number you have to write 0x0F41.

`fb` is a `volatile` pointer. That tells the compiler it really has to write to that memory every time, because it's the screen and not normal memory.

The blinking cursor is not in memory, it uses the I/O ports 0x3D4 and 0x3D5. C can't use the `out` instruction, so `io.s` has a small assembler function `outb` that C can call. The position is 16 bits but the port takes 8 bits, so it's sent in two halves:

```c
void fb_move_cursor(unsigned short pos)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, ((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0x00FF);
}
```

On top of these I made a 2D API (`frame_buffer.h`):

| Function | What it does |
|----------|--------------|
| `fb_clear()` | fills the screen with spaces, cursor to (0, 0) |
| `fb_move(x, y)` | moves the cursor to column x, row y |
| `fb_get_x()`, `fb_get_y()` | where the cursor is |
| `fb_set_colour(fg, bg)` | colour for the text written after it (16 colours) |
| `fb_write_char(c)` | writes one character, `\n` goes to a new line |
| `fb_write_string(s)` | writes a string |
| `fb_write_int(n)` | writes a number, also negative ones |
| `fb_write_hex(n)` | writes a number in hex, like 0xCAFEBABE |
| `fb_newline()` | goes to the start of the next line |
| `fb_backspace()` | deletes the character before the cursor (for the keyboard in part 2) |

`fb_move` turns x and y into one cell number. If x or y are too big it keeps the cursor on the screen:

```c
void fb_move(unsigned short x, unsigned short y)
{
    if (x >= FB_WIDTH) {
        x = FB_WIDTH - 1;
    }
    if (y >= FB_HEIGHT) {
        y = FB_HEIGHT - 1;
    }
    cursor = y * FB_WIDTH + x;      /* 2D (x, y) -> 1D cell number */
    update_cursor();
}
```

`fb_write_int` gets the digits with `% 10` and `/ 10`, which gives them backwards, so it stores them and prints them in reverse. For negative numbers it uses an unsigned value, because -2147483648 can't be made positive as an int.

When text gets past the bottom line, every line is copied one line up and the bottom line is cleared (scrolling). Writing into the very last cell doesn't scroll straight away, it only scrolls when the next character comes. Otherwise writing in the bottom right corner would move the whole screen up.

My test kernel (`kmain.c`) uses all of this. The left side is the Task 2 tests. The right side shows the smallest and biggest int, a hex number, all 16 background colours, coloured text, `fb_move` with values that are too big, and the results of two self tests:

- **scrolling** writes 30 lines, then checks in the screen memory that the top line is now line 6
- **backspace** writes "AB", does a backspace, then checks the B is gone and the cursor is back at x = 1

At the bottom there's a box drawn with `fb_move` and text in both bottom corners.

To see the screen, qemu has to run in curses mode (`make run-curses`). In Part 1 I used the worksheet's command:

```make
run-curses: os.iso
	qemu-system-i386 -display curses -monitor telnet::45454,server,nowait \
	                 -serial mon:stdio -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt
```

In Part 2 I had to remove `-serial mon:stdio` (see Part 2).

![the test kernel running in curses mode](screenshots/p1_kernel_screen.png)

Then I stop it from another terminal with telnet:

![quitting qemu with telnet](screenshots/p1_telnet_quit.png)

---

### Testing

`make test` (`tests/run_tests.sh`) boots the OS in qemu without a window. At the end of Part 1 it checked 31 things (Part 2 added 20 more, see below):

- **K.0** the multiboot header is in the first 8 KB of `kernel.elf`, where GRUB looks for it
- **L** `logQ.txt` has EAX=CAFEBABE (Task 1) and EAX=00000006 after kmain returns (Task 2)
- **F** the 10 PASS lines from the Task 2 tests and the "10 of 10 tests passed" line
- **S** 17 checks on the screen (Task 3): the title, the numbers, all 16 colours, the box, the corners, the self tests, and that FAIL is not on the screen

For the screen checks, qemu's monitor is put on a socket and `check_screen.py` reads the 2000 cells at 0xB8000 with the `xp` command. So it checks the colour byte of the text as well as the text itself. The screen it saw is saved in `tests/screen.txt`.

![all tests passing](screenshots/p1_tests.png)

### What I learned (Part 1)

- Booting is a chain: BIOS, then GRUB, then our `loader`. GRUB only trusts the kernel because of the magic number.
- Without a C library or a stack, assembler has to set things up before C can run at all. The stack is just a block of memory, and ESP points at its end.
- Hardware can be used in two ways: memory-mapped (the screen at 0xB8000) or through I/O ports (the cursor with `out`).
- Small details matter: the colon after `.text`, the order of the colour bits and little endian all gave wrong results that were hard to spot.

---

## Part 2 - Inputs and Interrupts

In this part the OS gets keyboard input. I followed chapter 6 of the book and the code given in the worksheet.

### How a key press gets to the terminal

```
key pressed
  -> keyboard controller puts the scan code in port 0x60
  -> PIC sends IRQ 1, which I remapped to interrupt 33
  -> the CPU looks up entry 33 in the IDT and jumps to interrupt_handler_33 (interrupt_asm.s)
  -> that saves the registers and calls interrupt_handler() in C (interrupts.c)
  -> scan code -> ASCII (keyboard.c), shown on the screen and put in the input buffer
  -> readline() takes it out of the buffer (input_buffer.c)
  -> the terminal runs the command (terminal.c)
```

### Setting up the interrupts

Most of this code is given in the worksheet. What I had to add or change:

- `inb` in `io.s`, to read from a port (the scan code from 0x60 and the status from 0x64).
- **pic.c** is not given in the worksheet, only `pic.h`, so I wrote `pic_remap` and `pic_acknowledge` from the book and the OSDev wiki. By default the PIC uses interrupts 0-15, but those are already used by the CPU for errors (8 is a double fault), so `pic_remap` moves the PIC's IRQs to 32-47. The keyboard is IRQ 1, so it becomes interrupt 33.
- **Masking the other IRQs.** My IDT only has an entry for interrupt 33. If the timer (IRQ 0) was left on, its first tick would go to an empty IDT entry and crash the OS. So `pic_remap` turns every IRQ off except the keyboard:

```c
outb(PIC_1_DATA, 0xFD);     /* 1111 1101: everything off except IRQ 1 */
outb(PIC_2_DATA, 0xFF);     /* all of the slave's IRQs off */
```

- `pic_acknowledge` tells the PIC we're done. Until it gets this, the PIC doesn't send another interrupt.
- The worksheet says to make `types.h`, but its code includes `"drivers/type.h"` and `"type.h"`, so I called the file `type.h`.
- `keyboard.c` uses `u8int` but doesn't include the file where it is defined, so I added `#include "keyboard.h"`.
- The IDT entry uses code segment 0x08. We use GRUB's GDT, so I checked in `logQ.txt` that the code segment really is 0x08 (`CS =0008`).
- `idt.size` should be the size minus 1, so I changed that.
- Nothing in the given code turns interrupts on, so `terminal_main()` calls `enable_hardware_interrupts()` (the `sti` instruction) after installing the IDT. GRUB starts the kernel with interrupts off.

The assembler handler saves all the registers, calls the C function, puts the registers back and returns with `iret`. `add esp, 8` removes the interrupt number and error code that were pushed first:

```nasm
common_interrupt_handler:
    push    eax
    ...
    push    edi
    call    interrupt_handler
    pop     edi
    ...
    pop     eax
    add     esp, 8
    iret
```

(The fields of `struct cpu_state` are in the opposite order to the pushes, so `cpu.eax` would really be EDI. It doesn't matter here because the handler never uses `cpu`.)

### Task 1 - Showing the keys

The keyboard part of `interrupt_handler` reads scan codes while the status port says one is waiting. It ignores key releases (bit 7 set), turns the code into ASCII and then:

```c
if (ascii == '\b') {
    // Remove the last character, but only if one was typed
    if (line_length > 0 && input_buffer_put(ascii)) {
        fb_backspace();
        line_length--;
    }
}
else if (ascii == '\n') {
    if (input_buffer_put(ascii)) {
        fb_newline();
        line_length = 0;
    }
}
else {
    if (line_length < KEYBOARD_LINE_MAX && input_buffer_put(ascii)) {
        fb_write_char(ascii);
        line_length++;
    }
}
```

- `line_length` counts what has been typed on the line. Without it, backspace would also delete the `myos> ` prompt. The terminal sets it to 0 after printing the prompt (`keyboard_start_new_line()`).
- A line can be at most 72 characters, so it fits on the screen after the prompt.
- A key is only shown if it went into the buffer. If the buffer is ever full, the key is lost, but then the screen and the buffer still match.
- **Arrow keys** send two codes: 0xE0 and then e.g. 0x48 for up. 0x48 is also '8' on the number pad, so the up arrow typed an 8. Now the handler skips the code after 0xE0.
- **Clearing the screen:** the screen is cleared when the terminal starts and with the `clear` command. When the text reaches the bottom it scrolls up (from Part 1) instead of writing over itself.

Two problems I found while testing:

1. **Typing didn't work in curses mode.** With the Part 1 command (`-serial mon:stdio`), both the curses screen and qemu's serial port read the keys from the terminal, and most keys went to the serial port. I tested it 3 times with and 3 times without that option: with it, typing never reached my OS; without it, it worked every time. So I removed it from `run-curses`.
2. **A key pressed while the OS starts broke the keyboard.** I made the gap before the interrupts are set up longer on purpose and pressed a key in it. After that no key worked at all. The key's interrupt is lost when the PIC is reset in `pic_remap`, and the keyboard controller won't send another key until that one has been read. The fix is to read and throw away anything waiting before interrupts are turned on:

```c
while (inb(KEYBOARD_STATUS_PORT) & 1) {
    keyboard_read_scan_code();
}
```

### Task 2 - Input buffer

`input_buffer.c` has a circular buffer of 256 characters. The interrupt handler adds characters at `head` and `getc()` takes them out at `tail`. Both go back to 0 at the end of the array, so nothing ever has to be moved.

```c
u32int input_buffer_put(u8int c)
{
    u32int next = (head + 1) % INPUT_BUFFER_SIZE;

    if (next == tail) {
        return 0;               /* full: drop the new character */
    }
    buffer[head] = c;
    head = next;
    return 1;
}
```

- **Empty** is `head == tail`. **Full** is when `head + 1` would equal `tail`, so one place is always left empty. Otherwise a full buffer would look the same as an empty one.
- **Overflow:** if it's full, the new key is dropped (and not shown, see Task 1).
- **getc()** returns the oldest character, or 0 if nothing has been typed. It's not just for the terminal: before the terminal starts, the "Press any key" wait uses `getc()` too.
- **Synchronisation:** the interrupt can happen at any time, even in the middle of `getc()`. So `getc()` turns interrupts off (`cli`) while it reads the buffer and on again (`sti`) after. `head` and `tail` are `volatile`, so the compiler always reads them from memory and doesn't keep an old value in a register.

`readline()` calls `getc()` until it gets Enter. On backspace it forgets the last character, and it never writes more than `size - 1` characters, keeping room for the `'\0'`. When the buffer is empty it waits with the CPU halted instead of looping:

```nasm
enable_hardware_interrupts_and_wait:
    sti
    hlt
    ret
```

`sti` only takes effect after the next instruction. So there's no gap between turning interrupts on and `hlt` where a key could arrive and then not wake the CPU up.

### Task 3 - Terminal

The terminal prints `myos> `, reads a line with `readline` and runs it. The commands are in a table. Each entry has the name, a help text and a pointer to the function:

```c
struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static struct command commands[] = {
    { "help",     "show this list of commands",      command_help },
    { "echo",     "echo [text] - print the text",    command_echo },
    { "clear",    "clear the screen",                command_clear },
    { "version",  "show the OS version",             command_version },
    { "shutdown", "switch the computer off",         command_shutdown },
};
```

`run_line` skips spaces at the start, finds the end of the command name and puts a `'\0'` there to end that string. Then it skips the spaces before the arguments. So `"  echo   hello world"` becomes the name `"echo"` and the arguments `"hello world"`. It looks for the name in the table and calls the function through the pointer. An empty line does nothing, and an unknown name prints `Unknown command: ...`. We have no C library, so `string_equal` compares the strings myself.

I did all 5 of the suggested commands:

| Command | What it does |
|---------|--------------|
| `help` | lists the commands from the table |
| `echo [text]` | prints the text |
| `clear` | clears the screen |
| `version` | prints `Tiny OS version 0.2 (Worksheet 2 Part 2)` |
| `shutdown` | turns interrupts off and writes 0x2000 to port 0x604, which switches qemu off |

![the terminal](screenshots/p2_terminal.png)

After `shutdown` qemu closes and I'm back in Ubuntu:

![after shutdown](screenshots/p2_shutdown.png)

### Testing (Part 2)

`make test` now also tests Part 2. qemu's monitor has a `sendkey` command that presses a key on the OS's keyboard. That causes a real keyboard interrupt, the same as typing. `check_screen.py` types into the OS and then reads the screen memory to check what came out. All 51 tests pass.

| ID | Test | Result |
|----|------|--------|
| K.1 | after the Part 1 screen, the OS waits for a key | Pass |
| K.2 | a key press starts the terminal and shows the prompt | Pass |
| K.3 | typed letters appear after the prompt | Pass |
| K.4 | backspace removes the last letter | Pass |
| K.5 | backspace can't delete the prompt | Pass |
| K.6 | Enter on an empty line just gives a new prompt | Pass |
| T.1 | `help` lists all 5 commands | Pass |
| T.2 | `echo hello world` prints `hello world` | Pass |
| T.3 | `echo` with no text prints an empty line | Pass |
| T.4 | `version` prints the version | Pass |
| T.5 | `foo bar` prints `Unknown command: foo ...` | Pass |
| T.6 | spaces before the command and the text are skipped | Pass |
| T.7 | `clear` leaves only the new prompt | Pass |
| B.1 | the first key was read with `getc` | Pass |
| B.2 | `echoo`, backspace, ` back` gives `echo back` -> prints `back` | Pass |
| B.3 | digits and symbols `123-=.,/;` go through the buffer | Pass |
| B.4 | arrow keys don't type anything | Pass |
| B.5 | two commands typed without waiting both run (type-ahead) | Pass |
| B.6 | typing 80 letters stops at 72 | Pass |
| T.8 | `shutdown` switches qemu off | Pass |

To check the tests can find a bug, I took out the `line_length > 0` check for backspace. Then K.5 and K.6 failed, because backspace deleted the prompt. I put the check back.

At first I also had a test that sent keys with no pause at all, and it lost keys. When I looked into it, the keys were lost inside qemu and never reached my OS. qemu's `sendkey` can only queue about 30 keys at once: 31 keys sent with no pause all arrived, but with 36 keys sent in 10 ms the last 5 were missing. Also, a key that is still held down can't be pressed again. So the tests type at 30 keys a second, which is still faster than a person.

![tests passing](screenshots/p2_tests.png)

### What I learned (Part 2)

- An interrupt goes through a few layers: keyboard controller, PIC, IDT, an assembler stub, and then C. If any of them isn't set up (the remap, the mask, the IDT entry, `sti`, the acknowledge), nothing happens and there's no error message.
- Code that runs in an interrupt can run between any two instructions of the normal code, so shared data like the buffer has to be protected (`cli`/`sti`, `volatile`).
- Some bugs only show up with the right timing, like the key pressed during start-up. Making the gap longer on purpose made it happen every time, so I could see it and fix it.
- The terminal is mostly string handling, which is harder without a C library: no `strcmp`, no `strtok`, so I wrote the parsing myself.
