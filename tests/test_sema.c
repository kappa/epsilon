#include <stdio.h>
#include <string.h>

#include "test.h"
#include "helpers.h"
#include "translate.h"

static ErrCode S(const char *body, const char *machine) {
    char src[512]; snprintf(src, sizeof src, "начало %s конец*", body);
    return t_err(src, machine, STAGE_SEMA);
}
#define PO "ФЭСМ"
TEST(names) {
    CHECK(S("слово A[3]; слово A[4]", PO) == E_DUP_NAME);
    CHECK(S("L: x:=1; L: стоп", PO) == E_DUP_NAME);
    CHECK(S("x:=1; слово x[3]", PO) == E_USE_BEFORE_DECL);
    CHECK(S("x:=1; x: стоп", PO) == M_LABEL_AS_DATA);
    CHECK(S("на Нет", PO) == E_UNDEF_LABEL);
    CHECK(t_err_strict("начало Ьx:=1 конец*", STAGE_SEMA) == E_RESERVED_NAME);
    CHECK(S("Ъx:=1", PO) == E_OK);
    CHECK(S("на 2М; 2М: стоп", PO) == E_OK);
}
TEST(declared_before_use) {
    CHECK(S("x∈'к'? да L; L: стоп", PO) == E_UNDECLARED);
    CHECK(S("ТЕКСТ(x)", PO) == E_UNDECLARED);
    CHECK(S("П; замкнутая процедура П; начало конец", PO) == E_UNDECLARED);
}
TEST(kinds) {
    CHECK(S("константа c=101; c:=1", PO) == E_KIND);
    CHECK(S("x:=1; y:=x[2]", PO) == E_KIND);
    CHECK(S("код '+'=1010; x:='+'", PO) == E_OK);
    CHECK(S("x:=↑\"а\"", PO) != E_OK);
    CHECK(S("константа c=1; замкнутая процедура П(c); начало конец", PO) == E_KIND);
}
TEST(layouts) {
    CHECK(S("слово A[3:6:13:20]", PO) == E_OK);
    CHECK(S("слово A[40:6]", PO) == E_WIDTH);
    CHECK(S("слово A[0:3]", PO) == E_WIDTH);
    CHECK(S("список A[5×46]", PO) == E_WIDTH);
    CHECK(S("слово A[3:6]; x:=A[3]", PO) == E_SYLLABLE_INDEX);
    CHECK(S("x:=x←46", PO) == E_SHIFT_COUNT);
}
TEST(procedures) {
    CHECK(S("замкнутая процедура П(a,b); начало конец; П(1)", PO) == E_ARITY);
    CHECK(S("замкнутая процедура П(a,a); начало конец", PO) == E_DUP_NAME);
    CHECK(S("список Ф[0×7]; замкнутая процедура П(Ф); начало конец", PO) == E_OK);
}
TEST(machine_m220) {
    CHECK(S("список A[4×9]; x:=A[K+1]", "М220") == E_OK);                                  /* PR74 */
    CHECK(S("список Ф[0×7]; замкнутая процедура П(Ф); начало конец", "М220") == E_OK);       /* KR72 p. 30 forbids it; [SYS72] p. 71 does it */
    CHECK(S("замкнутая процедура П(s); начало конец; замкнутая процедура Р(s); начало конец", "М220") == E_OK);
    CHECK(S("список слов L[4×3:6]", "М220") == E_OK);                                      /* PR74 */
    CHECK(S("список слов L[4×3:6]", "БЭСМ6") == E_OK);
    CHECK(S("список слов L[4×3:6]", "Минск22") == E_OK);
    CHECK(S("Выборка1:=1; слово Выборка2[3]", "М220") == E_USE_BEFORE_DECL);                 /* 5 significant chars */
    CHECK(S("Выборка1:=1; слово Выборка2[3]", PO) == E_OK);
    CHECK(S("12345А: стоп", "М220") == E_BAD_NAME);
}
TEST(machine_commands) {
    CHECK(S("Ма:(50,2500,0,0); Ма:=Ма+a", "М220") == E_OK);                                   /* KR72 p. 37 */
    CHECK(S("(50,2500,0,0)", PO) == M_COMMAND);
    CHECK(S("Ма:(50,2500,0,0)", PO) == E_OK);                                                 /* numbers under a label: a data word */
    CHECK(S("Ма:(50,2500,0,0); список A[4×9]; x:=A[Ма]", "М220") == E_OK);                   /* ТХ[R13], [SYS72] p. 70 */
    CHECK(S("Ма: x:=1; список A[4×9]; x:=A[Ма]", "М220") == M_LABEL_AS_DATA);
}
TEST(machine_command_checks) {
    CHECK(S("x:=65; (1, x, 0, r); y:=r", PO) == E_OK);
    CHECK(S("(1, 65, 0, r)", PO) == E_OK);
    CHECK(S("список A[4×9]; A[1]:=65; (1, A[1], 0, A[2])", PO) == E_OK);
    CHECK(S("(12, 65, 0, r)", PO) == M_COMMAND && t_loc().col == 9);
    CHECK(S("(50, 2500, 0, 0)", PO) == M_COMMAND);
    CHECK(S("(1, 65, 5, r)", PO) == E_OK && S("(1, 65, x, r)", PO) == E_OK);        /* the second field is the channel */
    CHECK(S("(2, 5, 0, r)", PO) == M_COMMAND);
    CHECK(S("(1, 65, 0, 0)", PO) == E_KIND);
    CHECK(S("константа N=101; (1, 65, 0, N)", PO) == E_KIND);
    CHECK(S("замкнутая процедура П; начало конец; (1, П, 0, r)", PO) == E_KIND);
    CHECK(S("М: (1, 65, 0, r); y:=М", PO) == E_SYNTAX);                        /* used as data, so a data word: no names in it */
    CHECK(S("М: (1, 65, 0, r); y:=М; на М", PO) == M_LABEL_AS_DATA);           /* a jump target stays a command */
    CHECK(S("М: (1, 65, 0, r); на М", PO) == E_OK);
}
TEST(opaque_commands_unchanged) {
    CHECK(S("Ма:(50,2500,0,0); Ма:=Ма+a", "М220") == E_OK);            /* KR72 p. 37 */
    CHECK(S("(anything at all (nested))", "М220") == E_OK);
}
TEST(expanded_duplicate_cites_call) {
    CHECK(t_err("начало открытая процедура ц; начало М: x:=1 конец;\nц;\nц; стоп конец*", PO, STAGE_SEMA) == E_DUP_NAME);
    CHECK(strstr(t_msg(), "by the expansion of 'ц' called at 2:1") != NULL);
}
TEST(joined_name_warning) {                    /* a name written with spaces that appears by being read */
    CHECK(S("x := t 4; стоп", PO) == E_OK && t_warn() == W_JOINED_NAME && t_warn_loc().col == 13);
    CHECK(S("a := 1; b := 2; x := a b; стоп", PO) == E_OK && t_warn() == W_JOINED_NAME);
    CHECK(S("список A[4×9]; A[i 1] := 5; стоп", PO) == E_OK && t_warn() == W_JOINED_NAME);    /* a subscript is read */
    CHECK(S("t 4 := 5; x := t 4; стоп", PO) == E_OK && t_warn() == E_OK);
    CHECK(S("S лев := 0; S лев := S лев + 1; стоп", PO) == E_OK && t_warn() == E_OK);
    CHECK(S("на con 1; con 1: стоп", PO) == E_OK && t_warn() == E_OK);
    CHECK(S("список id 1[4×9]; id 1[1] := 2; стоп", PO) == E_OK && t_warn() == E_OK);
    CHECK(S("замкнутая процедура П(a b); начало x := a b конец; П(1); стоп", PO) == E_OK && t_warn() == E_OK);
    CHECK(S("t4 := 1; x := t 4; стоп", PO) == E_OK && t_warn() == E_OK);
    CHECK(S("x := t4; стоп", PO) == E_OK && t_warn() == E_OK);                                  /* written without spaces */
}
TEST(confusable_warning) {
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    const char *src = "начало список А[4×9]; A:=1 конец*";      /* Cyrillic А, then Latin A */
    CHECK(translate(a, &d, t_sel(PO), src, strlen(src), false, STAGE_SEMA, &t) && d.warnings == 1);
    arena_free(a);
}

TEST(storage_order) {
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    const char *src = "начало список z[n×9]; z[i]:=a+b; замкнутая процедура П(f,g); начало h:=f конец; П(z,q) конец*";
    static const char *const names[] = { "z", "n", "i", "a", "b", "f", "g", "h", "q" };
    CHECK(translate(a, &d, t_sel(PO), src, strlen(src), false, STAGE_SEMA, &t));
    for (unsigned i = 0; t.sema && i < sizeof names / sizeof *names; i++)
        CHECK(sema_lookup(t.sema, names[i]) && sema_lookup(t.sema, names[i])->storage == i);
    arena_free(a);
}
TEST(strings) {
    #define SS(body) t_err("нужно строки; начало " body " конец*", "ФЭСМ", STAGE_SEMA)
    CHECK(SS("x:=\"да\"; y:=\"а\"+1; z:=\"а\"←3; стоп") == E_OK);
    CHECK(SS("замкнутая процедура П(а); начало конец; П(\"да\"); стоп") == E_OK);
    CHECK(SS("(1, \"а\", 0, r); стоп") == E_OK);
    CHECK(SS("x:=↑\"а\"; стоп") == E_KIND);
    CHECK(SS("(1, 65, 0, \"а\"); стоп") == E_KIND);
    CHECK(SS("(2, \"а\", 0, r); стоп") == M_COMMAND);
    CHECK(SS("код 'к'=101; x:='к'; стоп") == E_OK);                       /* single quotes unaffected */
    CHECK(t_err("начало x:=\"да\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_CHAR);
    CHECK(t_err("начало x:=\"да; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_UNTERMINATED_QUOTE);
    #undef SS
}
TEST(command_storage_order) {
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    const char *src = "начало (1, p, 0, q); стоп конец*";
    CHECK(translate(a, &d, t_sel(PO), src, strlen(src), false, STAGE_SEMA, &t));
    const Symbol *sp = t.sema ? sema_lookup(t.sema, "p") : NULL, *sq = t.sema ? sema_lookup(t.sema, "q") : NULL;
    CHECK(sp && sq && sp->storage == 0 && sq->storage == 1);
    arena_free(a);
}

TEST(data_words) {                             /* docs/fesm.md, "Data words"; KR72 pp. 56–61, PR74 p. 426 */
    CHECK(S("на M; T:(7); (10); M: x:=T", PO) == E_OK);
    CHECK(S("на M; T:(055,0450,4405,6057); M: x:=↑T", PO) == E_OK);
    CHECK(S("на M; T:(7); M: T:=5", PO) == E_OK);                              /* assigned */
    CHECK(S("на M; T:(210 026 222 141 120); M: x:=T", PO) == E_OK && t_warn() == E_OK);
    CHECK(S("на M; T:(7); U:(10); M: x:=U", PO) == E_OK);                      /* T begins the block though nothing reads it */
    CHECK(S("на M; T:(7); (10); M: стоп", PO) == E_OK);                        /* a table nobody reads */
    CHECK(S("на M; T:(1,65,0,0); M: стоп", PO) == E_OK);                       /* numbers only under a label: data */
    CHECK(S("на M; T:(1,65,0,8); M: стоп", PO) == E_SYNTAX);                   /* and so octal */
    CHECK(S("на T; T:(1,65,0,0)", PO) == E_KIND);                              /* a jump target is a command */
    CHECK(S("на M; T:(7); U:(10); M: x:=T; на U", PO) == M_LABEL_AS_DATA);     /* a jump into a block */
    CHECK(S("T: x:=1; y:=T", PO) == M_LABEL_AS_DATA);                          /* not a parenthesised word */
    CHECK(S("на M; T:(8); M: x:=T", PO) == E_SYNTAX);                          /* not octal */
    CHECK(S("на M; T:(1000000000000000); M: x:=T", PO) == E_NUM_RANGE);        /* 46 bits */
    CHECK(S("на M; T:(1000,0,0,0); M: x:=T", PO) == E_NUM_RANGE);              /* op over 9 bits */
    CHECK(S("на M; T:(1,10000,0,0); M: x:=T", PO) == E_NUM_RANGE);             /* a1 over 12 bits */
    CHECK(S("на M; T:(1,x,0,0); M: y:=T", PO) == E_SYNTAX);                    /* a name in a data word */
    CHECK(S("на M; T:(7); M: x:=T[1]", PO) == E_KIND);                         /* no subscript */
    CHECK(S("(7)", PO) == M_COMMAND);                                          /* one field, not data */
    CHECK(S("на M; T:(1,65,0,0); M: x:=T", PO) == E_OK);                       /* looks like the printer; is data */
    CHECK(S("на M; T:(7); M: x:=1; (1,T,0,r)", PO) == E_OK);                   /* read as a command's input */
    CHECK(S("на M; T:(7); (1,65,0,r); M: x:=T", PO) == E_SYNTAX);              /* a command directly after a block is in it */
    CHECK(S("на M; T:(7); M: список A[T×9]", PO) == E_OK);                     /* read as a vector length */
    CHECK(S("на M; T:(7); M: список A[4×9]; x:=A[T]", PO) == E_OK);            /* a data label as a subscript */
    CHECK(S("замкнутая процедура П; начало на M; T:(7); M: x:=T конец; П", PO) == E_OK);
    CHECK(S("Мa:(50,2500,0,0); Мa:=Мa+1", "М220") == E_OK);                    /* unchanged, KR72 p. 37 */
    CHECK(S("T: x:=1; y:=T", "М220") == M_LABEL_AS_DATA);                      /* unchanged */
    CHECK(S("R:=↑КТХ; стоп; КТХ: ", "М220") == E_OK);                          /* the address of any label, [SYS72] p. 63 */
    CHECK(S("T: x:=1; y:=↑T", "БЭСМ6") == E_OK);
    CHECK(S("T: x:=1; y:=↑T", PO) == M_LABEL_AS_DATA);                         /* on ФЭСМ the program is not in memory */
    CHECK(S("замкнутая процедура П; начало конец; y:=↑П", "М220") == E_KIND);
    CHECK(S("на К; К: (1,65,0,r); К:=2", PO) == M_LABEL_AS_DATA && t_loc().col == 29);   /* a jump target is a command: the use is the error */
    CHECK(S("на К; К: (7); x:=К", PO) == M_COMMAND && strstr(t_msg(), "jump target"));
    const Sema *s = t_sema("начало на M; T:(055,0450,4405,6057); (7); M: x:=T конец*");
    CHECK(s && s->nwords == 2 && s->words[0].first && !s->words[1].first && s->words[1].value == 7);
    CHECK(s && s->words[0].value == (055ULL << 36 | 0450ULL << 24 | 04405ULL << 12 | 06057ULL));
    s = t_sema("начало T:(1,65,0,r); U:(7); стоп конец*");                     /* a name: T is a command, and U after it begins a block */
    CHECK(s && s->nwords == 1 && s->words[0].first && s->words[0].value == 7);
}
TEST(ls_0_4) {                                                     /* [SYS72] §§1.3.7, 1.4.1, 1.6.5 */
    CHECK(S("k:=3; a:=a←k", PO) == E_OK);                          /* a shift count is any object */
    CHECK(S("код 'x'=11; a:=a→'x'", PO) == E_OK);
    CHECK(S("x:=x←46", PO) == E_SHIFT_COUNT);
    CHECK(S("константа c='56'; x:=x←c", PO) == E_SHIFT_COUNT);     /* 46 */
    CHECK(S("код 's'=10**; a:='s'", PO) == E_OK);                  /* a pattern code has a value */
    CHECK(S("код 'r'=0010:1010; a:=a+'r'", PO) == E_OK);
    CHECK(S("a:=↑5", PO) == E_OK && t_warn() == W_CONSTANT_ADDRESS && t_warn_loc().col == 12);   /* every object has an address */
    CHECK(S("константа c='7'; a:=↑c", PO) == E_OK && t_warn() == W_CONSTANT_ADDRESS);
    CHECK(S("код 's'=10**; a:=↑'s'", PO) == E_OK && t_warn() == W_CONSTANT_ADDRESS);
    CHECK(S("b:=1; a:=↑b", PO) == E_OK && t_warn() == E_OK);
    CHECK(S("a:=↑'нет'", PO) == E_UNDECLARED);
    CHECK(S("замкнутая процедура П; начало конец; П()", PO) == E_SYNTAX);   /* no empty parentheses */
    CHECK(S("замкнутая процедура П(); начало конец", PO) == E_SYNTAX);
}
TEST(reader_command_checks) {
    CHECK(S("(2, 0, 0, r)", PO) == E_OK);
    CHECK(S("(2, 1, 0, r)", PO) == M_COMMAND);
    CHECK(S("(2, 1, 0, r)", PO) == M_COMMAND);
    CHECK(S("(2, 0, 0, 5)", PO) == E_KIND);
    CHECK(S("(11, 0, 0, r)", PO) == M_COMMAND);
    CHECK(S("(3, 65, 0, r); (4, 0, 0, r)", PO) == E_OK);                       /* the byte commands */
    CHECK(S("(4, 1, 0, r)", PO) == M_COMMAND);
    CHECK(S("(3, 65, k, r); (2, 0, 1, r); (5, t, 1, k); (6, 0, k, r); (7, 0, k, r); (10, 0, k, r)", PO) == E_OK);   /* channels; the code is octal */
    CHECK(S("(6, 1, k, r)", PO) == M_COMMAND && S("(10, 1, k, r)", PO) == M_COMMAND && S("(12, 0, 0, r)", PO) == M_COMMAND);
    CHECK(t_err("машина ФЭСМ-4; начало стоп конец*", NULL, STAGE_SEMA) == E_OK);
    CHECK(t_err("машина ФЭСМ-3; начало стоп конец*", NULL, STAGE_SEMA) == t_err("машина ФЭСМ-1; начало стоп конец*", NULL, STAGE_SEMA));
    CHECK(t_err("машина ФЭСМ-3; начало стоп конец*", NULL, STAGE_SEMA) != E_OK);
}
int main(void) {
    RUN(names);
    RUN(declared_before_use);
    RUN(kinds);
    RUN(layouts);
    RUN(procedures);
    RUN(machine_m220);
    RUN(machine_commands);
    RUN(machine_command_checks);
    RUN(opaque_commands_unchanged);
    RUN(expanded_duplicate_cites_call);
    RUN(ls_0_4);
    RUN(reader_command_checks);
    RUN(data_words);
    RUN(joined_name_warning);
    RUN(confusable_warning);
    RUN(storage_order);
    RUN(command_storage_order);
    RUN(strings);
    return t_summary();
}
