#include "test.h"
#include "helpers.h"
#include "translate.h"

#define P(body) "начало " body " конец*"

#define SEL "открытая процедура выборка(P,Q); начало i:=P; Q; S:=A[i] конец; "
TEST(book_example) {                                   /* KR72 p. 34 */
    CHECK_STR(t_expanded(P(SEL "выборка(i−1, i<1? да Г); стоп")),
              "начало ; i := i − 1 ; i < 1 ? да Г ; S := A [ i ] ; стоп конец *");
}
TEST(actual_splitting) {
    CHECK_STR(t_expanded(P("открытая процедура m(X,Y); начало X; Y конец; m(B[i,j]:=1, (50,2500,0,0); x:=1)")),
              "начало ; B [ i , j ] := 1 ; ( 50 , 2500 , 0 , 0 ) ; x := 1 конец *");
}
TEST(no_params_and_position) {
    CHECK_STR(t_expanded(P("открытая процедура m; начало x:=1 конец; L: m; y:=m")),
              "начало ; L : x := 1 ; y := m конец *");
}
TEST(nested_call_in_actual) {
    CHECK_STR(t_expanded(P("открытая процедура a(X); начало X конец; открытая процедура b; начало z:=2 конец; a(b)")),
              "начало ; ; z := 2 конец *");
}
TEST(inner_description_defined_on_expansion) {
    CHECK_STR(t_expanded(P("открытая процедура o; начало открытая процедура n; начало q:=1 конец конец; o; n")),
              "начало ; ; q := 1 конец *");
    CHECK_STR(t_expanded(P("открытая процедура o; начало открытая процедура n; начало q:=1 конец конец; o; o")), "E_DUP_NAME");
}
TEST(errors) {
    CHECK_STR(t_expanded(P("открытая процедура r; начало r конец; r")), "E_OPEN_DEPTH");
    CHECK_STR(t_expanded(P(SEL "выборка(1)")), "E_OPEN_ARITY");
    CHECK_STR(t_expanded(P(SEL "выборка(1, x:=2")), "E_OPEN_SYNTAX");
    CHECK_STR(t_expanded(P("открытая процедура o(X); начало открытая процедура n; начало X конец конец")), "E_OPEN_FORMAL_IN_INNER");
    CHECK_STR(t_expanded(P("открытая процедура m; начало конец; открытая процедура m; начало конец")), "E_DUP_NAME");
}
TEST(expansion_locations) {
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    const char *src = "начало открытая процедура m; начало x:=1 конец;\nm конец*";
    CHECK(translate(a, &d, profile_find("portable-45"), src, strlen(src), false, STAGE_EXPAND, &t));
    Token x = t.expanded.tokens.data[2];                       /* начало ; x … */
    CHECK(x.loc.line == 1 && x.loc.exp != 0 && d.exps.data[x.loc.exp].call.line == 2);
    arena_free(a);
}

int main(void) {
    RUN(book_example);
    RUN(actual_splitting);
    RUN(no_params_and_position);
    RUN(nested_call_in_actual);
    RUN(inner_description_defined_on_expansion);
    RUN(errors);
    RUN(expansion_locations);
    return t_summary();
}
