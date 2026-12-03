#ifndef INCLUDE_FRAME_BUFFER_H
#define INCLUDE_FRAME_BUFFER_H

/* The screen is 80 columns x 25 rows of characters */
#define FB_WIDTH  80
#define FB_HEIGHT 25

/* The 16 colours the VGA text screen can show */
#define FB_BLACK          0
#define FB_BLUE           1
#define FB_GREEN          2
#define FB_CYAN           3
#define FB_RED            4
#define FB_MAGENTA        5
#define FB_BROWN          6
#define FB_LIGHT_GREY     7
#define FB_DARK_GREY      8
#define FB_LIGHT_BLUE     9
#define FB_LIGHT_GREEN   10
#define FB_LIGHT_CYAN    11
#define FB_LIGHT_RED     12
#define FB_LIGHT_MAGENTA 13
#define FB_YELLOW        14
#define FB_WHITE         15

/* ---- Low level functions (chapter 4 of the book) ---- */

/* Write character c with colours fg/bg into cell i (0 = top left, 1999 = bottom right) */
void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg);

/* Move the blinking hardware cursor to cell pos */
void fb_move_cursor(unsigned short pos);

/* ---- 2D API ---- */

/* Fill the screen with spaces in the current colours and put the cursor at (0, 0) */
void fb_clear(void);

/* Move the cursor to column x (0-79) and row y (0-24). Bigger values are
   clamped to the edge of the screen. */
void fb_move(unsigned short x, unsigned short y);

/* Where the cursor is now */
unsigned short fb_get_x(void);
unsigned short fb_get_y(void);

/* Set the text colour (fg) and background colour (bg) for everything written after this */
void fb_set_colour(unsigned char fg, unsigned char bg);

/* Write one character at the cursor and move the cursor on.
   '\n' starts a new line. When the bottom of the screen is reached the
   screen scrolls up by one line. */
void fb_write_char(char c);

/* Write a string / a signed number / a number in hex (0x0000002A) */
void fb_write_string(const char *s);
void fb_write_int(int n);
void fb_write_hex(unsigned int n);

/* Move to the start of the next line */
void fb_newline(void);

/* Delete the character before the cursor (used for the keyboard in part 2) */
void fb_backspace(void);

#endif /* INCLUDE_FRAME_BUFFER_H */
