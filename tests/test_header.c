#include <setjmp.h>
#include <stdbool.h>

#include "test.h"
#include "util.h"
#include "diag.h"
#include "token.h"
#include "header.h"

static Header H; static Diag D;
static Arena *A;

static ErrCode hp(const char *src, bool strict) {
    if (A) arena_free(A);
    A = arena_new();
    memset(&D, 0, sizeof D);
    memset(&H, 0, sizeof H);
    if (setjmp(D.jb)) return D.code;
    TokenVec all = lex(A, &D, src, strlen(src), strict);
    H = header_parse(A, &D, all, strict);
    return D.code;
}

TEST(entries) {
    CHECK(hp("язык Эпсилон-1972; машина ФЭСМ-2; описания \"а\", \"б\"; нужно Катунь-1, строки; начало стоп конец*", false) == E_OK);
    CHECK(H.nentries == 4 && H.entries[0].word == HE_LANGUAGE && H.entries[3].nitems == 2);
    CHECK_STR(H.entries[0].items[0].id.name, "Эпсилон");
    CHECK(H.entries[0].items[0].id.has_version && H.entries[0].items[0].id.version == 1972);
    CHECK_STR(H.entries[2].items[1].text, "б");
    CHECK(!H.entries[3].items[1].id.has_version);
    CHECK(H.body == 22);                       /* index of начало */
}
TEST(no_header) {
    CHECK(hp("начало стоп конец*", false) == E_OK && H.nentries == 0 && H.body == 0);
    CHECK(hp("стоп конец*", false) == E_OK && H.nentries == 0 && H.body == 0);      /* no начало */
    CHECK(hp("начало стоп конец*", true) == E_OK);
}
TEST(ids) {
    Id id; Arena *a = arena_new();
    CHECK(id_parse(a, "ФЭСМ-2", &id) && strcmp(id.name, "ФЭСМ") == 0 && id.version == 2);
    CHECK(id_parse(a, "а-б-3", &id) && strcmp(id.name, "а-б") == 0 && id.version == 3);
    CHECK(id_parse(a, "строки", &id) && !id.has_version);
    CHECK(!id_parse(a, "5", &id) && !id_parse(a, "", &id) && !id_parse(a, "а--1", &id) && !id_parse(a, "а-", &id));
    CHECK(!id_parse(a, "а б", &id) && !id_parse(a, "'а'", &id));
    arena_free(a);
}
TEST(errors) {
    CHECK(hp("нужно Катунь-1 начало", false) == E_HEADER_SYNTAX && D.loc.col == 16);
    CHECK(hp("нужно 'Катунь'; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно Катунь - 1; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно Катунь−1; начало", false) == E_HEADER_SYNTAX);      /* U+2212 is not a hyphen */
    CHECK(hp("нужно 5; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно ; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("слово А; начало", false) == E_HEADER_SYNTAX);             /* a keyword is not an entry word */
    CHECK(hp("нужна Катунь; начало", false) == E_HEADER_UNKNOWN && D.loc.col == 1);
    CHECK(hp("описание решение; начало", false) == E_HEADER_UNKNOWN && D.loc.col == 10);
    CHECK(hp("нужно \"Катунь\"; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("машина ФЭСМ, М220; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("машина ФЭСМ; машина ФЭСМ; начало", false) == E_HEADER_DUP && D.loc.col == 14);
    CHECK(hp("машина ФЭСМ; язык Эпсилон-1972; начало", false) == E_HEADER_ORDER);
    CHECK(hp("машина ФЭСМ-1; начало", true) == E_HEADER_IN_STRICT && D.loc.col == 1);
}

int main(void) {
    RUN(entries);
    RUN(no_header);
    RUN(ids);
    RUN(errors);
    if (A) arena_free(A);
    return t_summary();
}
