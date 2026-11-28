#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "test.h"
#include "helpers.h"
#include "translate.h"
#include "ir.h"
#include "lower.h"

#define P(body) "начало " body " конец*"

static IrProgram *L(const char *body) {
    static Arena *a; if (!a) a = arena_new();
    static Diag d; static Translation t; char *src = arena_alloc(a, strlen(body) + 64);
    sprintf(src, "начало %s конец*", body);
    return translate(a, &d, t_sel("ФЭСМ"), src, strlen(src), false, STAGE_LOWER, &t) ? t.ir : NULL;
}
static IrProgram *LS(const char *body) {
    static Arena *a; if (!a) a = arena_new();
    static Diag d; static Translation t; char *src = arena_alloc(a, strlen(body) + 64);
    sprintf(src, "нужно строки; начало %s конец*", body);
    d = (Diag){0}; diag_add_file(&d, a, "test.eps");            /* the file of строки is found beside it */
    return translate(a, &d, t_sel("ФЭСМ"), src, strlen(src), false, STAGE_LOWER, &t) ? t.ir : NULL;
}
TEST(example_7_12) {
    IrProgram *p = L("i:=0; s:=0; М1: i:=i+1; s:=s+i; i<10? да М1; стоп");
    CHECK(p->ninstrs == 7 && p->static_cells == 2);
    CHECK_STR(p->syms[0].name, "i"); CHECK(p->syms[0].addr == 1 && p->syms[1].addr == 2);
    CHECK(p->instrs[2].op == I_BIN && p->instrs[2].sub == '+' && p->instrs[2].dst.v == 1 && p->instrs[2].b.kind == OPD_IMM);
    CHECK(p->instrs[4].op == I_BR && p->instrs[4].sub == '<' && p->instrs[4].target == 2);
    CHECK(p->instrs[5].op == I_STOP && p->instrs[6].op == I_TRAP && p->instrs[6].aux == R_FELL_OFF_END);
}
TEST(layout_and_syllables) {
    IrProgram *p = L("слово A[3:6:13:20]; A[4]:=1");
    CHECK(p->layouts[0].nsyllables == 4 && p->layouts[0].shift[0] == 42 && p->layouts[0].shift[3] == 3 && p->layouts[0].width[2] == 13);
    CHECK(p->instrs[0].dst.kind == OPD_SYLLABLE && !p->instrs[0].dst.ix.a.is_cell && p->instrs[0].dst.ix.a.v == 4);
}
TEST(vectors) {
    IrProgram *p = L("список A[n×9]; A[k+1]:=7; список слов W[3×5:5]; x:=W[2,1]");
    CHECK(p->instrs[0].op == I_ALLOC && p->instrs[0].aux == 9 && p->instrs[0].a.kind == OPD_CELL);
    CHECK(p->instrs[1].dst.kind == OPD_ELEM && p->instrs[1].dst.layout == 9 && p->instrs[1].dst.ix.op == '+' && p->instrs[1].dst.ix.a.is_cell);
    CHECK(p->instrs[2].op == I_ALLOC && p->instrs[2].aux == 0 && p->instrs[3].a.kind == OPD_WSYLLABLE);
}
TEST(procedures) {
    IrProgram *p = L("замкнутая процедура П(a,b); начало конец; П(x,5); стоп");
    /* 0 jump->2, 1 ret, 2 a←x, 3 b←5, 4 call->1, 5 stop, 6 trap */
    CHECK(p->instrs[0].op == I_JUMP && p->instrs[0].target == 2 && p->instrs[1].op == I_RET);
    CHECK(p->instrs[4].op == I_CALL && p->instrs[4].target == 1 && p->static_cells == 3);
    CHECK(p->instrs[2].dst.v == 1 && p->instrs[2].a.v == 3 && p->instrs[3].dst.v == 2 && p->instrs[3].a.kind == OPD_IMM);
    CHECK(p->nprocs == 1 && p->procs[0].entry == 1 && p->procs[0].end == 1);
}
TEST(codes_and_print) {
    IrProgram *p = L("код 'пм'=10**; x:=9; x∉'пм'? да Д; Д: стоп");
    CHECK(p->codesets[0].mask == 12 && p->instrs[1].op == I_BR_IN && p->instrs[1].sub == 'n' && p->instrs[1].target == 2);
    char buf[64] = {0}; FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    ir_print(p, NULL, false, f); rewind(f); fgets(buf, sizeof buf, f); fclose(f);
    CHECK_STR(buf, "0000 move @1 <- #9\n");
}
TEST(machine_command) {
    IrProgram *p = L("x:=65; (1, x, 0, r); стоп");
    CHECK(p->instrs[1].op == I_CMD && p->instrs[1].aux == 1);
    CHECK(p->instrs[1].a.kind == OPD_CELL && p->instrs[1].b.kind == OPD_IMM && p->instrs[1].b.v == 0);
    CHECK(p->instrs[1].dst.kind == OPD_CELL && p->instrs[1].dst.v == 2);
    char buf[3][64] = {{0}}; FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    ir_print(p, NULL, false, f); rewind(f);
    for (int i = 0; i < 3; i++) if (!fgets(buf[i], sizeof buf[i], f)) buf[i][0] = 0;
    fclose(f);
    CHECK_STR(buf[1], "0001 cmd 1 @1 #0 -> @2\n");
}
TEST(data_words) {                                    /* docs/fesm.md, "Data words" */
    IrProgram *p = L("на M; T:(7); (10); M: x:=T; a:=↑T; стоп");
    CHECK(p->instrs[1].op == I_TRAP && p->instrs[1].aux == R_DATA_EXECUTED);          /* one trap for the block */
    CHECK(p->instrs[2].op == I_MOVE && p->instrs[2].a.kind == OPD_CELL && p->instrs[2].a.v == p->static_cells + 1);
    CHECK(p->instrs[3].op == I_ADDR && p->instrs[3].a.v == p->static_cells + 1);
    CHECK(p->ndata == 2 && p->data[0] == 7 && p->data[1] == 8);
}
TEST(opaque_command_not_lowered) {
    CHECK(t_err(P("(50,2500,0,0); стоп"), "М220", STAGE_LOWER) == M_NO_BACKEND);
}
TEST(raw_command_not_lowered) {          /* a backend for a machine with an opaque set must not drop its commands */
    Machine pr = *machine_find("ФЭСМ");
    pr.commands = (CommandSet){ CS_OPAQUE, NULL, 0 };
    Arena *a = arena_new(); Diag d = {0};
    Config c = { .machine = &pr, .has_backend = true };
    if (!setjmp(d.jb)) {
        const char *src = P("(50,2500,0,0); стоп");
        Expanded e = expand_open(a, &d, &pr, lex(a, &d, src, strlen(src), false, 0));
        Program *prog = parse(a, &d, &pr, e.tokens, false);
        lower(a, &d, &c, prog, sema_check(a, &d, &pr, prog, e.macros, e.nmacros, NULL, 0, false));
    }
    CHECK(d.code == M_COMMAND);
    arena_free(a);
}
TEST(features_from_config) {
    static const Feature f[] = { { "строки", 1, FK_EXTENSION }, { "Обь", 2, FK_SERVICE } };
    const Feature *fs[] = { &f[0], &f[1] };
    Arena *a = arena_new(); Diag d = {0}; Translation t;
    const char *src = P("стоп");
    IrProgram *p = NULL;
    if (translate(a, &d, t_sel("ФЭСМ"), src, strlen(src), false, STAGE_SEMA, &t) && !setjmp(d.jb)) {
        Config c = t.config; c.features = fs; c.nfeatures = 2;
        p = lower(a, &d, &c, t.ast, t.sema);
    }
    CHECK(p && p->nfeatures == 2);
    if (p) { CHECK_STR(p->features[0], "строки-1"); CHECK_STR(p->features[1], "Обь-2"); }
    arena_free(a);
}
TEST(stored_texts) {
    IrProgram *p = LS("x:=\"да\"; y:=\"\"; z:=\"д\"; стоп");
    CHECK(p->static_cells == 3 && p->ndata == 6);
    uint64_t want[6] = { 2, 1076, 1072, 0, 1, 1076 };
    CHECK(memcmp(p->data, want, sizeof want) == 0);
    CHECK(p->instrs[0].a.kind == OPD_IMM && p->instrs[0].a.v == 4);
    CHECK(p->instrs[1].a.v == 7 && p->instrs[2].a.v == 8);
}
TEST(stored_texts_after_named_storage) {
    IrProgram *p = LS("замкнутая процедура П(а,б); начало конец; П(\"я\", 9); стоп");
    CHECK(p->static_cells == 2 && p->ndata == 2);                  /* а, б; a call needs no cells of its own */
    CHECK(p->instrs[2].op == I_MOVE && p->instrs[2].a.kind == OPD_IMM && p->instrs[2].a.v == 3);
}
TEST(addressed_constants_after_data_words) {                       /* docs/fesm.md, "Decisions" */
    IrProgram *p = LS("на Д; Т: (7); Д: x:=\"я\"; y:=↑5; z:=↑5; w:=↑6; стоп");
    CHECK(p->static_cells == 4 && p->ndata == 5);                  /* text (2), data word, 5, 6 */
    CHECK(p->data[2] == 7 && p->data[3] == 5 && p->data[4] == 6);
    CHECK(p->instrs[3].op == I_MOVE && p->instrs[3].a.kind == OPD_IMM && p->instrs[3].a.v == 8 && p->instrs[4].a.v == 8 && p->instrs[5].a.v == 9);
}
TEST(stored_text_outside_bmp) {
    IrProgram *p = LS("x:=\"\U0001F600\"; стоп");
    CHECK(p->ndata == 2 && p->data[0] == 1 && p->data[1] == 128512);
}
TEST(no_strings_no_data) { CHECK(L("x:=1; стоп")->ndata == 0); }
TEST(check_only_machine) { CHECK(t_err(P("стоп"), "М220", STAGE_LOWER) == M_NO_BACKEND); }

int main(void) {
    static const char *bare[] = { "tests/lib/f" };                /* a строки file with no procedures: these tests count cells and instructions */
    t_libs(bare, 1);
    RUN(example_7_12);
    RUN(layout_and_syllables);
    RUN(vectors);
    RUN(procedures);
    RUN(codes_and_print);
    RUN(machine_command);
    RUN(data_words);
    RUN(opaque_command_not_lowered);
    RUN(raw_command_not_lowered);
    RUN(features_from_config);
    RUN(check_only_machine);
    RUN(stored_texts);
    RUN(stored_texts_after_named_storage);
    RUN(addressed_constants_after_data_words);
    RUN(stored_text_outside_bmp);
    RUN(no_strings_no_data);
    return t_summary();
}
