# Makefile - Worksheet 2 Part 1 (Tiny OS)
#
#   make             build kernel.elf and os.iso (default)
#   make run         run in qemu without a screen, log in logQ.txt
#                    (stop with Ctrl-A then x - Ctrl-C goes to the OS, not to qemu)
#   make run-curses  run in qemu showing the screen in the terminal
#                    (stop it from another terminal: telnet localhost 45454, then quit)
#   make test        build, boot the kernel without a screen and check the results
#   make clean       delete everything that was built

# loader.o must come first: the multiboot header has to be at the start of the kernel
OBJECTS = source/loader.o \
          source/io.o \
          source/kmain.o \
          source/functions.o \
          source/terminal.o \
          drivers/frame_buffer.o \
          drivers/hardware_interrupt_enabler.o \
          drivers/interrupt_asm.o \
          drivers/interrupt_handlers.o \
          drivers/interrupts.o \
          drivers/keyboard.o \
          drivers/pic.o \
          drivers/input_buffer.o

HEADERS = source/io.h source/functions.h source/terminal.h \
          drivers/frame_buffer.h drivers/type.h drivers/pic.h drivers/interrupts.h \
          drivers/hardware_interrupt_enabler.h drivers/keyboard.h drivers/input_buffer.h

CC = gcc
# -m32: 32-bit code. -nostdlib, -nostdinc...: there is no C library in our OS.
# -fno-pie: plain fixed addresses (newer gcc adds extra sections without it).
# -I: where to look for header files.
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie \
         -nostartfiles -nodefaultlibs -Wall -Wextra -Werror \
         -I. -Isource -Idrivers -c

AS = nasm
ASFLAGS = -f elf

# -z noexecstack: stops a warning from newer versions of ld about the stack
LDFLAGS = -T ./source/link.ld -melf_i386 -z noexecstack

all: os.iso

# Link all the object files into the kernel, using our linker script
kernel.elf: $(OBJECTS) source/link.ld
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

# Copy the kernel into the GRUB folder structure and make the ISO image
os.iso: kernel.elf iso/boot/grub/menu.lst iso/boot/grub/stage2_eltorito
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R                              \
	            -b boot/grub/stage2_eltorito    \
	            -no-emul-boot                   \
	            -boot-load-size 4               \
	            -A os                           \
	            -input-charset utf8             \
	            -quiet                          \
	            -boot-info-table                \
	            -o os.iso                       \
	            iso

# GRUB needs this file in iso/boot/grub. On csctcloud it is copied from /opt/os,
# anywhere else from the copy in tools/. (genisoimage writes into this file
# every time, so the original is kept in tools/ and this copy is not in git.)
iso/boot/grub/stage2_eltorito:
	if [ -f /opt/os/stage2_eltorito ]; then \
	    cp /opt/os/stage2_eltorito iso/boot/grub/; \
	else \
	    cp tools/stage2_eltorito iso/boot/grub/; \
	fi

# Task 1: run without a screen, CPU state is written to logQ.txt
run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# Task 3: run with the screen shown in the terminal (curses mode)
# Part 2: '-serial mon:stdio' from the part 1 worksheet is removed. With it, the
# serial port also reads from the terminal and takes most of the typed keys,
# so they never reach our keyboard driver.
run-curses: os.iso
	qemu-system-i386 -display curses -monitor telnet::45454,server,nowait \
	                 -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# Boot the kernel for a few seconds and check the log and the screen
test: os.iso
	bash tests/run_tests.sh

# Compile C files and assemble .asm / .s files into object files
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

%.o: %.s
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -f source/*.o drivers/*.o kernel.elf os.iso iso/boot/kernel.elf \
	      iso/boot/grub/stage2_eltorito logQ.txt tests/screen.txt

.PHONY: all run run-curses test clean
