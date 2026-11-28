#include <setjmp.h>
#include <stdlib.h>

#include "test.h"
#include "util.h"
#include "diag.h"
#include "machine.h"
#include "backend.h"

TEST(utf8) {
    uint32_t cp; const char *s = "н\xE2\x88\x92";
    CHECK(utf8_decode(s, s + 5, &cp) == 2 && cp == 0x43D);
    CHECK(utf8_decode(s + 2, s + 5, &cp) == 3 && cp == 0x2212);
    const char *bad = "\xff";
    CHECK(utf8_decode(bad, bad + 1, &cp) == 0);
    const char *lead = "\xd0";
    CHECK(utf8_decode(lead, lead + 1, &cp) == 0);              /* truncated sequence */
}
TEST(utf8_encode) {
    char b[4];
    CHECK(utf8_encode(0x41, b) == 1 && b[0] == 'A');
    CHECK(utf8_encode(0x434, b) == 2 && memcmp(b, "д", 2) == 0);
    CHECK(utf8_encode(0x2212, b) == 3 && memcmp(b, "\xE2\x88\x92", 3) == 0);
    CHECK(utf8_encode(0x1F600, b) == 4 && memcmp(b, "\xF0\x9F\x98\x80", 4) == 0);
    CHECK(utf8_encode(0xD800, b) == 0 && utf8_encode(0xDFFF, b) == 0 && utf8_encode(0x110000, b) == 0);
    CHECK(utf8_encode(0x7F, b) == 1 && utf8_encode(0x80, b) == 2 && utf8_encode(0x7FF, b) == 2);
    CHECK(utf8_encode(0x800, b) == 3 && utf8_encode(0xFFFF, b) == 3);
    CHECK(utf8_encode(0x10000, b) == 4 && utf8_encode(0x10FFFF, b) == 4 && memcmp(b, "\xF4\x8F\xBF\xBF", 4) == 0);
    CHECK(utf8_encode(0xD7FF, b) == 3 && memcmp(b, "\xED\x9F\xBF", 3) == 0);
    CHECK(utf8_encode(0xE000, b) == 3 && memcmp(b, "\xEE\x80\x80", 3) == 0);
}
TEST(machines) {
    const Machine *m = machine_find("М220"), *p = machine_find("ФЭСМ");
    CHECK(m->word_bits == 45 && m->arith_bits == 36 && m->sig_chars == 5);
    CHECK(p->sig_chars == 0);
    CHECK(machine_find("БЭСМ6")->word_bits == 48 && machine_find("Минск22")->word_bits == 36);
    CHECK(machine_find("pdp11") == NULL);
    CHECK(machine_find("portable-45") == NULL && machine_find("фэсм") == NULL);
    CHECK_STR(machine_find("ФЭСМ")->id, "ФЭСМ-4");
    CHECK(machine_find("БЭСМ6")->version == 1 && machine_count == 4);
    CHECK(machine_find("ФЭСМ")->version == 4 && machine_find("ФЭСМ")->commands.kind == CS_DEFINED);
    CHECK(command_find(machine_find("ФЭСМ"), 1) && command_find(machine_find("ФЭСМ"), 2) && command_find(machine_find("ФЭСМ"), 8) && !command_find(machine_find("ФЭСМ"), 9));
    CHECK(machine_find("М220")->commands.kind == CS_OPAQUE && !command_find(machine_find("М220"), 1));
    CHECK(backend_find(machine_find("ФЭСМ"), NULL) && backend_find(machine_find("ФЭСМ"), "vm"));
    CHECK(!backend_find(machine_find("М220"), NULL) && !backend_find(machine_find("ФЭСМ"), "js"));
}
TEST(name_keys) {
    Arena *a = arena_new();
    CHECK_STR(name_key(a, machine_find("М220"), "Выборка", strlen("Выборка"), 0), "Выбор");
    CHECK_STR(name_key(a, machine_find("ФЭСМ"), "Выборка", strlen("Выборка"), 0), "Выборка");
    arena_free(a);
}
TEST(diag_format) {
    Diag d = {0}; diag_add_file(&d, NULL, "t.eps"); char buf[256] = {0};
    Expansion e = { { 9, 2, 0, 0 }, "выборка", false };
    VEC_PUSH(NULL, d.exps, e); VEC_PUSH(NULL, d.exps, e);       /* index 1 is the real entry */
    if (!setjmp(d.jb)) diag_fail(&d, E_DUP_NAME, (SrcLoc){3, 5, 1, 0}, "name '%s'", "A");
    FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    diag_print(&d, f); rewind(f); fread(buf, 1, 255, f); fclose(f);
    CHECK_STR(buf, "t.eps:3:5: error[E_DUP_NAME]: name 'A'\n"
                   "t.eps:9:2: note: in expansion of open procedure 'выборка'\n");
    CHECK_STR(err_name(R_UNINIT), "R_UNINIT");
    free(d.exps.data); free(d.files.data);
}
TEST(expansion_notes_capped) {
    Diag d = {0}; diag_add_file(&d, NULL, "t.eps"); char buf[2048] = {0};
    VEC_PUSH(NULL, d.exps, ((Expansion){ { 0, 0, 0, 0 }, NULL, false }));
    for (uint32_t i = 1; i <= 10; i++) VEC_PUSH(NULL, d.exps, ((Expansion){ { i, 1, i - 1, 0 }, "r", false }));
    diag_set(&d, E_OPEN_DEPTH, (SrcLoc){ 20, 1, 10, 0 }, "deep");
    FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    diag_print(&d, f); rewind(f); fread(buf, 1, sizeof buf - 1, f); fclose(f);
    CHECK_STR(buf, "t.eps:20:1: error[E_OPEN_DEPTH]: deep\n"
                   "t.eps:10:1: note: in expansion of open procedure 'r'\n"
                   "t.eps:9:1: note: in expansion of open procedure 'r'\n"
                   "t.eps:8:1: note: in expansion of open procedure 'r'\n"
                   "t.eps:7:1: note: in expansion of open procedure 'r'\n"
                   "t.eps:6:1: note: in expansion of open procedure 'r'\n"
                   "t.eps:5:1: note: in expansion of open procedure 'r'\n"
                   "t.eps:4:1: note: in expansion of open procedure 'r'\n"
                   "t.eps:3:1: note: in expansion of open procedure 'r'\n"
                   "t.eps:2:1: note: … and 2 more expansion levels\n");
    free(d.exps.data); free(d.files.data);
}

TEST(diag_command_line) {
    Diag d = {0}; diag_add_file(&d, NULL, "t.eps"); char buf[128] = {0};
    diag_set(&d, E_FEATURE_UNKNOWN, (SrcLoc){0}, "unknown machine 'pdp11'");
    FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    diag_print(&d, f); rewind(f); fread(buf, 1, sizeof buf - 1, f); fclose(f);
    CHECK_STR(buf, "command line: error[E_FEATURE_UNKNOWN]: unknown machine 'pdp11'\n");
    free(d.files.data);
}

TEST(diag_files) {
    Arena *a = arena_new(); Diag d = {0}; char buf[256] = {0};
    CHECK(diag_add_file(&d, a, "prog.eps") == 0 && diag_add_file(&d, a, "lib/Б.eps") == 1);
    VEC_PUSH(a, d.exps, ((Expansion){ { 0, 0, 0, 0 }, NULL, false }));
    VEC_PUSH(a, d.exps, ((Expansion){ { 7, 3, 0, 0 }, "м", false }));          /* called from prog.eps */
    diag_set(&d, E_KIND, (SrcLoc){ 4, 9, 1, 1 }, "bad");                 /* body token in lib/Б.eps */
    FILE *f = tmpfile(); if (!f) { T_FAIL("tmpfile failed"); return; }
    diag_print(&d, f); rewind(f); fread(buf, 1, sizeof buf - 1, f); fclose(f);
    CHECK_STR(buf, "lib/Б.eps:4:9: error[E_KIND]: bad\n"
                   "prog.eps:7:3: note: in expansion of open procedure 'м'\n");
    arena_free(a);
}

int main(void) {
    RUN(utf8);
    RUN(utf8_encode);
    RUN(machines);
    RUN(name_keys);
    RUN(diag_format);
    RUN(expansion_notes_capped);
    RUN(diag_command_line);
    RUN(diag_files);
    return t_summary();
}
