#include "test.h"
#include "helpers.h"
#include "translate.h"

#define P(body) "начало " body " конец*"

TEST(basic)    { CHECK_STR(t_kinds(P("A:=1; стоп"), false), "BEGIN NAME ASSIGN NUMBER SEMI STOP END STAR"); }
TEST(names)    { CHECK_STR(t_kinds("2М Σ1 012 'плюсы и минусы' списки слов", false), "PNAME NAME NUMBER QUOTED VECTOR WORDS_OF"); }
TEST(unicode_ops) {
    CHECK_STR(t_kinds("+ - × / & ∨ ⊕ ← → ↑ < ≤ > ≥ = ≠ ∈ ∉ ? :", true),
              "PLUS MINUS TIMES SLASH AND OR XOR SHL SHR UP LT LE GT GE EQ NE IN NOTIN QUESTION COLON");
}
TEST(aliases) {
    CHECK_STR(t_kinds("| ^ << >> @ <= >= != ~ !~ *", false), "OR XOR SHL SHR UP LE GE NE IN NOTIN STAR");
    CHECK_STR(t_kinds("x:=a \xE2\x88\x92 b", false), "E_BAD_CHAR");                 /* U+2212 is not the minus; '-' is */
    CHECK(strstr(t_msg(), "written '-'") != NULL);
    CHECK_STR(t_kinds("начало x:=a-b", true), "BEGIN NAME ASSIGN NAME MINUS NAME");
}
TEST(annotation) {
    CHECK_STR(t_kinds("замкнутая процедура НОД(a,b); делитель: 100% #! 'x; начало конец", false),
              "CLOSED PROC NAME LPAREN NAME COMMA NAME RPAREN SEMI BEGIN END");
    CHECK_STR(t_kinds("замкнутая процедура Р; текст без конца", false), "E_SYNTAX");
    CHECK_STR(t_kinds("открытая процедура p(a); общая часть; двух 'процедур начало конец", false),   /* PR74 p. 427 */
              "OPEN PROC NAME LPAREN NAME RPAREN SEMI BEGIN END");
}
TEST(comments) {                                        /* docs/source-text.md, "Comments" */
    CHECK_STR(t_kinds("x:=1; {пояснение; с 'кавычкой и начало} y:=2", false), "NAME ASSIGN NUMBER SEMI NAME ASSIGN NUMBER");
    CHECK_STR(t_kinds("x:={первая\nвторая строка}1", false), "NAME ASSIGN NUMBER");
    CHECK_STR(t_kinds("{}{}x", false), "NAME");
    CHECK_STR(t_kinds("код '{'=1", false), "CODE QUOTED EQ NUMBER");                 /* inside quotes a brace is a character */
    CHECK_STR(t_kinds("x {не закрыто", false), "E_UNTERMINATED_COMMENT");
    CHECK_STR(t_kinds("x } y", false), "E_BAD_CHAR");
    CHECK_STR(t_kinds("x {a} y", true), "E_COMMENT_IN_STRICT");
    CHECK(t_err("x:=1;\n  {не закрыто", "ФЭСМ", STAGE_LEX) == E_UNTERMINATED_COMMENT && t_loc().line == 2 && t_loc().col == 3);
}
TEST(no_comments) { CHECK_STR(t_kinds("// x", false), "SLASH SLASH NAME"); CHECK_STR(t_kinds("# x", false), "E_BAD_CHAR"); }
TEST(damaged_input) {
    CHECK_STR(t_kinds("\xEF\xBB\xBF" "стоп\r\n", false), "STOP");
    CHECK_STR(t_kinds("x:=\xff", false), "E_BAD_UTF8");
    CHECK_STR(t_kinds("'abc", false), "E_UNTERMINATED_QUOTE");
    CHECK(t_err("стоп\n  $", "ФЭСМ", STAGE_LEX) == E_BAD_CHAR);
    CHECK(t_loc().line == 2 && t_loc().col == 3);
}
TEST(strings) {
    CHECK_STR(t_kinds("описание \"а б\"; начало", false), "NAME STRING SEMI BEGIN");
    CHECK(t_err("начало x:=\"а\nб\"", "ФЭСМ", STAGE_LEX) == E_UNTERMINATED_QUOTE);
    CHECK(t_err("начало x:=\"а", "ФЭСМ", STAGE_LEX) == E_UNTERMINATED_QUOTE);
    CHECK(t_err("начало x:=\"а\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_CHAR);
    CHECK(t_loc().line == 1 && t_loc().col == 11);
}
TEST(strict_alias_only_after_begin) {
    CHECK_STR(t_kinds("ФЭСМ-1 начало", true), "NAME MINUS NUMBER BEGIN");
    CHECK_STR(t_kinds("ФЭСМ<=1 начало", true), "NAME LE NUMBER BEGIN");
    CHECK_STR(t_kinds("начало x:=y|1", true), "E_ALIAS_IN_STRICT");
}
TEST(nul_byte) {    /* cannot go through the C-string helpers */
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    CHECK(!translate(a, &d, t_sel("ФЭСМ"), "x\0y", 3, false, STAGE_LEX, &t) && d.code == E_BAD_CHAR);
    d = (Diag){0};
    CHECK(!translate(a, &d, t_sel("ФЭСМ"), "x:=\"a\0b\"", 8, false, STAGE_LEX, &t) && d.code == E_BAD_CHAR);
    CHECK(d.loc.line == 1 && d.loc.col == 6);
    d = (Diag){0};
    CHECK(!translate(a, &d, t_sel("ФЭСМ"), "'a\0b'", 5, false, STAGE_LEX, &t) && d.code == E_BAD_CHAR);
    CHECK(d.loc.line == 1 && d.loc.col == 3);
    arena_free(a);
}

TEST(english_keywords) {                       /* LS Appendix E; PR74 pp. 426–434 */
    CHECK_STR(t_kinds("begin x := 1; stop end*", false), "BEGIN NAME ASSIGN NUMBER SEMI STOP END STAR");
    CHECK_STR(t_kinds("goto yes word vector const code procedure closed open", false),
              "GOTO YES WORD VECTOR CONST CODE PROC CLOSED OPEN");
    CHECK_STR(t_kinds("proc of words vectors", false), "NAME NAME NAME NAME");
    CHECK(t_err_strict("begin x := 1; stop end*", STAGE_LEX) == E_ALIAS_IN_STRICT);
    CHECK(t_err_strict("начало x := 1; stop конец*", STAGE_LEX) == E_ALIAS_IN_STRICT && t_loc().col == 16);
    CHECK(t_err("начало end := 1; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);            /* reserved everywhere */
}
int main(void) {
    RUN(basic);
    RUN(names);
    RUN(unicode_ops);
    RUN(aliases);
    RUN(annotation);
    RUN(comments);
    RUN(no_comments);
    RUN(damaged_input);
    RUN(strings);
    RUN(strict_alias_only_after_begin);
    RUN(english_keywords);
    RUN(nul_byte);
    return t_summary();
}
