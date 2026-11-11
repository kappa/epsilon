#include "test.h"
#include "helpers.h"
#include "vm.h"

#define P(body) "начало " body " конец*"

static uint64_t v[8];
TEST(example_7_12) {
    CHECK(t_run("начало i:=0; s:=0; М1: i:=i+1; s:=s+i; i<10? да М1; стоп конец*", "s,i", v) == E_OK);
    CHECK_U64(v[0], 55); CHECK_U64(v[1], 10);
}
TEST(arithmetic) {
    CHECK(t_run(P("a:=7/2; b:=12&10; c:=12∨10; d:=12⊕10; e:=9−9; стоп"), "a,b,c,d,e", v) == E_OK);
    CHECK(v[0] == 3 && v[1] == 8 && v[2] == 14 && v[3] == 6 && v[4] == 0);
    CHECK(t_run(P("x:=68719476735; y:=x+1; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=68719476736; y:=x+0; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=262144; y:=x×x; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=3; y:=x−5; стоп"), "", v) == R_NEGATIVE);
    CHECK(t_run(P("z:=0; y:=5/z; стоп"), "", v) == R_DIV_ZERO);
}
TEST(shifts) {
    CHECK(t_run(P("x:=1; a:=x←44; b:=x←45; c:=a→44; d:=x→1; стоп"), "a,b,c,d", v) == E_OK);
    CHECK_U64(v[0], 17592186044416); CHECK(v[1] == 0 && v[2] == 1 && v[3] == 0);
}
TEST(comparisons) {
    CHECK(t_run(P("x:=5; r:=0; x≥5? да А; стоп; А: r:=1; x≠5? да Б; x≤4? да Б; x>5? да Б; x=5? да В; стоп;"
                  " Б: r:=9; стоп; В: r:=2; стоп"), "r", v) == E_OK);
    CHECK_U64(v[0], 2);
}
#define IN(code, val) "код 'к'=" code "; x:=" val "; r:=0; x∈'к'? да Д; стоп; Д: r:=1; стоп"
TEST(membership) {
    CHECK(t_run(P(IN("10**", "9")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("10**", "12")), "r", v) == E_OK && v[0] == 0);
    CHECK(t_run(P(IN("10**", "25")), "r", v) == E_OK && v[0] == 0);       /* bits above the pattern must be zero */
    CHECK(t_run(P(IN("0100:1101", "4")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("0100:1101", "13")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("0100:1101", "14")), "r", v) == E_OK && v[0] == 0);
}
TEST(closed_calls) {
    CHECK(t_run(P("замкнутая процедура Σ(n); начало s:=0; Ц: s:=s+n; n:=n−1; n>0? да Ц конец; Σ(10); стоп"), "s,n", v) == E_OK);
    CHECK(v[0] == 55 && v[1] == 0);
    CHECK(t_run(P("замкнутая процедура П(a,b); начало конец; a:=1; b:=2; П(b,a); стоп"), "a,b", v) == E_OK);
    CHECK(v[0] == 2 && v[1] == 1);                                        /* actuals evaluated before any formal is assigned */
    CHECK(t_run(P("замкнутая процедура Р; начало Р конец; Р; стоп"), "", v) == R_CALL_DEPTH);
    CHECK(t_run(P("на В; замкнутая процедура Р; начало В: x:=1 конец; стоп"), "", v) == R_RETURN_WITHOUT_CALL);
}
TEST(jump_out_of_body_abandons_call) {                          /* LS §7.8 */
    CHECK(t_run(P("замкнутая процедура П; начало на Д конец; i:=0; Ц: П; Д: i:=i+1; i<2000? да Ц; стоп"), "i", v) == E_OK);
    CHECK_U64(v[0], 2000);
    CHECK(t_run(P("замкнутая процедура A; начало замкнутая процедура B; начало на M конец; B; r:=1; M: s:=1 конец; A; стоп"),
                "r,s", v) == E_OK);
    CHECK(v[0] == UINT64_MAX && v[1] == 1);                     /* B's frame is dropped; A returns to the top level */
}
TEST(termination) {
    CHECK(t_run(P("x:=1"), "x", v) == R_FELL_OFF_END);                    /* LS §7.7: no implicit stop */
    CHECK(t_run(P("x:=y+1; стоп"), "", v) == R_UNINIT);
    CHECK(t_run_with(P("М: на М"), (VmOpts){ 1u << 20, 1000, 1024 }, "", v) == R_STEP_LIMIT);
}

int main(void) {
    RUN(example_7_12);
    RUN(arithmetic);
    RUN(shifts);
    RUN(comparisons);
    RUN(membership);
    RUN(closed_calls);
    RUN(jump_out_of_body_abandons_call);
    RUN(termination);
    return t_summary();
}
