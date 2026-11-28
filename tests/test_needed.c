#include "test.h"
#include "helpers.h"

static uint64_t v[8];
TEST(procedures_and_order) {
    CHECK(t_run("нужно А, Б; начало ДваА(21); стоп конец*", "результат,вв,аа,бб", v) == E_OK);
    CHECK(v[0] == 42 && v[1] == 1 && v[2] == 2 && v[3] == 3);            /* В once, then А, then Б */
    CHECK(t_run("нужно Б, А; начало стоп конец*", "аа,бб", v) == E_OK && v[0] == 3 && v[1] == 2);
    CHECK(t_run("нужно Б-1, В-3; начало стоп конец*", "бб", v) == E_OK && v[0] == 2);
}
TEST(versions) {
    CHECK(t_err("нужно В-4; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);
    CHECK(t_err("нужно А-1; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);     /* А declares none */
    CHECK(t_err("нужно А; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно Б, В-4; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && t_loc().col == 10);
}
TEST(failures) {
    CHECK(t_err("нужно Нет; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "tests/lib/c"));
    CHECK(t_err("нужно а; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "did you mean 'А'"));
    CHECK(t_err("нужно Цикл1; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_DEPENDENCY);
    CHECK(t_err("нужно Сирота; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_DEPENDENCY && t_loc().file != 0);
    CHECK(t_err("нужно ДляМ220; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_CONFLICT && t_loc().file == 0);
    CHECK(t_err("нужно ДляМ220; начало стоп конец*", "М220", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно Чужое; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_LIBRARY && t_loc().file != 0);
    CHECK(t_err("нужно Плохая; начало стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX && t_loc().file != 0 && t_loc().line == 1);
}
TEST(spaced_names_in_a_needed_file) {
    CHECK(t_run("нужно Проб; начало ь сч:=1; дайсчёт; мой:=ьсч; стоп конец*", "счёт,мой", v) == E_OK);
    CHECK(v[0] == 7 && v[1] == 1);                                   /* ь сч is private in each file */
}
TEST(data_labels_between_files) {
    /* a library's command label used as data by the program: the program's error */
    CHECK(t_err("нужно Ком;\nначало Ком := 1; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME && t_loc().file == 0 && t_loc().line == 2);
    /* a library's scalar and the program's data label of the same name do not merge */
    CHECK(t_err("нужно Общая;\nначало на S; Общ: (5); S: x := Общ; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME && t_loc().file == 0 && t_loc().line == 2);
}
TEST(stop_in_a_needed_file) {
    CHECK(t_run("нужно Стоп; начало после:=1; стоп конец*", "было,после", v) == E_OK);
    CHECK(v[0] == 1 && v[1] == UINT64_MAX);
}
TEST(error_in_program_keeps_its_line) {
    CHECK(t_err("нужно А;\nначало\n x:= ; стоп конец*", "ФЭСМ", STAGE_PARSE) == E_SYNTAX);
    CHECK(t_loc().file == 0 && t_loc().line == 3);
}
TEST(strings_per_file) {
    CHECK(t_run("нужно Строчная; начало ДлинаДа; стоп конец*", "длина", v) == E_OK && v[0] == 2);
    CHECK(t_err("нужно Строчная; начало x:=\"а\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_CHAR && t_loc().file == 0);
    CHECK(t_err("нужно А, строки; начало x:=\"а\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
}
TEST(private_names) {
    CHECK(t_run("нужно Личная; начало ьн:=1; Личное; мой:=ьн; стоп конец*", "видно,мой,ьн", v) == E_OK);
    CHECK(v[0] == 7 && v[1] == 1 && v[2] == 1);
    CHECK(t_run("нужно Личная, Макро; начало Плюс; Сколько; Личное; стоп конец*", "счёт,видно", v) == E_OK);
    CHECK(v[0] == 6 && v[1] == 7);                                   /* Макро's ьн went 5→6; Личная's stayed 7 */
    CHECK(t_run("нужно Макро; начало ьн:=100; Плюс; Сколько; стоп конец*", "счёт,ьн", v) == E_OK);
    CHECK(v[0] == 6 && v[1] == 100);
    CHECK(t_run("нужно А; начало ДваА(4); стоп конец*", "результат", v) == E_OK && v[0] == 8);
}
TEST(private_names_shown_as_written) {
    CHECK(t_run("нужно Личная; начало Пусто; стоп конец*", "", v) == R_UNINIT && t_loc().file != 0);
    CHECK(strstr(t_msg(), "'ьпусто'") != NULL);                      /* a needed file's private name, as written */
    CHECK(t_err("нужно Личная; начало слово ьн[3]; ьн:=1; замкнутая процедура ьн; начало конец; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);
    CHECK(strstr(t_msg(), "'ьн'") != NULL);
}
TEST(strict_keeps_the_prohibition) {
    CHECK(t_err_strict("начало ьн:=1; стоп конец*", STAGE_SEMA) == E_RESERVED_NAME && t_loc().col == 8);
    CHECK(t_err("начало ьн:=1; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
}
TEST(strict_rejects_private_code_names) {
    CHECK(t_err_strict("начало код 'ьк'=1; стоп конец*", STAGE_SEMA) == E_RESERVED_NAME && t_loc().col == 12);
    CHECK(t_err_strict("начало код 'Ьк'=1; стоп конец*", STAGE_SEMA) == E_RESERVED_NAME);
    CHECK(t_err("начало код 'ьк'=1; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
}
TEST(private_open_procedure) {
    CHECK(t_run("нужно Скрытая; начало стоп конец*", "итог", v) == E_OK && v[0] == 2);
    CHECK(t_err("нужно Скрытая; начало ьШаг; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_UNDECLARED && t_loc().file == 0);
    CHECK(t_run("нужно Скрытая; начало открытая процедура ьШаг; начало мой:=1 конец; ьШаг; стоп конец*", "мой,итог", v) == E_OK);
    CHECK(v[0] == 1 && v[1] == 2);
}
TEST(private_names_beyond_significant_prefix) {          /* М220: 5 significant characters */
    CHECK(t_err("нужно Счётчик; начало слово ьсчётчик[4]; стоп конец*", "М220", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно Счётчик; начало слово ьсчётчик[4]; слово ьсчётные[2]; стоп конец*", "М220", STAGE_SEMA) == E_DUP_NAME);
    CHECK(t_err("нужно Совпадение; начало стоп конец*", "М220", STAGE_SEMA) == E_DUP_NAME && t_loc().file != 0);
    CHECK(strstr(t_msg(), "'ьсчёт'") != NULL);                       /* a needed file's key, without its marker */
}
TEST(language_version_in_message) {
    CHECK(t_err("нужно Позже; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_CONFLICT);
    CHECK(strstr(t_msg(), "'Эпсилон-1975'") != NULL);
}
TEST(clashes_are_reported_in_the_needing_file) {
    #define CL(body) t_err("нужно Имена;\nначало\n" body "\nстоп конец*", "ФЭСМ", STAGE_SEMA)
    #define AT_PROGRAM (t_loc().file == 0 && t_loc().line == 3 && strstr(t_msg(), "Имена.eps"))
    CHECK(CL("слово Общий[3:6];") == E_DUP_NAME && AT_PROGRAM);                 /* was E_USE_BEFORE_DECL */
    CHECK(CL("Общий: x:=1;") == E_DUP_NAME && AT_PROGRAM);                      /* was M_LABEL_AS_DATA in Имена.eps */
    CHECK(CL("Действие: x:=1;") == E_DUP_NAME && AT_PROGRAM);                   /* was reported in Имена.eps */
    CHECK(CL("замкнутая процедура Действие; начало конец;") == E_DUP_NAME && AT_PROGRAM);
    CHECK(CL("список Запись[4×9];") == E_DUP_NAME && AT_PROGRAM);
    CHECK(CL("Запись: x:=1;") == E_DUP_NAME && AT_PROGRAM);
    CHECK(CL("Общий:=5; Действие; x:=Общий;") == E_OK);                         /* sharing a scalar is fine */
    CHECK(CL("открытая процедура Общий; начало конец;") == E_DUP_NAME && AT_PROGRAM);   /* was E_KIND in Имена.eps */
    #undef AT_PROGRAM
    #undef CL
}
TEST(single_file_errors_unchanged) {
    CHECK(t_err("начало x:=1; слово x[3]; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_USE_BEFORE_DECL);
    CHECK(t_err("начало М: x:=1; y:=М; стоп конец*", "ФЭСМ", STAGE_SEMA) == M_LABEL_AS_DATA);
}
TEST(clashes_with_formals) {
    CHECK(t_err("нужно Форм;\nначало\nФ: x:=1;\nстоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);
    CHECK(t_loc().file == 0 && t_loc().line == 3 && strstr(t_msg(), "Форм.eps"));          /* was E_KIND in Форм.eps */
    CHECK(t_err("нужно Форм;\nначало\nФ: x:=1;\nстоп конец*", "М220", STAGE_SEMA) == E_DUP_NAME && t_loc().file == 0);
    CHECK(t_err("нужно Форм;\nначало\nзамкнутая процедура Q(Метка); начало конец;\nстоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);
    CHECK(t_loc().file == 0 && t_loc().line == 3 && strstr(t_msg(), "Форм.eps"));          /* was E_KIND */
}
TEST(clash_in_the_file_loaded_later) {
    CHECK(t_err("нужно Верх; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);  /* Верх is file 1, Низ file 2 */
    CHECK(t_loc().file == 1 && strstr(t_msg(), "Низ.eps"));
    CHECK(t_err("нужно Сосед1, Сосед2; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);
    CHECK(t_loc().file == 2 && strstr(t_msg(), "Сосед1.eps"));
    CHECK(t_err("нужно Сосед2, Сосед1; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);
    CHECK(t_loc().file == 2 && strstr(t_msg(), "Сосед2.eps"));
}
TEST(clash_cites_the_expansion_call) {
    CHECK(t_err("нужно Объявляет;\nначало\nОб: x:=1;\nОбъяви;\nстоп конец*", "ФЭСМ", STAGE_SEMA) == E_DUP_NAME);
    CHECK(t_loc().file == 0 && t_loc().line == 3 && strstr(t_msg(), "expansion of 'Объяви' called at test.eps:4:1"));
}
static const char *dirs[] = { "tests/lib/c", "lib" };
TEST(paths_in_messages_escaped) {
    const char *odd[] = { "d\xff" "12x" };
    t_libs(odd, 1);
    CHECK(t_err("нужно Нет; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN && strstr(t_msg(), "in d\\xFF12x"));
    t_libs(dirs, 2);
}

TEST(each_file_has_its_own_spelling) {
    CHECK(t_run("нужно Англ; начало Дай; стоп конец*", "дал", v) == E_OK && v[0] == 5 && t_warn() == E_OK);
    CHECK(t_err("нужно Смесь; начало x := 1 конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
    CHECK(t_warn() == W_MIXED_KEYWORDS && t_warn_loc().file != 0 && t_warn_loc().line == 2 && t_warn_loc().col == 19);
}
TEST(cyrillic_extension) {
    CHECK(t_run("нужно Кир-2; начало ДайКир; стоп конец*", "кир", v) == E_OK && v[0] == 7);
    CHECK(t_err("нужно Чужая; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_LIBRARY);   /* its entry names another file */
}
TEST(data_words_in_a_needed_file) {
    CHECK(t_run("нужно Табл; начало ьтабл := 1; x := Табл; ДайЛичное; y := ьтабл; стоп конец*", "x,личное,y", v) == E_OK);
    CHECK(v[0] == 5 && v[1] == 6 && v[2] == 1);                      /* the library's ьтабл is its own data word */
    CHECK(t_run("нужно Табл; начало x := 1; стоп конец*", "x", v) == E_OK && v[0] == 1);   /* a public table the program does not read */
}
TEST(built_in_feature_with_a_file) {                 /* docs/program-header.md, "A feature in two parts" */
    const char *d[] = { "tests/lib/d", "tests/lib/c" };
    t_libs(d, 2);
    CHECK(t_run("нужно строки; начало ДлинаТекста(\"два\"); стоп конец*", "длина", v) == E_OK && v[0] == 3);
    CHECK(t_run("нужно строки-1; начало ДлинаТекста(\"я\"); стоп конец*", "длина", v) == E_OK && v[0] == 1);
    CHECK(t_err("нужно строки-2; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_FEATURE_UNKNOWN);
    /* another file's need loads the file too, but the strings stay with the file that asked */
    CHECK(t_err("нужно Строчная; начало ДлинаТекста(0); стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);
    CHECK(t_err("нужно Строчная; начало x:=\"а\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_BAD_CHAR);
    t_libs(dirs, 2);
    CHECK(t_err("нужно строки; начало x:=\"два\"; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_OK);        /* lib/строки.eps: a header only */
    t_libs(dirs, 1);
    CHECK(t_err("нужно строки; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_LIBRARY);              /* a built-in feature must have its file */
    CHECK(strstr(t_msg(), "built in") && strstr(t_msg(), "tests/lib/c"));
    const char *bad[] = { "tests/lib/e" };
    t_libs(bad, 1);
    CHECK(t_err("нужно строки; начало стоп конец*", "ФЭСМ", STAGE_SEMA) == E_LIBRARY && t_loc().file != 0);   /* no описание */
    t_libs(dirs, 2);
}
int main(void) {
    t_libs(dirs, 2);
    RUN(procedures_and_order);
    RUN(versions);
    RUN(failures);
    RUN(spaced_names_in_a_needed_file);
    RUN(each_file_has_its_own_spelling);
    RUN(cyrillic_extension);
    RUN(data_words_in_a_needed_file);
    RUN(data_labels_between_files);
    RUN(stop_in_a_needed_file);
    RUN(error_in_program_keeps_its_line);
    RUN(strings_per_file);
    RUN(private_names);
    RUN(private_names_shown_as_written);
    RUN(strict_keeps_the_prohibition);
    RUN(strict_rejects_private_code_names);
    RUN(private_open_procedure);
    RUN(private_names_beyond_significant_prefix);
    RUN(language_version_in_message);
    RUN(clashes_are_reported_in_the_needing_file);
    RUN(single_file_errors_unchanged);
    RUN(paths_in_messages_escaped);
    RUN(clashes_with_formals);
    RUN(clash_in_the_file_loaded_later);
    RUN(clash_cites_the_expansion_call);
    RUN(built_in_feature_with_a_file);
    return t_summary();
}
