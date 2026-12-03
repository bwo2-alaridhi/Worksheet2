#include "interrupts.h"
#include "pic.h"
#include "io.h"
#include "frame_buffer.h"
#include "keyboard.h"
#include "input_buffer.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD 33

#define KEYBOARD_STATUS_PORT   0x64
#define KEYBOARD_EXTENDED_CODE 0xE0     /* arrow keys etc. send 0xE0 first */
#define KEYBOARD_LINE_MAX      72       /* longest line that can be typed */

struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
struct IDT idt;

/* The worksheet's skeleton had input_buffer / buffer_index here; the buffer
   is now in input_buffer.c (Part 2 task 2). */

/* How many characters have been typed on the current line, so that
   backspace can't delete more than was typed (e.g. the prompt) */
static u32int line_length = 0;

/* Set when 0xE0 arrives, so the next scan code is skipped */
static u8int extended_key = 0;

void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF; // offset bits 16..31
    idt_descriptors[index].offset_low = (address & 0xFFFF); // offset bits 0..15

    idt_descriptors[index].segment_selector = 0x08; // The second (code) segment selector in GDT: one segment is 64b.
    idt_descriptors[index].reserved = 0x00; // Reserved.

    /*
       Bit:     | 31              16 | 15 | 14 13 | 12 | 11 10 9 8 | 7 6 5 | 4 3 2 1 0 |
       Content: | offset high        | P  | DPL   | S  | D and  GateType | 0 0 0 | reserved
        P   If the handler is present in memory or not (1 = present, 0 = not present). Set to 0 for unused interrupts or for Paging.
        DPL Descriptor Privilige Level, the privilege level the handler can be called from (0, 1, 2, 3).
        S   Storage Segment. Set to 0 for interrupt gates.
        D   Size of gate, (1 = 32 bits, 0 = 16 bits).
    */
    idt_descriptors[index].type_and_attr = (0x01 << 7) |               // P
                                           (0x00 << 6) | (0x00 << 5) | // DPL
                                           0xe;                        // 0b1110=0xE 32-bit interrupt gate
}

void interrupts_install_idt()
{
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);

    idt.address = (s32int) &idt_descriptors;
    /* lidt wants the size minus 1 (the address of the last byte) */
    idt.size = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1;
    load_idt((u32int) &idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    // Unmask keyboard interrupt (IRQ1)
    outb(0x21, inb(0x21) & ~(1 << 1));

    /* If a key was pressed before this point (e.g. while the OS was starting),
       its interrupt was lost when the PIC was set up. The keyboard won't send
       any more keys until that byte has been read, so the keyboard would never
       work. Read and throw away anything that is waiting. */
    while (inb(KEYBOARD_STATUS_PORT) & 1) {
        keyboard_read_scan_code();
    }
}

void keyboard_start_new_line(void)
{
    line_length = 0;
}

/* Interrupt handlers ********************************************************/

void interrupt_handler(__attribute__((unused)) struct cpu_state cpu, u32int interrupt, __attribute__((unused)) struct stack_state stack)
{
    u8int input;
    u8int ascii;

    switch (interrupt) {
        case INTERRUPTS_KEYBOARD:

            while ((inb(KEYBOARD_STATUS_PORT) & 1)) {   /* bit 0: a byte is waiting */
                input = keyboard_read_scan_code();

                /* Arrow keys send two codes: 0xE0 and then e.g. 0x48 for up.
                   0x48 is also '8' on the number pad, so without this the up
                   arrow would type an 8. Skip both codes. */
                if (input == KEYBOARD_EXTENDED_CODE) {
                    extended_key = 1;
                    continue;
                }
                if (extended_key) {
                    extended_key = 0;
                    continue;
                }

                // Only process if it's not a break code
                if (!(input & 0x80)) {
                    if (input <= KEYBOARD_MAX_ASCII) {
                        ascii = keyboard_scan_code_to_ascii(input);
                        if (ascii != 0) {

                            // We have detected a backspace
                            if (ascii == '\b') {
                                // Remove the last character, but only if one was typed
                                if (line_length > 0 && input_buffer_put(ascii)) {
                                    fb_backspace();
                                    line_length--;
                                }
                            }
                            // We have detected a newline
                            else if (ascii == '\n') {
                                // Move our position to a newline
                                if (input_buffer_put(ascii)) {
                                    fb_newline();
                                    line_length = 0;
                                }
                            }
                            // We have detected a regular character
                            else {
                                // Add the new character to the display (and the buffer)
                                if (line_length < KEYBOARD_LINE_MAX && input_buffer_put(ascii)) {
                                    fb_write_char(ascii);
                                    line_length++;
                                }
                            }
                        }
                    }
                }
            }

            pic_acknowledge(interrupt);
            break;

        default:
            break;
    }
}
