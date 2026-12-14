#include "lpstring.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/*
 * Memory layout: one allocation holding the length, immediately followed by
 * the characters. The flexible array member means sizeof(struct lpstring)
 * is just the header, and data[] runs on past it.
 */
struct lpstring {
    size_t length;
    char data[];
};

/* Largest length we can store without size_t overflow in the allocation. */
#define LPS_MAX_LENGTH (SIZE_MAX - sizeof(struct lpstring))

/* Bytes needed for a string of len characters. Caller checks len first. */
static size_t alloc_size(size_t len)
{
    return sizeof(struct lpstring) + len;
}

lpstring *lps_from_bytes(const char *bytes, size_t len)
{
    lpstring *s;

    if (bytes == NULL && len != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (len > LPS_MAX_LENGTH) {
        errno = EOVERFLOW;
        return NULL;
    }

    s = malloc(alloc_size(len));
    if (s == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    s->length = len;
    if (len > 0) {
        memcpy(s->data, bytes, len);
    }
    return s;
}

lpstring *lps_new(const char *cstr)
{
    if (cstr == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return lps_from_bytes(cstr, strlen(cstr));
}

void lps_free(lpstring *s)
{
    free(s);
}

size_t lps_length(const lpstring *s)
{
    return s == NULL ? 0 : s->length;
}

const char *lps_data(const lpstring *s)
{
    return s == NULL ? NULL : s->data;
}

char *lps_to_cstr(const lpstring *s)
{
    char *out;

    if (s == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (s->length == SIZE_MAX) {
        errno = EOVERFLOW;
        return NULL;
    }

    out = malloc(s->length + 1);
    if (out == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    memcpy(out, s->data, s->length);
    out[s->length] = '\0';
    return out;
}

int lps_copy(lpstring **dest, const lpstring *src)
{
    lpstring *resized;

    if (dest == NULL || src == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (*dest == src) {
        return 0; /* copying a string onto itself changes nothing */
    }

    /* realloc(NULL, n) behaves like malloc(n), so this also covers *dest == NULL.
     * Assign to a temporary so *dest survives if realloc fails. */
    resized = realloc(*dest, alloc_size(src->length));
    if (resized == NULL) {
        errno = ENOMEM;
        return -1;
    }

    resized->length = src->length;
    memcpy(resized->data, src->data, src->length);
    *dest = resized;
    return 0;
}

int lps_concat(lpstring **dest, const lpstring *src)
{
    lpstring *resized;
    size_t old_len, add_len;
    int appending_self;

    if (dest == NULL || src == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (*dest == NULL) {
        return lps_copy(dest, src);
    }

    old_len = (*dest)->length;
    add_len = src->length;
    if (add_len > LPS_MAX_LENGTH - old_len) {
        errno = EOVERFLOW;
        return -1;
    }

    /* If src is *dest, realloc may move it and leave src dangling.
     * Remember that, and copy from the new location afterwards. */
    appending_self = (*dest == src);

    resized = realloc(*dest, alloc_size(old_len + add_len));
    if (resized == NULL) {
        errno = ENOMEM;
        return -1;
    }

    if (appending_self) {
        memcpy(resized->data + old_len, resized->data, add_len);
    } else {
        memcpy(resized->data + old_len, src->data, add_len);
    }
    resized->length = old_len + add_len;
    *dest = resized;
    return 0;
}

/* Shared comparison over two byte ranges, ordered like strcmp. */
static int compare_bytes(const char *a, size_t alen, const char *b, size_t blen)
{
    size_t common = alen < blen ? alen : blen;
    int diff = common > 0 ? memcmp(a, b, common) : 0;

    if (diff != 0) {
        return diff;
    }
    if (alen == blen) {
        return 0;
    }
    return alen < blen ? -1 : 1;
}

int lps_compare(const lpstring *a, const lpstring *b)
{
    return compare_bytes(lps_data(a), lps_length(a), lps_data(b), lps_length(b));
}

int lps_compare_cstr(const lpstring *a, const char *cstr)
{
    if (cstr == NULL) {
        cstr = "";
    }
    return compare_bytes(lps_data(a), lps_length(a), cstr, strlen(cstr));
}

int lps_equal(const lpstring *a, const lpstring *b)
{
    return lps_compare(a, b) == 0;
}
