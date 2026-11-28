#include <errno.h>

#include "test.h"
#include "util.h"
#include "library.h"

static const char *odd;
static const char *find(const char **dirs, size_t n, const char *name, const char **hint) {
    static Arena *a; if (!a) a = arena_new();
    LibPath p = libpath_build(a, dirs, n, NULL, NULL);
    return library_find(a, &p, name, hint, &odd);
}
TEST(search_order) {
    const char *ab[] = { "tests/lib/a", "tests/lib/b" }, *ba[] = { "tests/lib/b", "tests/lib/a" }, *h;
    CHECK_STR(find(ab, 2, "Общая", &h), "tests/lib/a/Общая.eps");
    CHECK_STR(find(ba, 2, "Общая", &h), "tests/lib/b/Общая.eps");
    CHECK_STR(find(ab, 2, "Другая", &h), "tests/lib/b/Другая.eps");
    CHECK(find(ab, 2, "Нет", &h) == NULL && h == NULL);
    CHECK(find(ab, 0, "Малая", &h) == NULL);
}
TEST(exact_case_and_hint) {
    const char *a[] = { "tests/lib/nowhere", "tests/lib/a" }, *h;
    CHECK(find(a, 2, "малая", &h) == NULL);
    CHECK_STR(h, "Малая");
    CHECK(find(a, 2, "Малая.eps", &h) == NULL);
}
TEST(both_extensions) {                             /* docs/program-header.md, "Needing a file" */
    const char *ab[] = { "tests/lib/a", "tests/lib/b" }, *ba[] = { "tests/lib/b", "tests/lib/a" }, *h;
    CHECK_STR(find(ab, 2, "Русская", &h), "tests/lib/a/Русская.эпс");       /* the directory decides before the extension */
    CHECK_STR(find(ba, 2, "Русская", &h), "tests/lib/b/Русская.eps");
    CHECK_STR(find(ab, 1, "Двойная", &h), "tests/lib/a/Двойная.eps");       /* in one directory .eps comes first */
    CHECK(find(ab, 1, "русская", &h) == NULL);
    CHECK_STR(h, "Русская");
    CHECK(find(ab, 1, "Русская.эпс", &h) == NULL);
}
TEST(empty_name) {
    const char *a[] = { "tests/lib/a" }, *h;
    CHECK(find(a, 1, "", &h) == NULL && h == NULL);
}
TEST(directory_is_not_a_match) {
    const char *a[] = { "tests/lib/a" }, *ab[] = { "tests/lib/a", "tests/lib/b" }, *h;
    CHECK(find(a, 1, "Папка", &h) == NULL);
    CHECK_STR(odd, "tests/lib/a/Папка.eps");
    CHECK_STR(find(ab, 2, "Папка", &h), "tests/lib/b/Папка.eps");
    CHECK(odd == NULL);
    CHECK(find(a, 1, "Малая", &h) && odd == NULL);
}
TEST(path_building) {
    Arena *ar = arena_new(); const char *flags[] = { "x", "y" };
    LibPath p = libpath_build(ar, flags, 2, "e1::e2:", "d");
    CHECK(p.ndirs == 5);
    CHECK_STR(p.dirs[0], "x"); CHECK_STR(p.dirs[2], "e1"); CHECK_STR(p.dirs[3], "e2"); CHECK_STR(p.dirs[4], "d");
    CHECK(libpath_build(ar, NULL, 0, NULL, "d").ndirs == 1);
    CHECK(libpath_build(ar, NULL, 0, NULL, NULL).ndirs == 0);
    arena_free(ar);
}
TEST(read_existing) {
    Arena *ar = arena_new(); size_t n = 0; const char *why = NULL;
    const char *s = library_read(ar, "tests/lib/a/Малая.eps", &n, &why);
    CHECK(s && why == NULL && n == strlen("начало конец*\n") && memcmp(s, "начало конец*\n", n) == 0);
    arena_free(ar);
}
TEST(read_missing) {
    Arena *ar = arena_new(); size_t n = 0; const char *why = NULL;
    CHECK(library_read(ar, "tests/lib/nowhere/Нет.eps", &n, &why) == NULL && why && strstr(why, strerror(ENOENT)));
    arena_free(ar);
}
TEST(read_directory) {
    Arena *ar = arena_new(); size_t n = 0; const char *why = NULL;
    CHECK(library_read(ar, "tests/lib/a/Папка.eps", &n, &why) == NULL && why != NULL);
    arena_free(ar);
}

int main(void) {
    RUN(search_order);
    RUN(exact_case_and_hint);
    RUN(both_extensions);
    RUN(empty_name);
    RUN(directory_is_not_a_match);
    RUN(path_building);
    RUN(read_existing);
    RUN(read_missing);
    RUN(read_directory);
    return t_summary();
}
