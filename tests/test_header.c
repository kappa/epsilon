#include <setjmp.h>
#include <stdbool.h>

#include "test.h"
#include "util.h"
#include "diag.h"
#include "token.h"
#include "header.h"
#include "feature.h"
#include "helpers.h"

static Header H; static Diag D;
static Arena *A;

static ErrCode hp(const char *src, bool strict) {
    if (A) arena_free(A);
    A = arena_new();
    memset(&D, 0, sizeof D);
    memset(&H, 0, sizeof H);
    if (setjmp(D.jb)) return D.code;
    TokenVec all = lex(A, &D, src, strlen(src), strict, 0);
    H = header_parse(A, &D, all, strict);
    return D.code;
}

TEST(entries) {
    CHECK(hp("язык Эпсилон-1972; машина ФЭСМ-4; описания \"а\", \"б\"; нужно Катунь-1, строки; начало стоп конец*", false) == E_OK);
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
    CHECK(id_parse(a, "ФЭСМ-4", &id) && strcmp(id.name, "ФЭСМ") == 0 && id.version == 4);
    CHECK(id_parse(a, "а-б-3", &id) && strcmp(id.name, "а-б") == 0 && id.version == 3);
    CHECK(id_parse(a, "строки", &id) && !id.has_version);
    CHECK(!id_parse(a, "5", &id) && !id_parse(a, "", &id) && !id_parse(a, "а--1", &id) && !id_parse(a, "а-", &id));
    CHECK(!id_parse(a, "а б", &id) && !id_parse(a, "'а'", &id));
    CHECK(id_parse(a, "а-4294967295", &id) && id.version == 4294967295u);
    CHECK(!id_parse(a, "а-4294967296", &id));
    arena_free(a);
}
TEST(errors) {
    CHECK(hp("нужно Катунь-1 начало", false) == E_HEADER_SYNTAX && D.loc.col == 16);
    CHECK(hp("нужно 'Катунь'; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно Катунь - 1; начало", false) == E_HEADER_SYNTAX);
    CHECK(t_err("нужно Катунь\xE2\x88\x92" "1; начало стоп конец*", NULL, STAGE_SEMA) == E_BAD_CHAR);   /* U+2212 is not a hyphen */
    CHECK(hp("нужно 5; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно Катунь-4294967296; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("нужно ; начало", false) == E_HEADER_SYNTAX);
    CHECK(hp("слово А; начало", false) == E_HEADER_SYNTAX);             /* a keyword is not an entry word */
    CHECK(hp("нужна Катунь; начало", false) == E_HEADER_UNKNOWN && D.loc.col == 1);
    CHECK(hp("описание решение; начало", false) == E_HEADER_UNKNOWN && D.loc.col == 10);
    CHECK(hp("нужно \"Катунь\"; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("машина ФЭСМ, М220; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("машина ФЭСМ; машина ФЭСМ; начало", false) == E_HEADER_DUP && D.loc.col == 14);
    CHECK(hp("машина ФЭСМ; язык Эпсилон-1972; начало", false) == E_HEADER_ORDER);
    CHECK(hp("машина ФЭСМ-4; начало", true) == E_HEADER_IN_STRICT && D.loc.col == 1);
}
TEST(library_entry) {
    CHECK(hp("библиотека Катунь-1; описание \"а\"; начало", false) == E_OK && H.entries[0].word == HE_LIBRARY);
    CHECK(hp("описание \"а\"; библиотека Катунь-1; начало", false) == E_OK);
    CHECK(hp("библиотека Катунь; начало", false) == E_HEADER_SYNTAX && D.loc.col == 12);
    CHECK(hp("библиотека \"Катунь\"; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("библиотека А-1, Б-1; начало", false) == E_HEADER_UNKNOWN);
    CHECK(hp("библиотека А-1; библиотека А-1; начало", false) == E_HEADER_DUP);
    CHECK(hp("библиотека А-1; язык Эпсилон-1972; начало", false) == E_HEADER_ORDER);
}

static ErrCode lc(const char *path, const char *src) {
    if (hp(src, false) != E_OK) return D.code;
    if (setjmp(D.jb)) return D.code;
    library_entry_check(A, &D, &H, path);
    return E_OK;
}

TEST(library_name_matches_file) {
    CHECK(lc("lib/Катунь.eps", "библиотека Катунь-1; начало") == E_OK);
    CHECK(lc("Катунь.eps", "библиотека Катунь-1; начало") == E_OK);
    CHECK(lc("lib/Другая.eps", "библиотека Катунь-1; начало") == E_LIBRARY);
    CHECK(lc("lib/катунь.eps", "библиотека Катунь-1; начало") == E_LIBRARY);
    CHECK(lc("lib/Катунь.txt", "библиотека Катунь-1; начало") == E_LIBRARY);
    CHECK(lc("whatever.eps", "описание \"а\"; начало") == E_OK);
    CHECK(t_err("библиотека test-1; начало стоп конец*", NULL, STAGE_SEMA) == E_OK);
    CHECK(t_err("библиотека Иное-1; начало стоп конец*", NULL, STAGE_HEADER) == E_LIBRARY && t_loc().col == 12);
}

static const Feature T[] = { { "строки", 1, FK_EXTENSION }, { "Обь", 2, FK_SERVICE }, { "строки", 2, FK_EXTENSION } };
static Config C;

static ErrCode rs(const char *src, const char *machine, const char *need) {
    memset(&C, 0, sizeof C);
    if (hp(src, false) != E_OK) return D.code;
    Id m = { 0 }, n = { 0 };
    if ((machine && !id_parse(A, machine, &m)) || (need && !id_parse(A, need, &n))) return E_HEADER_SYNTAX;
    static const char *dirs[] = { "tests/lib/f" };                   /* the files of the features in T */
    Selection s = { m, machine != NULL, need ? &n : NULL, need != NULL, { dirs, 1 } };
    if (setjmp(D.jb)) return D.code;
    C = config_resolve(A, &D, &H, &s, T, sizeof T / sizeof T[0]);
    return D.code;
}

TEST(defaults) {
    CHECK(rs("начало", NULL, NULL) == E_OK);
    CHECK_STR(C.machine->id, "ФЭСМ-4");
    CHECK(C.machine_default && C.nfeatures == 0 && C.language_version == 1972);
}
TEST(selection) {
    CHECK(rs("машина М220; нужно Обь-2, строки; начало", NULL, NULL) == E_OK);
    CHECK_STR(C.machine->name, "М220");
    CHECK(!C.machine_default && C.nfeatures == 2 && C.features[0]->kind == FK_SERVICE);
    CHECK(rs("нужно строки; начало", "М220", "Обь") == E_OK && C.nfeatures == 2 && !C.machine_default);
    CHECK(rs("машина М220; нужно строки-1; начало", "М220-1", "строки") == E_OK && C.nfeatures == 1);
    CHECK(rs("машина М220-1; начало", "М220", NULL) == E_OK && C.nfeatures == 0);
    CHECK(rs("нужно строки; начало", NULL, "строки-1") == E_OK && C.nfeatures == 1);
}
TEST(unknown) {
    CHECK(rs("язык Алгол-60; начало", NULL, NULL) == E_FEATURE_UNKNOWN);
    CHECK(rs("язык Эпсилон-1973; начало", NULL, NULL) == E_FEATURE_UNKNOWN);
    CHECK(rs("машина ФЭСМ-9; начало", NULL, NULL) == E_FEATURE_UNKNOWN && D.loc.col == 8);
    CHECK(rs("нужно Обь-1; начало", NULL, NULL) == E_FEATURE_UNKNOWN);
    CHECK(rs("начало", "pdp11", NULL) == E_FEATURE_UNKNOWN && D.loc.line == 0);
    CHECK(rs("начало", NULL, "Котунь") == E_FEATURE_UNKNOWN && D.loc.line == 0);
}
TEST(hint) {
    CHECK(rs("машина фэсм; начало", NULL, NULL) == E_FEATURE_UNKNOWN && strstr(D.msg, "did you mean 'ФЭСМ'"));
    CHECK(rs("нужно обь; начало", NULL, NULL) == E_FEATURE_UNKNOWN && strstr(D.msg, "did you mean 'Обь'"));
    CHECK(rs("язык эпсилон; начало", NULL, NULL) == E_FEATURE_UNKNOWN && strstr(D.msg, "did you mean 'Эпсилон'"));
    CHECK(rs("нужно Котунь; начало", NULL, NULL) == E_FEATURE_UNKNOWN && !strstr(D.msg, "did you mean"));
}
TEST(conflicts) {
    CHECK(rs("нужно строки, строки-1; начало", NULL, NULL) == E_HEADER_DUP && D.loc.col == 15);
    CHECK(rs("машина ФЭСМ; начало", "М220", NULL) == E_FEATURE_CONFLICT && D.loc.line == 1 && D.loc.col == 8);
    CHECK(rs("нужно Обь-2; начало", NULL, "Обь-3") == E_FEATURE_UNKNOWN);          /* 3 does not exist */
    CHECK(rs("нужно строки-1; начало", NULL, "строки-2") == E_FEATURE_CONFLICT && D.loc.line == 1 && D.loc.col == 7);
}

TEST(through_translate) {
    uint64_t v[2];
    CHECK(t_run("описание \"а\"; начало язык:=1; нужно:=2; стоп конец*", "язык,нужно", v) == E_OK && v[0] == 1 && v[1] == 2);
    CHECK(t_err("машина М220; начало Выборка1:=1; слово Выборка2[3]; стоп конец*", "М220", STAGE_SEMA) == E_USE_BEFORE_DECL);   /* five significant characters */
    CHECK(t_err("машина М220; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_CONFLICT);
    CHECK(t_err("стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);                    /* no начало: not a header error */
    CHECK(t_err("описание \"x\"; начало x:=\"а\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_CHAR && t_loc().col == 25);
    CHECK(t_err("нужно Котунь; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);
    CHECK(t_err("машина ФЭСМ; начало стоп конец*", "ФЭСМ", STAGE_HEADER) == E_OK);
}
TEST(strings_feature) {
    CHECK(feature_count == 2 && strcmp(feature_table[0].name, "строки") == 0);
    CHECK(t_err("нужно строки; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно строки-1; начало стоп конец*", "М220", STAGE_SEMA) == E_FEATURE_CONFLICT);
    CHECK(t_err("нужно строки-2; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);
    CHECK(t_err("нужно Строки; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "did you mean 'строки'"));
}
TEST(no_begin_no_header) {
    CHECK(t_err("описание \"а\";", NULL, STAGE_HEADER) == E_SYNTAX && t_loc().col == 1 && strstr(t_msg(), "expected 'начало'"));
    CHECK(t_err("описание \"а\";", NULL, STAGE_PARSE) == E_SYNTAX && t_loc().col == 1);
    CHECK(t_err("машина М220;", NULL, STAGE_HEADER) == E_SYNTAX && t_loc().col == 1 && strstr(t_msg(), "expected 'начало'"));
    CHECK(t_err("машина М220;", NULL, STAGE_PARSE) == E_SYNTAX && t_loc().col == 1);
    CHECK(t_err("", NULL, STAGE_HEADER) == E_OK);
}
TEST(machine_from_header_only) {
    CHECK(t_err("машина М220; начало Выборка1:=1; слово Выборка2[3]; стоп конец*", NULL, STAGE_SEMA) == E_USE_BEFORE_DECL);
    CHECK(t_err("начало Выборка1:=1; слово Выборка2[3]; стоп конец*", NULL, STAGE_SEMA) == E_OK);
}
TEST(error_location_counts_header_lines) {
    CHECK(t_err("описание \"а\";\nначало\n  $ конец*", "ФЭСМ", STAGE_LEX) == E_BAD_CHAR && t_loc().line == 3);
    CHECK(t_err("описание \"а\";\nначало\n x:=; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && t_loc().line == 3);
}

TEST(english_header_words) {
    CHECK(t_err("language Эпсилон-1972; machine ФЭСМ; description \"a\"; needs строки; begin x := \"я\"; stop end*", NULL, STAGE_SEMA) == E_OK && t_warn() == E_OK);
    CHECK(t_err("descriptions \"a\", \"b\"; begin stop end*", NULL, STAGE_SEMA) == E_OK);
    CHECK(t_err("begin language := 1; needs := 2; library := 3; stop end*", NULL, STAGE_SEMA) == E_OK);   /* unreserved in the text */
    CHECK(t_err("machine М220; begin stop end*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_CONFLICT);
    CHECK(t_err("need строки; begin stop end*", NULL, STAGE_SEMA) == E_HEADER_UNKNOWN);
}
TEST(mixed_spellings_warn) {
    CHECK(t_err("начало x := 1; stop конец*", NULL, STAGE_SEMA) == E_OK && t_warn() == W_MIXED_KEYWORDS && t_warn_loc().col == 16);
    CHECK(t_err("begin x := 1; стоп end*", NULL, STAGE_SEMA) == E_OK && t_warn() == W_MIXED_KEYWORDS && t_warn_loc().col == 15);
    CHECK(t_err("машина ФЭСМ; begin stop end*", NULL, STAGE_SEMA) == E_OK && t_warn() == W_MIXED_KEYWORDS && t_warn_loc().col == 14);
    CHECK(t_err("machine ФЭСМ; начало стоп конец*", NULL, STAGE_SEMA) == E_OK && t_warn() == W_MIXED_KEYWORDS && t_warn_loc().col == 15);
    CHECK(t_err("начало x := 1; на m; stop; m: стоп конец*", NULL, STAGE_SEMA) == E_OK && t_warn() == W_MIXED_KEYWORDS && t_warn_loc().col == 22);
    CHECK(t_warns() == 1);                                                                        /* once per file */
    CHECK(t_err("begin x := 1; stop end*", NULL, STAGE_SEMA) == E_OK && t_warn() == E_OK);
    CHECK(t_err("начало y := 3; x := y - 1; x <= 2 ? да m; m: стоп конец*", NULL, STAGE_SEMA) == E_OK && t_warn() == E_OK);   /* operators do not count */
}
int main(void) {
    RUN(entries);
    RUN(no_header);
    RUN(ids);
    RUN(errors);
    RUN(library_entry);
    RUN(library_name_matches_file);
    RUN(defaults);
    RUN(selection);
    RUN(unknown);
    RUN(hint);
    RUN(conflicts);
    RUN(english_header_words);
    RUN(mixed_spellings_warn);
    RUN(through_translate);
    RUN(strings_feature);
    RUN(no_begin_no_header);
    RUN(machine_from_header_only);
    RUN(error_location_counts_header_lines);
    if (A) arena_free(A);
    return t_summary();
}
