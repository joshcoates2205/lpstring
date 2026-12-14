/*
 * revfile: write the contents of one file to another in reverse order.
 *
 *     revfile input.txt output.txt
 *
 * Based on the reverseString function from my original coursework, with
 * fixes: the file is read into a heap buffer (not a variable-length array
 * on the stack), every I/O call is checked, and a trailing newline stays at
 * the end of the output instead of moving to the front.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(const char *what, const char *path)
{
    fprintf(stderr, "revfile: %s '%s': %s\n", what, path, strerror(errno));
    return 1;
}

int main(int argc, char *argv[])
{
    FILE *in, *out;
    char *buf;
    long size;
    size_t len, i, body;

    if (argc != 3) {
        fprintf(stderr, "usage: %s INPUT OUTPUT\n", argv[0]);
        return 2;
    }

    in = fopen(argv[1], "rb");
    if (in == NULL) {
        return fail("cannot open", argv[1]);
    }
    if (fseek(in, 0, SEEK_END) != 0 || (size = ftell(in)) < 0 || fseek(in, 0, SEEK_SET) != 0) {
        fclose(in);
        return fail("cannot size", argv[1]);
    }

    len = (size_t)size;
    buf = malloc(len > 0 ? len : 1);
    if (buf == NULL) {
        fclose(in);
        fputs("revfile: out of memory\n", stderr);
        return 1;
    }
    if (fread(buf, 1, len, in) != len) {
        free(buf);
        fclose(in);
        return fail("cannot read", argv[1]);
    }
    fclose(in);

    /* Reverse everything except a single trailing newline, if there is one. */
    body = (len > 0 && buf[len - 1] == '\n') ? len - 1 : len;
    for (i = 0; i < body / 2; i++) {
        char tmp = buf[i];
        buf[i] = buf[body - 1 - i];
        buf[body - 1 - i] = tmp;
    }

    out = fopen(argv[2], "wb");
    if (out == NULL) {
        free(buf);
        return fail("cannot open", argv[2]);
    }
    if (fwrite(buf, 1, len, out) != len) {
        free(buf);
        fclose(out);
        return fail("cannot write", argv[2]);
    }
    free(buf);
    if (fclose(out) != 0) {
        return fail("cannot close", argv[2]);
    }
    return 0;
}
