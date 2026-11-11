#include "test.h"

int t_tests, t_failures, t_cur_failed;

int t_summary(void) {
    printf("%d tests, %d failures\n", t_tests, t_failures);
    return t_failures != 0;
}
