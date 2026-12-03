#ifndef INCLUDE_HARDWARE_INTERRUPT_ENABLER_H
#define INCLUDE_HARDWARE_INTERRUPT_ENABLER_H

void enable_hardware_interrupts();

void disable_hardware_interrupts();

/* Part 2 task 2: turn interrupts on and sleep until the next one arrives */
void enable_hardware_interrupts_and_wait();

#endif /* INCLUDE_HARDWARE_INTERRUPT_ENABLER_H */
