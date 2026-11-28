/* fork and waitpid are POSIX, which reserves this name for the application to define, before any header. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "test.h"
#include "helpers.h"
#include "translate.h"

#define P(body) "начало " body " конец*"
#define PS(body) "нужно строки; начало " body " конец*"

TEST(example_7_12) {
    Program *p = t_parse("начало i:=0; s:=0; М1: i:=i+1; s:=s+i; i<10? да М1; стоп конец*");
    CHECK(p->stmts.len == 6);
    Stmt *s = &p->stmts.data[2];
    CHECK_STR(s->label, "М1"); CHECK(s->kind == ST_ASSIGN && as_assign(s)->expr.kind == EX_BIN && as_assign(s)->expr.op == T_PLUS);
    CHECK(p->stmts.data[4].kind == ST_COND && as_cond(&p->stmts.data[4])->relop == T_LT && as_cond(&p->stmts.data[4])->rhs.num == 10);
}
TEST(constants) {
    CHECK(as_const(&t_parse(P("константа a=10 011"))->stmts.data[0])->value == 19);
    CHECK(as_const(&t_parse(P("константа c='23'"))->stmts.data[0])->value == 19);
    CHECK(as_assign(&t_parse(P("x:=012"))->stmts.data[0])->expr.a.num == 12);
    CHECK(t_err(P("константа N=128"), "ФЭСМ", STAGE_PARSE) == E_BAD_BITS);
    CHECK(strstr(t_msg(), "binary") != NULL);
    CHECK(t_err(P("константа c='89'"), "ФЭСМ", STAGE_PARSE) == E_BAD_BITS);
    CHECK(t_err(P("x:=35184372088832"), "ФЭСМ", STAGE_PARSE) == E_NUM_RANGE);   /* 2^45 */
}
TEST(codes) {
    CodeSet r = as_code(&t_parse(P("код 'ц'=0100:1101"))->stmts.data[0])->set;
    CHECK(r.nbits == 4 && r.mask == 15 && r.lo == 4 && r.hi == 13 && !r.simple);
    CodeSet w = as_code(&t_parse(P("код 'пм'=10**"))->stmts.data[0])->set;
    CHECK(w.mask == 12 && w.lo == 8 && w.hi == 8 && !w.simple);
    CHECK(as_code(&t_parse(P("код '+'=1010"))->stmts.data[0])->set.simple);
    CHECK(t_err(P("код 'a'=01:011"), "ФЭСМ", STAGE_PARSE) == E_CODE_RANGE);
    CHECK(t_err(P("код 'a'=1*:11"), "ФЭСМ", STAGE_PARSE) == E_CODE_RANGE);
    CHECK(t_err(P("код 'a'=1101:0100"), "ФЭСМ", STAGE_PARSE) == E_CODE_RANGE);
}
TEST(declarations) {
    Program *p = t_parse(P("Л: списки A[100×45], Б[N×9]; слово W[3:6:13:20]; список слов L[10×3:6:12:12]"));
    CHECK(p->stmts.len == 4 && p->stmts.data[1].kind == ST_VECTOR && p->stmts.data[1].label == NULL);
    CHECK(!as_decl(&p->stmts.data[1])->length.is_num && as_decl(&p->stmts.data[1])->widths[0] == 9);
    CHECK(as_decl(&p->stmts.data[2])->nwidths == 4 && p->stmts.data[3].kind == ST_WORDVECTOR && as_decl(&p->stmts.data[3])->nwidths == 4);
}
TEST(statements) {
    Program *p = t_parse(P("замкнутая процедура НОД(a,b); пояснение начало Выход: конец;"
                           " НОД(x,y); Мa:(50,2500,0,0); A[i]∈'буква'? да L; x:=L[i,j-1]; y:=↑A[2]; z:=z←2; Q"));
    Stmt *s = p->stmts.data;
    CHECK(s[0].kind == ST_PROC && as_proc(&s[0])->nformals == 2 && as_proc(&s[0])->body.len == 1 && as_proc(&s[0])->body.data[0].kind == ST_EMPTY);
    CHECK(s[1].kind == ST_CALL && as_call(&s[1])->nargs == 2);
    CHECK(s[2].kind == ST_MACHINE && as_call(&s[2])->value == 40 && as_call(&s[2])->nargs == 3);
    CHECK(s[3].kind == ST_COND && as_cond(&s[3])->relop == T_IN && as_cond(&s[3])->rhs.kind == PR_CODE);
    CHECK(as_assign(&s[4])->expr.a.nidx == 2 && as_assign(&s[4])->expr.a.idx[1].op == T_MINUS);
    CHECK(as_assign(&s[5])->expr.kind == EX_ADDR && as_assign(&s[6])->expr.kind == EX_SHIFT && as_assign(&s[6])->expr.b.kind == PR_NUM && as_assign(&s[6])->expr.b.num == 2);
    CHECK(s[7].kind == ST_CALL && as_call(&s[7])->nargs == 0);
}
TEST(machine_command_fields) {
    Program *p = t_parse(P("(1, x, 0, r); (12, A[i+1], 7, W[2,1])"));
    Stmt *s = p->stmts.data;
    CHECK(s[0].kind == ST_MACHINE && as_call(&s[0])->value == 1 && as_call(&s[0])->nargs == 3 && as_call(&s[0])->raw.len == 7);
    CHECK(as_call(&s[0])->args[0].kind == PR_REF && as_call(&s[0])->args[1].kind == PR_NUM && as_call(&s[0])->args[1].num == 0);
    CHECK(as_call(&s[1])->value == 10 && as_call(&s[1])->args[0].nidx == 1 && as_call(&s[1])->args[2].nidx == 2);          /* 12 octal */
    CHECK(t_err(P("(8, x, 0, r)"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(x, x, 0, r)"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(1, x, 0)"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(1, x, 0, r, 0)"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(1, x, 0, r"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(P("(1000000000000000, x, 0, r)"), "ФЭСМ", STAGE_PARSE) == E_NUM_RANGE);   /* 8^15 = 2^45 */
}
TEST(opaque_command) {
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    const char *src = P("(50,2500,0,0)");
    CHECK(translate(a, &d, t_sel("М220"), src, strlen(src), false, STAGE_PARSE, &t));
    const Stmt *s = t.ast ? t.ast->stmts.data : NULL;
    CHECK(s && s[0].kind == ST_MACHINE && as_call(&s[0])->nargs == 0 && as_call(&s[0])->raw.len == 7);
    arena_free(a);
}
TEST(rejected_syntax) {
    static const char *bad[] = { "A:=B+C×D", "A:=A←", "A:=(B)", "x:=A[K+1+2]", "L: M: x:=1", "P(a+b)",
                                 "x:=-1", "x+1", "12: стоп", "x:=1 y:=2" };
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        char src[128]; snprintf(src, sizeof src, "начало %s конец*", bad[i]);
        CHECK(t_err(src, "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    }
    CHECK(t_err("", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err("начало стоп конец", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err("начало стоп конец* стоп", "ФЭСМ", STAGE_PARSE) == E_TRAILING);
}
TEST(closed_formals_are_value_names) {
    CHECK(t_err(P("замкнутая процедура P(2x); начало конец; стоп"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
}
TEST(star_alias) {
    CHECK(t_parse(P("x:=y*2; список A[4*9]")) != NULL);
    Arena *a = arena_new(); Diag d = {0}; Translation t; const char *src = P("x:=y*2");
    CHECK(!translate(a, &d, t_sel("ФЭСМ"), src, strlen(src), true, STAGE_PARSE, &t) && d.code == E_SYNTAX);
    arena_free(a);
}
/* n nested closed-procedure declarations; the caller frees the result. */
static char *nested_closed(int n) {
    char *src = malloc((size_t)n * 80 + 64), *w = src;
    w += sprintf(w, "начало ");
    for (int i = 1; i <= n; i++) w += sprintf(w, "замкнутая процедура P%d; начало ", i);
    for (int i = 1; i <= n; i++) w += sprintf(w, "конец ");
    sprintf(w, "; стоп конец*");
    return src;
}
TEST(strings) {
    Program *p = t_parse(PS("x:=\"да\"; П(\"\", 5, \"да\"); (1, \"а\", 0, r); \"а\"=x? да М; М: стоп"));
    CHECK(p->strings.len == 5);
    CHECK_STR(p->strings.data[0], "да"); CHECK_STR(p->strings.data[1], ""); CHECK_STR(p->strings.data[4], "а");
    CHECK(as_assign(&p->stmts.data[0])->expr.a.kind == PR_STRING && as_assign(&p->stmts.data[0])->expr.a.num == 0);
    CHECK(as_call(&p->stmts.data[1])->args[2].kind == PR_STRING && as_call(&p->stmts.data[1])->args[2].num == 2);
    CHECK(t_err(PS("\"а\":=1"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(PS("список A[4×9]; x:=A[\"а\"]"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(PS("список A[\"а\"×9]"), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err(PS("x:=y←\"а\""), "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
}
TEST(string_quoted_in_message) {
    CHECK(t_err(PS("x:=1 \"а\""), "ФЭСМ", STAGE_PARSE) == E_SYNTAX && strstr(t_msg(), "found \"а\"") != NULL);
}
TEST(closed_nesting_limit) {
    char *ok = nested_closed(256), *deep = nested_closed(300);
    CHECK(t_err(ok, "ФЭСМ", STAGE_SEMA) == E_OK);
    CHECK(t_err(deep, "ФЭСМ", STAGE_PARSE) == E_NESTING);
    uint32_t col = 1;                                          /* code points before the 257th 'замкнутая' */
    for (const char *c = deep; c < strstr(deep, "замкнутая процедура P257;"); c++) col += ((unsigned char)*c & 0xC0) != 0x80;
    CHECK(t_loc().line == 1 && t_loc().col == col);
    free(ok); free(deep);
}

TEST(keyword_inside_a_name) {
    CHECK(t_err("начало длина слова := 5; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && strstr(t_msg(), "a name cannot contain the keyword 'слова'"));
    CHECK(t_err("начало x := ; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && !strstr(t_msg(), "a name cannot contain"));
    CHECK(t_err("начало x := 1 стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && !strstr(t_msg(), "a name cannot contain"));
}
TEST(one_field_statement) {
    CHECK(t_parse("начало (7); стоп конец*") != NULL);
    CHECK(t_err("начало (1,2); стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_err("начало (1,2,3,4,5); стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
}
/* A union does not know which member it holds; the as_… macros of ast.h do, and stop the translator. */
TEST(wrong_kind_aborts) {
    Stmt s = { .kind = ST_GOTO };
    fflush(NULL);
    pid_t child = fork();
    CHECK(child >= 0);
    if (child == 0) {
        fclose(stderr);
        PrimKind k = as_assign(&s)->dst.kind;
        _exit(k == PR_NUM ? 0 : 1);
    }
    int status = 0;
    CHECK(waitpid(child, &status, 0) == child && WIFSIGNALED(status));
}

int main(void) {
    static const char *bare[] = { "tests/lib/f" };                /* a строки file with no procedures: these tests index statements */
    t_libs(bare, 1);
    RUN(example_7_12);
    RUN(constants);
    RUN(codes);
    RUN(declarations);
    RUN(statements);
    RUN(machine_command_fields);
    RUN(opaque_command);
    RUN(rejected_syntax);
    RUN(closed_formals_are_value_names);
    RUN(keyword_inside_a_name);
    RUN(one_field_statement);
    RUN(star_alias);
    RUN(closed_nesting_limit);
    RUN(strings);
    RUN(string_quoted_in_message);
    RUN(wrong_kind_aborts);
    return t_summary();
}
