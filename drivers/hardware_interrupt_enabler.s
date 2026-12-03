global enable_hardware_interrupts

enable_hardware_interrupts:
    sti
    ret

global disable_hardware_interrupts

disable_hardware_interrupts:
    cli
    ret

; Part 2 task 2: used by readline while it waits for a key.
; sti only takes effect after the NEXT instruction, so there is no gap
; between turning interrupts on and hlt where a key press could be missed.
; hlt stops the CPU until an interrupt (a key press) wakes it up.
global enable_hardware_interrupts_and_wait

enable_hardware_interrupts_and_wait:
    sti
    hlt
    ret
