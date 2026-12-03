#ifndef INCLUDE_FUNCTIONS_H
#define INCLUDE_FUNCTIONS_H

/* Task 2: C functions called from our kernel */

/* From chapter 3 of the book: adds three numbers */
int sum_of_three(int arg1, int arg2, int arg3);

/* Returns the biggest of three numbers */
int max_of_three(int a, int b, int c);

/* n! = 1 * 2 * ... * n, written with recursion so it needs a working stack.
   Returns -1 if n is negative or the answer does not fit in an int (n > 12). */
int factorial(int n);

/* Number of characters in a string (like strlen, which we don't have) */
unsigned int string_length(const char *s);

#endif /* INCLUDE_FUNCTIONS_H */
