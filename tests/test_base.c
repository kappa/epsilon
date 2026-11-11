#include <setjmp.h>
#include <stdlib.h>

#include "test.h"
#include "util.h"
#include "diag.h"
#include "profile.h"

TEST(utf8) {
    uint32_t cp; const char *s = "н−";
    CHECK(utf8_decode(s, s + 5, &cp) == 2 && cp == 0x43D);
    CHECK(utf8_decode(s + 2, s + 5, &cp) == 3 && cp == 0x2212);
    const char *bad = "\xff";
    CHECK(utf8_decode(bad, bad + 1, &cp) == 0);
    const char *lead = "\xd0";
    CHECK(utf8_decode(lead, lead + 1, &cp) == 0);              /* truncated sequence */
}
TEST(profiles) {
    const Profile *m = profile_find("m220"), *p = profile_find("portable-45");
    CHECK(m->word_bits == 45 && m->arith_bits == 36 && m->sig_chars == 5 && !m->index_sum && !m->executable);
    CHECK(p->sig_chars == 0 && p->executable && !p->machine_commands);
    CHECK(profile_find("besm6")->word_bits == 48 && profile_find("minsk22")->word_bits == 36);
    CHECK(profile_find("pdp11") == NULL);
}
TEST(name_keys) {
    Arena *a = arena_new();
    CHECK_STR(name_key(a, profile_find("m220"), "Выборка", strlen("Выборка")), "Выбор");
    CHECK_STR(name_key(a, profile_find("portable-45"), "Выборка", strlen("Выборка")), "Выборка");
    arena_free(a);
}
TEST(diag_format) {
    Diag d = {0}; d.file = "t.eps"; char buf[256] = {0};
    Expansion e = { { 9, 2, 0 }, "выборка" };
    VEC_PUSH(NULL, d.exps, e); VEC_PUSH(NULL, d.exps, e);       /* index 1 is the real entry */
    if (!setjmp(d.jb)) diag_fail(&d, E_DUP_NAME, (SrcLoc){3, 5, 1}, "name '%s'", "A");
    FILE *f = tmpfile(); diag_print(&d, f); rewind(f); fread(buf, 1, 255, f); fclose(f);
    CHECK_STR(buf, "t.eps:3:5: error[E_DUP_NAME]: name 'A'\n"
                   "t.eps:9:2: note: in expansion of open procedure 'выборка'\n");
    CHECK_STR(err_name(R_UNINIT), "R_UNINIT");
    free(d.exps.data);
}

int main(void) {
    RUN(utf8);
    RUN(profiles);
    RUN(name_keys);
    RUN(diag_format);
    return t_summary();
}
