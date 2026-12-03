/* input_buffer.c - Part 2 task 2: input buffer API (getc and readline)
 *
 * The keyboard interrupt handler puts characters in, and the rest of the OS
 * takes them out with getc() or readline(). It is a circular buffer: head and
 * tail go round and round the array, so nothing ever has to be moved.
 *
 *    tail = next character to read      head = next free place to write
 *    empty:  head == tail
 *    full:   head + 1 == tail   (one place is always left empty, otherwise
 *                                a full buffer would look the same as an empty one)
 */

#include "input_buffer.h"
#include "hardware_interrupt_enabler.h"

static u8int buffer[INPUT_BUFFER_SIZE];

/* volatile: the interrupt handler can change these at any time, so the
   compiler must read them from memory every time */
static volatile u32int head = 0;
static volatile u32int tail = 0;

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

u8int getc(void)
{
    u8int c = 0;

    /* Turn interrupts off while we change the buffer, so the keyboard
       handler can't run in the middle of it */
    disable_hardware_interrupts();
    if (head != tail) {
        c = buffer[tail];
        tail = (tail + 1) % INPUT_BUFFER_SIZE;
    }
    enable_hardware_interrupts();

    return c;                   /* 0 means the buffer was empty */
}

void wait_for_input(void)
{
    disable_hardware_interrupts();
    if (head == tail) {
        /* sti + hlt: sleep until the next interrupt (a key press) */
        enable_hardware_interrupts_and_wait();
    } else {
        enable_hardware_interrupts();
    }
}

u32int readline(char *buffer_out, u32int size)
{
    u32int length = 0;
    u8int c;

    if (size == 0) {
        return 0;               /* no room even for the '\0' */
    }

    while (1) {
        c = getc();
        if (c == 0) {
            wait_for_input();   /* nothing typed yet */
            continue;
        }
        if (c == '\n') {
            break;              /* Enter: the line is finished */
        }
        if (c == '\b') {
            if (length > 0) {
                length--;       /* backspace: forget the last character */
            }
            continue;
        }
        if (length < size - 1) {
            buffer_out[length] = c;
            length++;
        }
        /* else: the caller's buffer is full, the character is dropped */
    }

    buffer_out[length] = '\0';
    return length;
}
