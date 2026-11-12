#include "test.h"
#include "helpers.h"

static uint64_t v[8];
TEST(procedures_and_order) {
    CHECK(t_run("нужно А, Б; начало ДваА(21); стоп конец*", "результат,вв,аа,бб", v) == E_OK);
    CHECK(v[0] == 42 && v[1] == 1 && v[2] == 2 && v[3] == 3);            /* В once, then А, then Б */
    CHECK(t_run("нужно Б, А; начало стоп конец*", "аа,бб", v) == E_OK && v[0] == 3 && v[1] == 2);
    CHECK(t_run("нужно Б-1, В-3; начало стоп конец*", "бб", v) == E_OK && v[0] == 2);
}
TEST(versions) {
    CHECK(t_err("нужно В-4; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);
    CHECK(t_err("нужно А-1; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);     /* А declares none */
    CHECK(t_err("нужно А; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно Б, В-4; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && t_loc().col == 10);
}
TEST(failures) {
    CHECK(t_err("нужно Нет; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "tests/lib/c"));
    CHECK(t_err("нужно а; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "did you mean 'А'"));
    CHECK(t_err("нужно Цикл1; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_DEPENDENCY);
    CHECK(t_err("нужно Сирота; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_DEPENDENCY && t_loc().file != 0);
    CHECK(t_err("нужно ДляМ220; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_CONFLICT && t_loc().file == 0);
    CHECK(t_err("нужно ДляМ220; начало стоп конец*", "М220", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно Чужое; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_LIBRARY && t_loc().file != 0);
    CHECK(t_err("нужно Плохая; начало стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && t_loc().file != 0 && t_loc().line == 1);
}
TEST(stop_in_a_needed_file) {
    CHECK(t_run("нужно Стоп; начало после:=1; стоп конец*", "было,после", v) == E_OK);
    CHECK(v[0] == 1 && v[1] == UINT64_MAX);
}
TEST(error_in_program_keeps_its_line) {
    CHECK(t_err("нужно А;\nначало\n x:= ; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_loc().file == 0 && t_loc().line == 3);
}

int main(void) {
    const char *dirs[] = { "tests/lib/c" };
    t_libs(dirs, 1);
    RUN(procedures_and_order);
    RUN(versions);
    RUN(failures);
    RUN(stop_in_a_needed_file);
    RUN(error_in_program_keeps_its_line);
    return t_summary();
}
