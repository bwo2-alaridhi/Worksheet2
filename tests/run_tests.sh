#!/usr/bin/env bash
# run_tests.sh - automated tests for Worksheet 2.  Run with:  make test
#
# Part 1
#   K: the kernel file    - is the multiboot header where GRUB will find it?
#   L: logQ.txt           - Task 1: EAX=CAFEBABE,  Task 2: kmain returned 6
#   F: Task 2 functions   - the kernel's own PASS/FAIL lines, read from the screen
#   S: Task 3 screen      - text and colours read back from video memory
# Part 2
#   K: keyboard           - keys typed through qemu show up on the screen
#   B: input buffer       - getc / readline (backspace, fast typing, line limit)
#   T: terminal           - help, echo, version, clear, unknown commands, shutdown
#
# QEMU runs without a window. Its monitor is put on a unix socket so that
# tests/check_screen.py can read the video memory at 0xB8000 and press keys.

PASS=0
FAIL=0

result() {          # result ID NAME true/false
    if [ "$3" = "true" ]; then PASS=$((PASS + 1)); printf "PASS  %-5s %s\n" "$1" "$2"
    else FAIL=$((FAIL + 1)); printf "FAIL  %-5s %s\n" "$1" "$2"; fi
}

echo "==== Part 1: kernel file ===="
OFFSET=$(python3 -c "print(open('kernel.elf','rb').read().find(bytes.fromhex('02b0ad1b')))")
result "K.0" "multiboot header is in the first 8 KB of kernel.elf (offset $OFFSET)" \
       "$([ "$OFFSET" -ge 0 ] && [ "$OFFSET" -lt 8192 ] && [ $((OFFSET % 4)) -eq 0 ] && echo true)"

# ---- boot the OS; check_screen.py checks the screen, types, and shuts it down ----
rm -f logQ.txt tests/qemu.sock
qemu-system-i386 -display none -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt \
                 -monitor unix:tests/qemu.sock,server,nowait &
QEMU_PID=$!
SCREEN_OUTPUT=$(python3 tests/check_screen.py tests/qemu.sock tests/screen.txt)
sleep 0.5
kill $QEMU_PID 2>/dev/null
wait $QEMU_PID 2>/dev/null
rm -f tests/qemu.sock

echo "==== Part 1: logQ.txt ===="
result "L.1" "Task 1: EAX=CAFEBABE is in the log" \
       "$(grep -qi 'EAX=cafebabe' logQ.txt && echo true)"
# find the CPU state when the loader is back from kmain (label kmain_returned)
RETURN_ADDRESS=$(nm kernel.elf | grep ' kmain_returned$' | cut -d' ' -f1)
EAX_AFTER_KMAIN=$(grep -m 1 -B 2 "EIP=$RETURN_ADDRESS" logQ.txt | grep -o 'EAX=[0-9a-f]*')
result "L.2" "Task 2: back in the loader after kmain, $EAX_AFTER_KMAIN (sum_of_three(1,2,3) = 6)" \
       "$([ "$EAX_AFTER_KMAIN" = "EAX=00000006" ] && echo true)"

echo "$SCREEN_OUTPUT"
PASS=$((PASS + $(echo "$SCREEN_OUTPUT" | grep -c '^PASS')))
FAIL=$((FAIL + $(echo "$SCREEN_OUTPUT" | grep -c '^FAIL')))

echo
echo "The Part 1 screen the tests saw is saved in tests/screen.txt"
echo "Passed: $PASS   Failed: $FAIL"
[ $FAIL -eq 0 ]
