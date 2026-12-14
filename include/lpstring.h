/*
 * lpstring: a small length-prefixed string library for C.
 *
 * An lpstring stores its length in front of its characters, in a single
 * heap allocation, with no terminating null byte:
 *
 *     +----------------+---+---+---+---+---+
 *     | length (size_t)| H | e | l | l | o |
 *     +----------------+---+---+---+---+---+
 *     ^ lpstring * points here
 *
 * Compared with C's null-terminated strings this gives O(1) length,
 * strings that may contain '\0' bytes, and no scanning for a terminator.
 *
 * Error handling: functions never exit or print. Functions that can fail
 * return NULL or -1 and set errno (EINVAL for bad arguments, ENOMEM when
 * memory runs out, EOVERFLOW when a result would be too long).
 */
#ifndef LPSTRING_H
#define LPSTRING_H

#include <stddef.h>

typedef struct lpstring lpstring;

/* Create a new lpstring from a null-terminated C string.
 * Returns NULL (errno set) if cstr is NULL or memory runs out. */
lpstring *lps_new(const char *cstr);

/* Create a new lpstring from len bytes, which may include '\0' bytes.
 * bytes may be NULL only when len is 0. Returns NULL (errno set) on failure. */
lpstring *lps_from_bytes(const char *bytes, size_t len);

/* Free an lpstring. Passing NULL is safe and does nothing. */
void lps_free(lpstring *s);

/* Number of characters stored. Returns 0 for NULL. */
size_t lps_length(const lpstring *s);

/* Read-only pointer to the characters. NOT null-terminated: use
 * lps_length() for the size. Returns NULL for NULL. */
const char *lps_data(const lpstring *s);

/* Return a newly allocated null-terminated copy that the caller must free().
 * Any '\0' bytes inside the string will cut the C string short.
 * Returns NULL (errno set) on failure. */
char *lps_to_cstr(const lpstring *s);

/* Make *dest an independent copy of src. If *dest is NULL a new string is
 * allocated; otherwise *dest is resized in place (it may move).
 * Returns 0 on success, -1 on failure (errno set, *dest unchanged). */
int lps_copy(lpstring **dest, const lpstring *src);

/* Append src to the end of *dest, resizing *dest (it may move).
 * If *dest is NULL it becomes a copy of src. src may be *dest itself.
 * Returns 0 on success, -1 on failure (errno set, *dest unchanged). */
int lps_concat(lpstring **dest, const lpstring *src);

/* Compare two lpstrings byte by byte, like strcmp: negative, zero or
 * positive. A shorter string that is a prefix of a longer one sorts first. */
int lps_compare(const lpstring *a, const lpstring *b);

/* Compare an lpstring with a null-terminated C string, like strcmp. */
int lps_compare_cstr(const lpstring *a, const char *cstr);

/* Convenience: 1 if equal, 0 if not. */
int lps_equal(const lpstring *a, const lpstring *b);

#endif /* LPSTRING_H */
