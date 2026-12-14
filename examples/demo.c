/*
 * demo: a tour of the lpstring API.
 */
#include <stdio.h>
#include <stdlib.h>

#include "lpstring.h"

/* Print an lpstring safely: it is not null-terminated, so use %.*s. */
static void show(const char *label, const lpstring *s)
{
    printf("%-10s |%.*s| is %zu characters long (%p)\n",
           label, (int)lps_length(s), lps_data(s), lps_length(s), (const void *)s);
}

int main(void)
{
    lpstring *hello = lps_new("Hello");
    lpstring *world = lps_new(" World!");
    lpstring *copy = NULL;
    int status = 0;

    if (hello == NULL || world == NULL) {
        perror("lps_new");
        status = 1;
        goto done;
    }

    show("hello", hello);

    if (lps_copy(&copy, hello) != 0) {
        perror("lps_copy");
        status = 1;
        goto done;
    }
    show("copy", copy);

    printf("compare(hello, copy)    = %d\n", lps_compare(hello, copy));
    printf("compare(hello, world)   = %d\n", lps_compare(hello, world) != 0);
    printf("compare(hello, \"Hello\")  = %d\n", lps_compare_cstr(hello, "Hello"));
    printf("compare(hello, \"HelloX\") = %d\n", lps_compare_cstr(hello, "HelloX") != 0);
    printf("compare(hello, \"Hella\")  = %d\n", lps_compare_cstr(hello, "Hella") != 0);

    if (lps_concat(&copy, world) != 0) {
        perror("lps_concat");
        status = 1;
        goto done;
    }
    show("concat", copy);

done:
    /* Every string is freed exactly once, so nothing leaks. */
    lps_free(hello);
    lps_free(world);
    lps_free(copy);
    return status;
}
