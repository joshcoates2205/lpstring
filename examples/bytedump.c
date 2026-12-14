/*
 * bytedump: print the raw bytes of values in memory, then show how an
 * lpstring is laid out (length header first, then the characters).
 *
 * Based on the printBytes function from my original coursework, fixed to
 * read memory one byte at a time through an unsigned char pointer.
 */
#include <stdio.h>

#include "lpstring.h"

static void print_bytes(const void *ptr, size_t num_bytes)
{
    const unsigned char *byte = ptr; /* unsigned char = exactly one byte */
    size_t i;

    printf("Starting at memory address %p :\n", ptr);
    for (i = 0; i < num_bytes; i++) {
        printf("%03zu: %u\n", i + 1, (unsigned)byte[i]);
    }
    printf("\n");
}

int main(void)
{
    int values[] = {2, 6, 9, 0};
    lpstring *s;

    puts("An int array {2, 6, 9, 0}, byte by byte:");
    print_bytes(values, sizeof values);

    s = lps_new("Hi!");
    if (s == NULL) {
        perror("lps_new");
        return 1;
    }

    printf("The lpstring \"Hi!\": a length header of %zu bytes, then %zu characters"
           " with no terminating null:\n", sizeof(size_t), lps_length(s));
    print_bytes(s, sizeof(size_t) + lps_length(s));

    lps_free(s);
    return 0;
}
