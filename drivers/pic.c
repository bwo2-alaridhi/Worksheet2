/* pic.c - the Programmable Interrupt Controller (PIC)
 *
 * A PC has two PICs: the master handles IRQ 0-7 and the slave IRQ 8-15
 * (the slave is connected to IRQ 2 of the master). When a device like the
 * keyboard wants attention, its PIC sends an interrupt to the CPU.
 *
 * The worksheet gives pic.h but not pic.c, so this follows the book
 * (chapter 6) and the 8259 PIC page on the OSDev wiki.
 */

#include "pic.h"
#include "io.h"

/* By default the PICs use interrupts 0-15, which clash with the CPU's own
   exceptions (e.g. 8 = double fault). Remapping moves IRQ 0-7 to offset1
   (0x20 = 32) and IRQ 8-15 to offset2 (0x28 = 40), so the keyboard
   (IRQ 1) becomes interrupt 33. */
void pic_remap(s32int offset1, s32int offset2)
{
    /* ICW1: start the set-up, ICW4 will be sent too */
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);

    /* ICW2: the first interrupt number each PIC uses */
    outb(PIC_1_DATA, offset1);
    outb(PIC_2_DATA, offset2);

    /* ICW3: how the two PICs are connected */
    outb(PIC_1_DATA, 4);        /* master: the slave is on IRQ 2 (bit 2 = 0000 0100) */
    outb(PIC_2_DATA, 2);        /* slave: its cascade number is 2 */

    /* ICW4: 8086 mode */
    outb(PIC_1_DATA, PIC_ICW4_8086);
    outb(PIC_2_DATA, PIC_ICW4_8086);

    /* Masks: a 1 bit turns that IRQ off. Only the keyboard (IRQ 1) is on.
       Our IDT only has an entry for interrupt 33, so if the timer (IRQ 0)
       was left on, its first tick would crash the OS. */
    outb(PIC_1_DATA, 0xFD);     /* 1111 1101: everything off except IRQ 1 */
    outb(PIC_2_DATA, 0xFF);     /* all of the slave's IRQs off */
}

/* Tell the PIC we have dealt with the interrupt. Until we do this
   it will not send us any more interrupts. */
void pic_acknowledge(u32int interrupt)
{
    if (interrupt < PIC_1_OFFSET || interrupt > PIC_2_END) {
        return;                 /* not from a PIC */
    }
    if (interrupt >= PIC_2_OFFSET) {
        outb(PIC_2_COMMAND, PIC_ACKNOWLEDGE);   /* slave IRQs: tell the slave too */
    }
    outb(PIC_1_COMMAND, PIC_ACKNOWLEDGE);       /* always tell the master */
}
