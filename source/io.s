; io.s - access to the I/O ports from C (C has no 'in' or 'out' instructions)

global outb                         ; make the functions visible to the C code
global inb
global outw

; outb - send a byte to an I/O port
; stack: [esp + 8] the data byte
;        [esp + 4] the I/O port
;        [esp    ] the return address
outb:
    mov al, [esp + 8]               ; the data to send
    mov dx, [esp + 4]               ; the address of the I/O port
    out dx, al                      ; send the data to the I/O port
    ret                             ; return to the calling C function

; inb - returns a byte from the given I/O port        (Part 2)
; stack: [esp + 4] The address of the I/O port
;        [esp    ] The return address
inb:
    mov dx, [esp + 4]               ; move the address of the I/O port to the dx register
    in  al, dx                      ; read a byte from the I/O port and store it in the al register
    ret                             ; return the read byte

; outw - send a 16-bit word to an I/O port            (Part 2, used by shutdown)
; stack: [esp + 8] the data word
;        [esp + 4] the I/O port
;        [esp    ] the return address
outw:
    mov ax, [esp + 8]
    mov dx, [esp + 4]
    out dx, ax
    ret
