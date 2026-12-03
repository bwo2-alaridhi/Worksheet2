/* frame_buffer.c - Task 3: framebuffer driver
 *
 * The text screen is memory-mapped: it starts at address 0xB8000 and every
 * character cell takes 2 bytes:
 *   byte 0: the ASCII character
 *   byte 1: the colour - background in the high 4 bits, text colour in the low 4 bits
 * The blinking cursor is not in memory, it is controlled through I/O ports.
 */

#include "frame_buffer.h"
#include "io.h"

/* I/O ports for the cursor */
#define FB_COMMAND_PORT       0x3D4
#define FB_DATA_PORT          0x3D5
#define FB_HIGH_BYTE_COMMAND  14
#define FB_LOW_BYTE_COMMAND   15

#define FB_SIZE (FB_WIDTH * FB_HEIGHT)      /* 2000 cells */

/* volatile: the compiler must really write to this memory every time,
   because the "memory" is actually the screen */
static volatile char *fb = (volatile char *) 0x000B8000;

static unsigned int cursor = 0;             /* cell where the next character goes */
static unsigned char fg_colour = FB_LIGHT_GREY;
static unsigned char bg_colour = FB_BLACK;

/* ---------------- low level ---------------- */

void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    fb[i * 2] = c;                                          /* the character */
    fb[i * 2 + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);       /* the colour */
}

void fb_move_cursor(unsigned short pos)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);    /* "the high byte is coming" */
    outb(FB_DATA_PORT, ((pos >> 8) & 0x00FF));      /* send the high 8 bits */
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);     /* "the low byte is coming" */
    outb(FB_DATA_PORT, pos & 0x00FF);               /* send the low 8 bits */
}

/* ---------------- helpers ---------------- */

/* Show the hardware cursor where our cursor is.
   After writing the very last cell the cursor is "off the end" (2000),
   so the hardware cursor stays on the last cell until something scrolls. */
static void update_cursor(void)
{
    if (cursor < FB_SIZE) {
        fb_move_cursor(cursor);
    } else {
        fb_move_cursor(FB_SIZE - 1);
    }
}

/* Move every line up by one, clear the bottom line and move the cursor up */
static void scroll(void)
{
    unsigned int i;

    for (i = 0; i < FB_SIZE - FB_WIDTH; i++) {
        fb[i * 2] = fb[(i + FB_WIDTH) * 2];             /* copy the cell one line below */
        fb[i * 2 + 1] = fb[(i + FB_WIDTH) * 2 + 1];
    }
    for (i = FB_SIZE - FB_WIDTH; i < FB_SIZE; i++) {
        fb_write_cell(i, ' ', fg_colour, bg_colour);
    }
    cursor -= FB_WIDTH;
}

/* ---------------- 2D API ---------------- */

void fb_clear(void)
{
    unsigned int i;

    for (i = 0; i < FB_SIZE; i++) {
        fb_write_cell(i, ' ', fg_colour, bg_colour);
    }
    cursor = 0;
    update_cursor();
}

void fb_move(unsigned short x, unsigned short y)
{
    if (x >= FB_WIDTH) {
        x = FB_WIDTH - 1;
    }
    if (y >= FB_HEIGHT) {
        y = FB_HEIGHT - 1;
    }
    cursor = y * FB_WIDTH + x;      /* 2D (x, y) -> 1D cell number */
    update_cursor();
}

unsigned short fb_get_x(void)
{
    unsigned int pos = (cursor < FB_SIZE) ? cursor : FB_SIZE - 1;
    return pos % FB_WIDTH;
}

unsigned short fb_get_y(void)
{
    unsigned int pos = (cursor < FB_SIZE) ? cursor : FB_SIZE - 1;
    return pos / FB_WIDTH;
}

void fb_set_colour(unsigned char fg, unsigned char bg)
{
    fg_colour = fg & 0x0F;
    bg_colour = bg & 0x0F;
}

void fb_newline(void)
{
    unsigned int row = cursor / FB_WIDTH;

    if (row >= FB_HEIGHT) {         /* cursor was just past the last cell */
        row = FB_HEIGHT - 1;
    }
    cursor = (row + 1) * FB_WIDTH;  /* start of the next line */
    if (cursor >= FB_SIZE) {
        scroll();
    }
    update_cursor();
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }
    if (cursor >= FB_SIZE) {        /* no room left: scroll first */
        scroll();
    }
    fb_write_cell(cursor, c, fg_colour, bg_colour);
    cursor++;
    update_cursor();
}

void fb_write_string(const char *s)
{
    while (*s != '\0') {
        fb_write_char(*s);
        s++;
    }
}

void fb_write_int(int n)
{
    char digits[10];                /* an int has at most 10 digits */
    unsigned int value;
    int count = 0;

    if (n < 0) {
        fb_write_char('-');
        value = -(unsigned int) n;  /* works for -2147483648 too */
    } else {
        value = n;
    }

    do {                            /* get the digits, last one first */
        digits[count] = '0' + (value % 10);
        value = value / 10;
        count++;
    } while (value > 0);

    while (count > 0) {             /* print them in the right order */
        count--;
        fb_write_char(digits[count]);
    }
}

void fb_write_hex(unsigned int n)
{
    const char *hex = "0123456789ABCDEF";
    int shift;

    fb_write_string("0x");
    for (shift = 28; shift >= 0; shift -= 4) {
        fb_write_char(hex[(n >> shift) & 0xF]);     /* 4 bits = one hex digit */
    }
}

void fb_backspace(void)
{
    if (cursor == 0) {
        return;                     /* nothing before the first cell */
    }
    cursor--;
    fb_write_cell(cursor, ' ', fg_colour, bg_colour);
    update_cursor();
}
