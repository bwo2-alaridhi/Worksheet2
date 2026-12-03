

#include "functions.h"
#include "frame_buffer.h"

static int tests_run = 0;
static int tests_passed = 0;

/* Print one test on row y: what was called, the answer, and PASS or FAIL */
static void check(unsigned short y, const char *label, int got, int expected)
{
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    fb_move(2, y);
    fb_write_string(label);
    fb_move(27, y);
    fb_write_string("= ");
    fb_write_int(got);

    fb_move(41, y);
    tests_run++;
    if (got == expected) {
        tests_passed++;
        fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
        fb_write_string("PASS");
    } else {
        fb_set_colour(FB_LIGHT_RED, FB_BLACK);
        fb_write_string("FAIL");
    }
}

/* Blue bar across the top of the screen */
static void title_bar(void)
{
    unsigned short x;

    fb_set_colour(FB_WHITE, FB_BLUE);
    fb_move(0, 0);
    for (x = 0; x < FB_WIDTH; x++) {
        fb_write_char(' ');
    }
    fb_move(1, 0);
    fb_write_string("Tiny OS - Worksheet 2 Part 1");
}

/* Task 2: call the C functions and check the results */
static void task2_tests(void)
{
    fb_set_colour(FB_YELLOW, FB_BLACK);
    fb_move(1, 2);
    fb_write_string("Task 2: C functions");

    check(3,  "sum_of_three(1, 2, 3)",    sum_of_three(1, 2, 3), 6);
    check(4,  "sum_of_three(-5, 10, 0)",  sum_of_three(-5, 10, 0), 5);
    check(5,  "max_of_three(4, 9, 2)",    max_of_three(4, 9, 2), 9);
    check(6,  "max_of_three(-1, -7, -3)", max_of_three(-1, -7, -3), -1);
    check(7,  "factorial(0)",             factorial(0), 1);
    check(8,  "factorial(5)",             factorial(5), 120);
    check(9,  "factorial(12)",            factorial(12), 479001600);
    check(10, "factorial(13) too big",    factorial(13), -1);
    check(11, "string_length(\"hello\")", (int) string_length("hello"), 5);
    check(12, "string_length(\"\")",      (int) string_length(""), 0);

    fb_move(2, 14);
    if (tests_passed == tests_run) {
        fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
    } else {
        fb_set_colour(FB_LIGHT_RED, FB_BLACK);
    }
    fb_write_int(tests_passed);
    fb_write_string(" of ");
    fb_write_int(tests_run);
    fb_write_string(" tests passed");
}

/* Draw a box with its top left corner at (x, y) using fb_move */
static void draw_box(unsigned short x, unsigned short y, unsigned short w, unsigned short h)
{
    unsigned short i;

    fb_set_colour(FB_WHITE, FB_BLACK);
    for (i = 0; i < w; i++) {
        fb_move(x + i, y);
        fb_write_char('-');
        fb_move(x + i, y + h - 1);
        fb_write_char('-');
    }
    for (i = 0; i < h; i++) {
        fb_move(x, y + i);
        fb_write_char('|');
        fb_move(x + w - 1, y + i);
        fb_write_char('|');
    }
    fb_move(x, y);                 fb_write_char('+');
    fb_move(x + w - 1, y);         fb_write_char('+');
    fb_move(x, y + h - 1);         fb_write_char('+');
    fb_move(x + w - 1, y + h - 1); fb_write_char('+');
}

/* ---- Task 3 self tests: these draw on the screen and then read the
        screen memory back to check it, so they run before the real screen  */


static int test_scrolling(void)
{
    volatile char *screen = (volatile char *) 0x000B8000;
    int i;

    fb_clear();
    for (i = 0; i < 30; i++) {
        fb_write_int(i);
        fb_newline();
    }
    return screen[0] == '6' && screen[FB_WIDTH * 2] == '7';
}

/* Write "AB", then backspace: the B should be gone and the cursor back at x = 1 */
static int test_backspace(void)
{
    volatile char *screen = (volatile char *) 0x000B8000;

    fb_clear();
    fb_write_string("AB");
    fb_backspace();
    return screen[0] == 'A' && screen[2] == ' ' && fb_get_x() == 1;
}

/* Print "label   PASS/FAIL" on row y of the right hand side */
static void show_result(unsigned short y, const char *label, int ok)
{
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    fb_move(50, y);
    fb_write_string(label);
    fb_move(66, y);
    if (ok) {
        fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
        fb_write_string("PASS");
    } else {
        fb_set_colour(FB_LIGHT_RED, FB_BLACK);
        fb_write_string("FAIL");
    }
}

/* Task 3: show what the framebuffer API can do */
static void task3_demo(int scroll_ok, int backspace_ok)
{
    unsigned char c;
    unsigned short x, y;

    fb_set_colour(FB_YELLOW, FB_BLACK);
    fb_move(48, 2);
    fb_write_string("Task 3: framebuffer API");

    /* numbers */
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    fb_move(50, 3);
    fb_write_string("int  ");
    fb_write_int(-2147483647 - 1);         
    fb_move(50, 4);
    fb_write_string("int  ");
    fb_write_int(0);
    fb_move(50, 5);
    fb_write_string("int  ");
    fb_write_int(2147483647);              
    fb_move(50, 6);
    fb_write_string("hex  ");
    fb_write_hex(0xCAFEBABE);

    /* all 16 colours as backgrounds, with the colour number on each */
    fb_move(50, 8);
    fb_write_string("16 background colours:");
    fb_move(48, 9);
    for (c = 0; c < 16; c++) {
        if (c < 8) {
            fb_set_colour(FB_WHITE, c);     
        } else {
            fb_set_colour(FB_BLACK, c);     
        }
        fb_write_char(' ');
        fb_write_char("0123456789ABCDEF"[c]);
    }

    /* text colours */
    fb_move(50, 10);
    fb_set_colour(FB_LIGHT_RED, FB_BLACK);
    fb_write_string("red ");
    fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("green ");
    fb_set_colour(FB_LIGHT_BLUE, FB_BLACK);
    fb_write_string("blue ");
    fb_set_colour(FB_YELLOW, FB_BLACK);
    fb_write_string("yellow");

    /* fb_move keeps the cursor on the screen */
    fb_move(200, 30);
    x = fb_get_x();
    y = fb_get_y();
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    fb_move(50, 11);
    fb_write_string("fb_move(200,30) -> (");
    fb_write_int(x);
    fb_write_char(',');
    fb_write_int(y);
    fb_write_char(')');

    /* results of the self tests that ran before this screen was drawn */
    show_result(12, "scrolling", scroll_ok);
    show_result(13, "backspace", backspace_ok);

    /* text placed anywhere with fb_move */
    fb_set_colour(FB_YELLOW, FB_BLACK);
    fb_move(1, 16);
    fb_write_string("fb_move(x, y) can put text anywhere:");
    draw_box(20, 18, 40, 5);
    fb_set_colour(FB_LIGHT_CYAN, FB_BLACK);
    fb_move(28, 20);
    fb_write_string("a box drawn with fb_move");

    /* the two bottom corners of the screen */
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    fb_move(0, 24);
    fb_write_string("(0,24)");
    fb_move(73, 24);
    fb_write_string("(79,24)");         

    /* leave the blinking cursor somewhere we can see it */
    fb_move(50, 14);
    fb_write_string("cursor ends here ->");
}

int kmain(void)
{
    int scroll_ok, backspace_ok;

    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    scroll_ok = test_scrolling();
    backspace_ok = test_backspace();

    fb_clear();
    title_bar();
    task2_tests();
    task3_demo(scroll_ok, backspace_ok);

    /* Back in loader.asm this return value is in EAX,
       so logQ.txt should end with EAX=00000006 */
    return sum_of_three(1, 2, 3);
}
