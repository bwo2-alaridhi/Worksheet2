/* functions.c - Task 2: some C functions that the kernel calls */

#include "functions.h"

int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int max_of_three(int a, int b, int c)
{
    int max = a;
    if (b > max) {
        max = b;
    }
    if (c > max) {
        max = c;
    }
    return max;
}

int factorial(int n)
{
    if (n < 0 || n > 12) {     
        return -1;
    }
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);    
}

unsigned int string_length(const char *s)
{
    unsigned int length = 0;
    while (s[length] != '\0') {
        length++;
    }
    return length;
}
