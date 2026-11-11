#ifndef EPSILON_TEST_H
#define EPSILON_TEST_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int t_tests, t_failures, t_cur_failed;

#define TEST(name) static void test_##name(void)

#define RUN(name) do { \
    t_cur_failed = 0; t_tests++; \
    test_##name(); \
    if (t_cur_failed) { t_failures++; printf("FAIL %s\n", #name); } \
} while (0)

#define T_FAIL(...) do { \
    printf("%s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); \
    t_cur_failed = 1; \
} while (0)

#define CHECK(cond) do { if (!(cond)) T_FAIL("CHECK failed: %s", #cond); } while (0)

#define CHECK_U64(got, want) do { \
    uint64_t t_g_ = (got), t_w_ = (want); \
    if (t_g_ != t_w_) T_FAIL("CHECK_U64 failed: %s = %" PRIu64 ", want %" PRIu64, #got, t_g_, t_w_); \
} while (0)

#define CHECK_STR(got, want) do { \
    const char *t_g_ = (got), *t_w_ = (want); \
    if (!t_g_ || !t_w_ || strcmp(t_g_, t_w_) != 0) \
        T_FAIL("CHECK_STR failed: %s\n  got:  \"%s\"\n  want: \"%s\"", #got, \
               t_g_ ? t_g_ : "(null)", t_w_ ? t_w_ : "(null)"); \
} while (0)

static int t_summary(void) {
    printf("%d tests, %d failures\n", t_tests, t_failures);
    return t_failures != 0;
}

#endif
