#ifndef INCLUDE_INPUT_BUFFER_H
#define INCLUDE_INPUT_BUFFER_H

#include "type.h"

/* Part 2 task 2: a circular buffer for the characters typed on the keyboard */

#define INPUT_BUFFER_SIZE 256

/* Called by the keyboard interrupt handler to add a character.
   Returns 1 if it was added, 0 if the buffer was full (the character is lost). */
u32int input_buffer_put(u8int c);

/* Remove and return the oldest character. Returns 0 if nothing has been typed.
   Can be called from anywhere in the OS once interrupts are on. */
u8int getc(void);

/* Wait (with the CPU halted) until something is in the buffer */
void wait_for_input(void);

/* Read characters until Enter is pressed and store them in buffer as a
   string. At most size - 1 characters are stored (room is kept for the
   '\0'); extra characters are dropped. Backspace removes the last one.
   Returns the number of characters stored. */
u32int readline(char *buffer, u32int size);

#endif /* INCLUDE_INPUT_BUFFER_H */
