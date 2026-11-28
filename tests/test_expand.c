#include <stdio.h>
#include <stdlib.h>

#include "test.h"
#include "helpers.h"
#include "translate.h"

#define P(body) "начало " body " конец*"

#define SEL "открытая процедура выборка(P,Q); начало i:=P; Q; S:=A[i] конец; "
TEST(joining) {                                        /* docs/source-text.md; ALGOL 60 §2.3 */
    uint64_t v[1];
    CHECK_STR(t_expanded("начало id list := 50 000; стоп конец*"), "начало idlist := 50000 ; стоп конец *");
    CHECK_STR(t_expanded("начало q 9 a := 001 010; стоп конец*"), "начало q9a := 001010 ; стоп конец *");
    CHECK_STR(t_expanded("начало S\nлев := 1; стоп конец*"), "начало Sлев := 1 ; стоп конец *");
    CHECK_STR(t_expanded("начало открытая процедура new temp(a b); начало a b := 1 конец; new temp(x y); стоп конец*"),
              "начало ; xy := 1 ; стоп конец *");
    CHECK(t_err("начало x := 2 y; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_SYNTAX);          /* a number does not absorb a name */
    CHECK(t_err("начало x := '1' '1'; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_SYNTAX);      /* quoted constants do not join */
    CHECK(t_err("начало id list := 1; x := id lisp; стоп конец*", "М220", STAGE_SEMA) == E_OK && t_warn() == E_OK);   /* idlis */
    CHECK(t_err_strict("начало S лев := 50 000; стоп конец*", STAGE_SEMA) == E_OK);
    CHECK(t_run("начало S лев := 50 000; x := Sлев; стоп конец*", "x", v) == E_OK && v[0] == 50000);
}
TEST(joined_number_warning) {
    CHECK(t_err("начало x := 50 000; y := 10 001 000; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == E_OK);
    CHECK(t_err("начало x := 210 026 222; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == E_OK);
    CHECK(t_err("начало константа k = 1010 1100; код 'a' = 0001 0010, 'b' = 01 10; x := k; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == E_OK);   /* LS §3.4: bit groups */
    CHECK(t_err("начало константа k = 1010 1100; x := 1 2; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == W_JOINED_NUMBER && t_warn_loc().col == 38);
    CHECK(t_err("начало x := 1 2; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == W_JOINED_NUMBER && t_warn_loc().col == 13);
    CHECK(t_err("начало x := 12 34; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == W_JOINED_NUMBER);
    CHECK(t_err("начало x := 1234 567; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == W_JOINED_NUMBER);
}
TEST(radix_numbers) {                                  /* docs/source-text.md, "Numbers in another radix" */
    CHECK_STR(t_expanded("начало x := 0x FF FF + 0b101; стоп конец*"), "начало x := 0xFFFF + 0b101 ; стоп конец *");
    CHECK(t_err("начало x := 0b 1010 1100; y := 0xFF FF; z := 0x F FF; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == E_OK);
    CHECK(t_err("начало a := 1; x := 0xFF a; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == W_JOINED_NUMBER && t_warn_loc().col == 21);
    CHECK(t_err("начало x := 0o18; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_DIGIT && t_loc().col == 13);
    CHECK(t_err("начало на 0b; 0b: стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_DIGIT);                /* no longer a program name */
    CHECK(t_err("начало константа к = 0xFF; код 'м' = 0b**01, 'н' = 0d48:0d57; x := 0d 50 000; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK && t_warn() == E_OK);
    CHECK(t_err("начало код 'м' = 0x1*; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_BITS);          /* `*` is for binary patterns */
    CHECK(t_err_strict("начало константа к = 0xFF; стоп конец*", STAGE_SEMA) == E_SYNTAX);
    CHECK(t_err_strict("начало на 0b; 0b: стоп конец*", STAGE_SEMA) == E_OK);                        /* LS §3.5: it is one in 1972 */
}
TEST(book_example) {                                   /* KR72 p. 34 */
    CHECK_STR(t_expanded(P(SEL "выборка(i-1, i<1? да Г); стоп")),
              "начало ; i := i - 1 ; i < 1 ? да Г ; S := A [ i ] ; стоп конец *");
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
TEST(inner_declaration_is_an_ordinary_one) {            /* [SYS72] §1.7.3.1 а): declarations are left out of an inserted body */
    #define ON "открытая процедура o; начало открытая процедура n; начало q:=1 конец; r:=2 конец; "
    CHECK_STR(t_expanded(P(ON "n")), "начало ; q := 1 конец *");                 /* callable though o is never used */
    CHECK_STR(t_expanded(P(ON "o; o; n")), "начало ; ; r := 2 ; ; r := 2 ; q := 1 конец *");
    CHECK_STR(t_expanded(P("открытая процедура o; начало r:=2; открытая процедура n; начало открытая процедура k; начало s:=3 конец конец конец; k; o")),
              "начало ; s := 3 ; r := 2 ; конец *");
    CHECK_STR(t_expanded(P(ON "открытая процедура n; начало конец")), "E_DUP_NAME");
    CHECK_STR(t_expanded(P("открытая процедура o; начало x:=1 открытая процедура n; начало конец конец")), "E_OPEN_SYNTAX");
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
    CHECK(translate(a, &d, t_sel("ФЭСМ"), src, strlen(src), false, STAGE_EXPAND, &t));
    Token x = t.expanded.tokens.data[2];                       /* начало ; x … */
    CHECK(x.loc.line == 1 && x.loc.exp != 0 && d.exps.data[x.loc.exp].call.line == 2);
    arena_free(a);
}
TEST(declaration_needs_separators) {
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
    CHECK(t_err(P("открытая процедура m; начало конец; m: стоп"), "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);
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
    translate(a, &d, t_sel("ФЭСМ"), b->s, b->len, false, STAGE_EXPAND, t);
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
static ErrCode nested_declarations(int n) {
    Buf b = {0};
    put(&b, "начало открытая процедура o(Z); начало ", 0);
    for (int i = 0; i < n; i++) put(&b, "открытая процедура n%d; начало ", i);
    for (int i = 0; i <= n; i++) put(&b, "конец ", 0);
    put(&b, "; стоп конец*", 0);
    Arena *a = arena_new(); Translation t;
    ErrCode e = expand_src(&b, &t, a);
    arena_free(a); free(b.s);
    return e;
}
TEST(nested_declarations_limit) {
    CHECK(nested_declarations(255) == E_OK);                /* 256 declarations deep, o included */
    CHECK(nested_declarations(256) == E_NESTING);
    CHECK(nested_declarations(20000) == E_NESTING);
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
    RUN(radix_numbers);
    RUN(book_example);
    RUN(actual_splitting);
    RUN(no_params_and_position);
    RUN(nested_call_in_actual);
    RUN(inner_declaration_is_an_ordinary_one);
    RUN(joining);
    RUN(joined_number_warning);
    RUN(errors);
    RUN(expansion_locations);
    RUN(declaration_needs_separators);
    RUN(duplicate_formal);
    RUN(macro_name_as_label);
    RUN(many_formals_expand_linearly);
    RUN(nested_declarations_limit);
    RUN(doubling_chain_hits_size_limit);
    return t_summary();
}
