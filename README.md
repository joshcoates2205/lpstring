# lpstring

[![ci](https://github.com/joshcoates2205/lpstring/actions/workflows/ci.yml/badge.svg)](https://github.com/joshcoates2205/lpstring/actions/workflows/ci.yml)

A small, dependency-free **length-prefixed string library in C99**. Each string stores its length in front of its characters in a single heap allocation, with no terminating null byte, so length is O(1), strings can contain `'\0'`, and appending never has to scan for the end.

Built with strict compiler warnings, unit tests, AddressSanitizer, UndefinedBehaviorSanitizer and Valgrind, all run automatically on every push.

## Memory layout

```
 lpstring *s ──▶ ┌────────────────────────┬────┬────┬────┐
                 │ length: 3 (size_t)     │ 'H'│ 'i'│ '!'│
                 └────────────────────────┴────┴────┴────┘
                   8 bytes on 64-bit        characters, no '\0'
```

The `bytedump` example prints this layout from real memory:

```
The lpstring "Hi!": a length header of 8 bytes, then 3 characters with no terminating null:
001: 3      ┐
002: 0      │
  ...       │ length = 3, little-endian size_t
008: 0      ┘
009: 72     'H'
010: 105    'i'
011: 33     '!'
```

The struct uses a C99 flexible array member, so the header and the characters live in one allocation:

```c
struct lpstring {
    size_t length;
    char data[];
};
```

## API

```c
#include "lpstring.h"

lpstring *s = lps_new("Hello");          /* from a C string           */
lpstring *t = lps_from_bytes(buf, len);   /* from bytes, '\0' allowed  */

size_t      n = lps_length(s);            /* O(1)                      */
const char *p = lps_data(s);              /* NOT null-terminated       */
char       *c = lps_to_cstr(s);           /* malloc'd copy; free() it  */

lps_copy(&dest, s);                       /* dest = copy of s          */
lps_concat(&dest, t);                     /* dest += t (t may be dest) */

lps_compare(s, t);                        /* <0, 0, >0 like strcmp     */
lps_compare_cstr(s, "Hello");
lps_equal(s, t);                          /* 1 or 0                    */

lps_free(s);                              /* NULL-safe                 */
```

Printing an lpstring safely, since it is not null-terminated:

```c
printf("%.*s\n", (int)lps_length(s), lps_data(s));
```

## Design decisions

- **No exits, no printing.** Library functions never call `exit()` or print. Failures return `NULL` or `-1` and set `errno` (`EINVAL`, `ENOMEM`, `EOVERFLOW`), so the caller decides what to do.
- **Failed operations leave the destination untouched.** `lps_copy` and `lps_concat` assign `realloc`'s result to a temporary, so the original string survives an out-of-memory error.
- **Resizing in place.** `lps_copy` and `lps_concat` take `lpstring **` and `realloc` the destination, so it keeps its address when the allocator can grow it in place.
- **Self-append is safe.** In `lps_concat(&s, s)`, `realloc` may move `s` and leave the source pointer dangling. The function detects this and copies from the new location.
- **Overflow checks.** Lengths that would overflow `size_t` when the header is added are rejected with `EOVERFLOW`.
- **`size_t` for lengths.** A length can never be negative, and `size_t` matches `strlen`, `memcpy` and `malloc`.

## Building and testing

Requires a C99 compiler and `make`. Valgrind is optional.

```bash
make              # library (build/liblpstring.a) and examples
make test         # unit tests plus an end-to-end check of revfile
make sanitize     # tests and demo under AddressSanitizer and UBSan
make valgrind     # tests and demo under Valgrind's leak checker
make clean
```

Everything compiles with `-std=c99 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror`.

The test suite (75 checks) covers creation, the exact memory layout, embedded null bytes, conversion to C strings, copying into new, existing and identical strings, appending (including to itself, repeatedly, so `realloc` moves the block), ordering and equality, rejected arguments and oversized lengths. GitHub Actions runs it with both gcc and clang, then under the sanitizers and Valgrind.

## Examples

| Program | What it shows |
| --- | --- |
| `build/demo` | A tour of the API: create, copy, compare and concatenate |
| `build/bytedump` | Raw bytes of an int array and of an lpstring, showing the layout above |
| `build/revfile IN OUT` | Writes a file's contents in reverse, keeping a trailing newline at the end |

```
$ ./build/demo
hello      |Hello| is 5 characters long (0x556b4f9b82a0)
copy       |Hello| is 5 characters long (0x556b4f9b92f0)
compare(hello, copy)    = 0
...
concat     |Hello World!| is 12 characters long (0x556b4f9b92f0)
```

In this run, `copy` kept its address after the concatenation because `realloc` could grow it in place. That depends on the allocator, so the code never relies on it.

## Background

lpstring grew out of a string library I first wrote for a C programming module at the University of Exeter (100/100). This version is a rewrite as a standalone project, with a cleaner API, return codes instead of exiting on errors, and a full test and memory-checking setup.

The `bytedump` and `revfile` examples come from the same work, with fixes:

- **bytedump** read memory through an `int *`, so it printed whole integers instead of single bytes. It now reads through `unsigned char *`.
- **revfile** read into a variable-length array on the stack (not valid ANSI C, and a stack overflow for large files), and stored `fgetc`'s result in a `char`, which breaks the `EOF` check. It now reads into a heap buffer with every I/O call checked.

## Licence

MIT. See [LICENSE](LICENSE).
