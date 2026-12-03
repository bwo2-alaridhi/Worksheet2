

#include "terminal.h"
#include "frame_buffer.h"
#include "input_buffer.h"
#include "interrupts.h"
#include "hardware_interrupt_enabler.h"
#include "io.h"
#include "functions.h"

#define LINE_SIZE  128                  
#define PROMPT     "myos> "
#define OS_VERSION "Tiny OS version 0.2 (Worksheet 2 Part 2)"

/* qemu switches itself off when 0x2000 is written to this port (ACPI) */
#define QEMU_SHUTDOWN_PORT  0x604
#define QEMU_SHUTDOWN_VALUE 0x2000

struct command {
    const char *name;
    const char *help;
    void (*function)(char *args);
};

static void command_help(char *args);
static void command_echo(char *args);
static void command_clear(char *args);
static void command_version(char *args);
static void command_shutdown(char *args);

static struct command commands[] = {
    { "help",     "show this list of commands",      command_help },
    { "echo",     "echo [text] - print the text",    command_echo },
    { "clear",    "clear the screen",                command_clear },
    { "version",  "show the OS version",             command_version },
    { "shutdown", "switch the computer off",         command_shutdown },
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

/* 1 if the two strings are the same (we have no strcmp) */
static int string_equal(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}



static void command_help(char *args)
{
    unsigned int i;

    (void) args;                        
    fb_write_string("Commands:");
    fb_newline();
    for (i = 0; i < COMMAND_COUNT; i++) {
        fb_write_string("  ");
        fb_write_string(commands[i].name);
        fb_move(12, fb_get_y());        
        fb_write_string(commands[i].help);
        fb_newline();
    }
}

static void command_echo(char *args)
{
    fb_write_string(args);
    fb_newline();
}

static void command_clear(char *args)
{
    (void) args;
    fb_clear();
}

static void command_version(char *args)
{
    (void) args;
    fb_write_string(OS_VERSION);
    fb_newline();
}

static void command_shutdown(char *args)
{
    (void) args;
    fb_write_string("Shutting down...");
    fb_newline();
    disable_hardware_interrupts();    
    outw(QEMU_SHUTDOWN_PORT, QEMU_SHUTDOWN_VALUE);

    /* only gets here if the power-off didn't work (e.g. not running in qemu) */
    fb_write_string("It is now safe to turn off your computer.");
    while (1) {
    }
}


static void run_line(char *line)
{
    char *name;
    char *args;
    unsigned int i;

    while (*line == ' ') {              
        line++;
    }
    if (*line == '\0') {
        return;                         
    }

    name = line;
    while (*line != ' ' && *line != '\0') {
        line++;                         
    }
    if (*line == ' ') {
        *line = '\0';                   
        line++;
        while (*line == ' ') {         
            line++;
        }
    }
    args = line;                        

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (string_equal(name, commands[i].name)) {
            commands[i].function(args); 
            return;
        }
    }

    fb_set_colour(FB_LIGHT_RED, FB_BLACK);
    fb_write_string("Unknown command: ");
    fb_write_string(name);
    fb_write_string(" (type help to see the commands)");
    fb_newline();
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
}

void terminal_main(void)
{
    char line[LINE_SIZE];

    /* Part 2 task 1: set up the IDT and the PIC, then let interrupts in */
    interrupts_install_idt();
    enable_hardware_interrupts();

    /* Wait for any key, using getc from somewhere other than readline */
    fb_set_colour(FB_YELLOW, FB_BLACK);
    fb_move(1, 23);
    fb_write_string("Press any key to start the terminal (Part 2)");
    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    fb_move(69, 14);                    
    while (getc() == 0) {
        wait_for_input();
    }

    fb_set_colour(FB_LIGHT_GREY, FB_BLACK);
    fb_clear();
    fb_set_colour(FB_YELLOW, FB_BLACK);
    fb_write_string("Tiny OS terminal - type help to see the commands");
    fb_newline();
    fb_newline();

    while (1) {
        fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
        fb_write_string(PROMPT);
        fb_set_colour(FB_LIGHT_GREY, FB_BLACK);    
        keyboard_start_new_line();      

        if (readline(line, LINE_SIZE) > 0) {
            run_line(line);
        }
    }
}
