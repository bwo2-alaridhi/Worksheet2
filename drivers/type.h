#ifndef INCLUDE_TYPES_H
#define INCLUDE_TYPES_H

/* The worksheet calls this file types.h, but the code it gives includes
   "drivers/type.h" and "type.h", so it is called type.h here. */

typedef unsigned int   u32int;
typedef          int   s32int;
typedef unsigned short u16int;
typedef          short s16int;
typedef unsigned char  u8int;
typedef          char  s8int;

/* Frame buffer colors */
#define BLACK      0
#define BLUE       1
#define LIGHT_GREY 7

#endif
