/*
 * Unit tests for lpstring, using a minimal assert-style harness so the
 * project has no dependencies. Run with `make test` (or `make sanitize`).
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lpstring.h"

static int checks = 0;
static int failures = 0;

#define CHECK(cond) do {                                                     \
        checks++;                                                            \
        if (!(cond)) {                                                       \
            failures++;                                                      \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                    \
    } while (0)

/* True if s holds exactly the C string expected (no terminator needed). */
static int holds(const lpstring *s, const char *expected)
{
    size_t n = strlen(expected);
    return lps_length(s) == n && memcmp(lps_data(s), expected, n) == 0;
}

static void test_new_and_length(void)
{
    lpstring *s = lps_new("Hello");
    CHECK(s != NULL);
    CHECK(lps_length(s) == 5);
    CHECK(holds(s, "Hello"));
    lps_free(s);
}

static void test_empty_string(void)
{
    lpstring *s = lps_new("");
    CHECK(s != NULL);
    CHECK(lps_length(s) == 0);
    CHECK(lps_compare_cstr(s, "") == 0);
    lps_free(s);
}

static void test_memory_layout_is_length_then_characters(void)
{
    lpstring *s = lps_new("abc");
    size_t stored;
    const unsigned char *raw = (const unsigned char *)s;

    memcpy(&stored, raw, sizeof stored);
    CHECK(stored == 3);
    CHECK(memcmp(raw + sizeof(size_t), "abc", 3) == 0);
    CHECK(lps_data(s) == (const char *)raw + sizeof(size_t));
    lps_free(s);
}

static void test_embedded_null_bytes_are_kept(void)
{
    const char bytes[] = {'a', '\0', 'b'};
    lpstring *s = lps_from_bytes(bytes, sizeof bytes);
    CHECK(s != NULL);
    CHECK(lps_length(s) == 3);
    CHECK(memcmp(lps_data(s), bytes, 3) == 0);
    lps_free(s);
}

static void test_to_cstr_is_null_terminated_copy(void)
{
    lpstring *s = lps_new("Hello");
    char *c = lps_to_cstr(s);
    CHECK(c != NULL);
    CHECK(strcmp(c, "Hello") == 0);
    CHECK(c != lps_data(s));
    free(c);
    lps_free(s);
}

static void test_copy_into_null_allocates_new_string(void)
{
    lpstring *src = lps_new("Hello");
    lpstring *dest = NULL;
    CHECK(lps_copy(&dest, src) == 0);
    CHECK(dest != NULL && dest != src);
    CHECK(holds(dest, "Hello"));
    lps_free(src);
    lps_free(dest);
}

static void test_copy_replaces_existing_contents(void)
{
    lpstring *src = lps_new("short");
    lpstring *dest = lps_new("a much longer string");
    CHECK(lps_copy(&dest, src) == 0);
    CHECK(holds(dest, "short"));
    lps_free(src);
    lps_free(dest);
}

static void test_copy_is_independent_of_source(void)
{
    lpstring *src = lps_new("abc");
    lpstring *dest = NULL;
    lpstring *other = lps_new("xyz");
    CHECK(lps_copy(&dest, src) == 0);
    CHECK(lps_copy(&src, other) == 0); /* change src after copying */
    CHECK(holds(dest, "abc"));
    lps_free(src);
    lps_free(dest);
    lps_free(other);
}

static void test_copy_onto_itself_is_a_no_op(void)
{
    lpstring *s = lps_new("same");
    lpstring *before = s;
    CHECK(lps_copy(&s, s) == 0);
    CHECK(s == before);
    CHECK(holds(s, "same"));
    lps_free(s);
}

static void test_concat_appends(void)
{
    lpstring *a = lps_new("Hello");
    lpstring *b = lps_new(" World!");
    CHECK(lps_concat(&a, b) == 0);
    CHECK(holds(a, "Hello World!"));
    CHECK(lps_length(a) == 12);
    CHECK(holds(b, " World!")); /* source unchanged */
    lps_free(a);
    lps_free(b);
}

static void test_concat_onto_null_and_empty(void)
{
    lpstring *src = lps_new("abc");
    lpstring *empty = lps_new("");
    lpstring *none = NULL;
    CHECK(lps_concat(&none, src) == 0);
    CHECK(holds(none, "abc"));
    CHECK(lps_concat(&empty, src) == 0);
    CHECK(holds(empty, "abc"));
    CHECK(lps_concat(&empty, empty) == 0); /* append a string to itself */
    CHECK(holds(empty, "abcabc"));
    lps_free(src);
    lps_free(empty);
    lps_free(none);
}

static void test_concat_with_itself(void)
{
    lpstring *s = lps_new("ab");
    int i;
    for (i = 0; i < 10; i++) { /* grow repeatedly so realloc is likely to move it */
        CHECK(lps_concat(&s, s) == 0);
    }
    CHECK(lps_length(s) == 2u << 10);
    CHECK(memcmp(lps_data(s), "abab", 4) == 0);
    CHECK(memcmp(lps_data(s) + lps_length(s) - 2, "ab", 2) == 0);
    lps_free(s);
}

static void test_compare_matches_original_coursework_cases(void)
{
    lpstring *ms = lps_new("Hello");
    lpstring *ms2 = lps_new("World!");
    lpstring *copy = NULL;
    CHECK(lps_copy(&copy, ms) == 0);

    CHECK(lps_compare(ms, copy) == 0);
    CHECK(lps_compare(ms, ms2) != 0);
    CHECK(lps_compare_cstr(ms, "Hello") == 0);
    CHECK(lps_compare_cstr(ms, "HelloX") != 0);
    CHECK(lps_compare_cstr(ms, "Hella") != 0);

    lps_free(ms);
    lps_free(ms2);
    lps_free(copy);
}

static void test_compare_orders_like_strcmp(void)
{
    lpstring *a = lps_new("apple");
    lpstring *b = lps_new("banana");
    lpstring *app = lps_new("app");
    CHECK(lps_compare(a, b) < 0);
    CHECK(lps_compare(b, a) > 0);
    CHECK(lps_compare(app, a) < 0);  /* a prefix sorts first */
    CHECK(lps_compare(a, app) > 0);
    CHECK(lps_equal(a, a));
    CHECK(!lps_equal(a, b));
    lps_free(a);
    lps_free(b);
    lps_free(app);
}

static void test_bad_arguments_fail_cleanly(void)
{
    lpstring *s = lps_new("x");
    lpstring *unchanged = s;

    errno = 0;
    CHECK(lps_new(NULL) == NULL);
    CHECK(errno == EINVAL);

    errno = 0;
    CHECK(lps_from_bytes(NULL, 3) == NULL);
    CHECK(errno == EINVAL);

    CHECK(lps_copy(NULL, s) == -1);
    CHECK(lps_copy(&s, NULL) == -1);
    CHECK(lps_concat(NULL, s) == -1);
    CHECK(lps_concat(&s, NULL) == -1);
    CHECK(s == unchanged && holds(s, "x"));

    CHECK(lps_length(NULL) == 0);
    CHECK(lps_data(NULL) == NULL);
    CHECK(lps_to_cstr(NULL) == NULL);
    lps_free(NULL); /* must not crash */
    lps_free(s);
}

static void test_oversized_length_is_rejected(void)
{
    errno = 0;
    CHECK(lps_from_bytes("x", SIZE_MAX) == NULL);
    CHECK(errno == EOVERFLOW);
}

int main(void)
{
    test_new_and_length();
    test_empty_string();
    test_memory_layout_is_length_then_characters();
    test_embedded_null_bytes_are_kept();
    test_to_cstr_is_null_terminated_copy();
    test_copy_into_null_allocates_new_string();
    test_copy_replaces_existing_contents();
    test_copy_is_independent_of_source();
    test_copy_onto_itself_is_a_no_op();
    test_concat_appends();
    test_concat_onto_null_and_empty();
    test_concat_with_itself();
    test_compare_matches_original_coursework_cases();
    test_compare_orders_like_strcmp();
    test_bad_arguments_fail_cleanly();
    test_oversized_length_is_rejected();

    printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
