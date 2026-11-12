#include <stdio.h>
#include <stdlib.h>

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
TEST(description_needs_separators) {
    CHECK_STR(t_expanded(P("y:=2 открытая процедура m; начало x:=1 конец; стоп")), "E_OPEN_SYNTAX");
    CHECK_STR(t_expanded(P("открытая процедура m; начало x:=1 конец m; стоп")), "E_OPEN_SYNTAX");
    CHECK_STR(t_expanded(P("L: открытая процедура m; начало x:=1 конец; m")), "начало L : ; x := 1 конец *");
}
TEST(duplicate_formal) {
    CHECK_STR(t_expanded(P("открытая процедура m(X,X); начало X конец; m(x:=1,y:=2)")), "E_DUP_NAME");
    CHECK(t_loc().col == 31);
}
TEST(macro_name_as_label) {
    CHECK_STR(t_expanded(P("открытая процедура m; начало конец; m: стоп")), "начало ; m : стоп конец *");
    CHECK(t_err(P("открытая процедура m; начало конец; m: стоп"), "portable-45", STAGE_SEMA) == E_DUP_NAME);
}

/* Appends printf output to a malloc'd buffer that grows as needed. */
typedef struct { char *s; size_t len, cap; } Buf;
static void put(Buf *b, const char *fmt, int n) {
    /* cppcheck-suppress wrongPrintfScanfArgNum -- n is passed even when fmt has no conversion */
    size_t need = (size_t)snprintf(NULL, 0, fmt, n);
    if (b->len + need + 1 > b->cap) { b->cap = 2 * (b->len + need + 1); b->s = realloc(b->s, b->cap); }
    /* cppcheck-suppress wrongPrintfScanfArgNum */
    b->len += (size_t)snprintf(b->s + b->len, b->cap - b->len, fmt, n);
}
static ErrCode expand_src(const Buf *b, Translation *t, Arena *a) {
    Diag d = {0};
    translate(a, &d, profile_find("portable-45"), b->s, b->len, false, STAGE_EXPAND, t);
    return d.code;
}
TEST(many_formals_expand_linearly) {        /* 2000 formals, body uses them in reverse, 300 calls */
    enum { NF = 2000, NC = 300 };
    Buf b = {0};
    put(&b, "начало открытая процедура m(F0", 0);
    for (int i = 1; i < NF; i++) put(&b, ",F%d", i);
    put(&b, "); начало F%d", NF - 1);
    for (int i = NF - 2; i >= 0; i--) put(&b, "; F%d", i);
    put(&b, " конец", 0);
    for (int c = 0; c < NC; c++) {
        put(&b, "; m(x:=1", 0);
        for (int i = 1; i < NF - 1; i++) put(&b, ",", 0);
        put(&b, ",y:=2)", 0);
    }
    put(&b, "; стоп конец*", 0);
    Arena *a = arena_new(); Translation t;
    CHECK(expand_src(&b, &t, a) == E_OK);
    const TokenVec *v = &t.expanded.tokens;                     /* начало, per call: ; y:=2 ;×1999 x:=1, then ; стоп конец * EOF */
    CHECK_U64(v->len, 1 + NC * (1 + 3 + (NF - 1) + 3) + 5);
    CHECK_STR(v->data[2].text, "y"); CHECK_STR(v->data[2 + 3 + NF - 1].text, "x");
    arena_free(a); free(b.s);
}
TEST(nested_descriptions_checked_linearly) {
    enum { N = 20000 };
    Buf b = {0};
    put(&b, "начало открытая процедура o(Z); начало ", 0);
    for (int i = 0; i < N; i++) put(&b, "открытая процедура n%d; начало ", i);
    for (int i = 0; i <= N; i++) put(&b, "конец ", 0);
    put(&b, "; стоп конец*", 0);
    Arena *a = arena_new(); Translation t;
    CHECK(expand_src(&b, &t, a) == E_OK);
    arena_free(a); free(b.s);
}
TEST(doubling_chain_hits_size_limit) {
    enum { LEVELS = 25 };
    Buf b = {0};
    put(&b, "начало открытая процедура a0; начало конец", 0);
    for (int k = 1; k <= LEVELS; k++) put(&b, "; открытая процедура a%d; начало ", k), put(&b, "a%d; ", k - 1), put(&b, "a%d конец", k - 1);
    put(&b, "; a%d; стоп конец*", LEVELS);
    Arena *a = arena_new(); Translation t;
    CHECK(expand_src(&b, &t, a) == E_OPEN_SIZE);
    arena_free(a); free(b.s);
}

int main(void) {
    RUN(book_example);
    RUN(actual_splitting);
    RUN(no_params_and_position);
    RUN(nested_call_in_actual);
    RUN(inner_description_defined_on_expansion);
    RUN(errors);
    RUN(expansion_locations);
    RUN(description_needs_separators);
    RUN(duplicate_formal);
    RUN(macro_name_as_label);
    RUN(many_formals_expand_linearly);
    RUN(nested_descriptions_checked_linearly);
    RUN(doubling_chain_hits_size_limit);
    return t_summary();
}
