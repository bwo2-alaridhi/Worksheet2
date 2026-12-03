; loader.asm - the first code that runs after GRUB loads our kernel
;
; Part 1 Task 1: write 0xCAFEBABE into EAX (shows in logQ.txt that our code ran)
; Part 1 Task 2: set up a stack and call the C function kmain
; Part 2:        after kmain, start the terminal

global loader                       ; the entry symbol for ELF (see link.ld)
global kmain_returned               ; so the tests can find this place in logQ.txt
extern kmain                        ; kmain is written in C (kmain.c)
extern terminal_main                ; the terminal (terminal.c)

MAGIC_NUMBER      equ 0x1BADB002    ; multiboot magic number, GRUB looks for it
FLAGS             equ 0x0           ; multiboot flags
CHECKSUM          equ -MAGIC_NUMBER ; magic number + flags + checksum must be 0
KERNEL_STACK_SIZE equ 4096          ; size of our stack in bytes

section .bss
align 4                             ; the stack must be 4 byte aligned
kernel_stack:                       ; reserve (not initialise) memory for the stack
    resb KERNEL_STACK_SIZE

section .text                       ; NOTE: no colon after .text (see README)
align 4                             ; the header must be 4 byte aligned
    dd MAGIC_NUMBER                 ; the multiboot header: magic number,
    dd FLAGS                        ; flags,
    dd CHECKSUM                     ; and checksum

loader:                             ; GRUB jumps here
    mov eax, 0xCAFEBABE             ; Task 1: put 0xCAFEBABE in EAX

    ; Task 2: C code needs a stack. The stack grows DOWN in memory,
    ; so ESP has to point at the END of the reserved block.
    mov esp, kernel_stack + KERNEL_STACK_SIZE

    call kmain                      ; run the C code; its return value ends up in EAX
kmain_returned:                     ; here EAX = 6, the value kmain returned

    call terminal_main              ; Part 2: the terminal (it never returns)

.loop:
    jmp .loop                       ; loop forever (there is nothing to return to)
