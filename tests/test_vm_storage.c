#include "test.h"
#include "helpers.h"
#include "vm.h"

#define P(body) "начало " body " конец*"
#define RS(body) "нужно строки; начало " body " конец*"

static uint64_t v[8];
TEST(word_syllables) {                                             /* KR72 p. 12 */
    CHECK(t_run(P("слово A[3:6:13:20]; A:=0; A[4]:=1; x:=A; A[1]:=5; y:=A; z:=A[1]; i:=4; w:=A[i]; стоп"), "x,y,z,w", v) == E_OK);
    CHECK_U64(v[0], 8); CHECK_U64(v[1], 21990232555528); CHECK(v[2] == 5 && v[3] == 1);
}
TEST(syllable_overflow_is_not_truncation) {                        /* KR72 p. 20 */
    CHECK(t_run(P("слово A[3:6:13:2]; A:=0; A[4]:=6; стоп"), "", v) == R_WIDTH_OVERFLOW);
    CHECK(t_run(P("слово A[3:6]; A:=0; i:=3; x:=A[i]; стоп"), "", v) == R_SYLLABLE_INDEX);
}
TEST(vector_packing) {                                            /* 9-bit elements: 5 per word; Ф reads raw cells */
    CHECK(t_run(P("список T[100×9]; список Ф[0×45]; T[1]:=511; T[6]:=1; Ф:=T; a:=Ф[1]; b:=Ф[2]; c:=T[1]; стоп"), "a,b,c", v) == E_OK);
    CHECK_U64(v[0], 35115652612096); CHECK_U64(v[1], 68719476736); CHECK_U64(v[2], 511);
}
TEST(addresses) {                                               /* KR72 p. 17; static cells A=1 u=2 h=3 w=4 p=5 q=6 */
    CHECK(t_run(P("список A[8×7]; u:=↑A; h:=A; w:=↑A[1]; p:=↑A[6]; q:=↑A[7]; стоп"), "u,h,w,p,q", v) == E_OK);
    CHECK(v[0] == 1 && v[1] == 7 && v[2] == 7 && v[3] == 7 && v[4] == 8);
}
TEST(redeclaration_allocates_fresh) {                           /* KR72 p. 41 */
    CHECK(t_run(P("i:=0; М: список A[4×9]; i:=i+1; i=1? да К; на Д; К: p:=A; на М; Д: q:=A; стоп"), "p,q", v) == E_OK);
    CHECK(v[0] == 5 && v[1] == 6);
}
TEST(fictitious_header_aliases) {                               /* KR72 pp. 29–30 */
    CHECK(t_run(P("список A[4×7]; список Ф[0×7]; Ф:=A; A[2]:=9; x:=Ф[2]; Ф[3]:=4; y:=A[3]; стоп"), "x,y", v) == E_OK);
    CHECK(v[0] == 9 && v[1] == 4);
}
TEST(word_vectors) {
    CHECK(t_run(P("список слов L[3×5:40]; L[2]:=0; L[2,1]:=31; L[2,2]:=7; x:=L[2]; y:=L[2,1]; стоп"), "x,y", v) == E_OK);
    CHECK_U64(v[0], 34084860461063); CHECK_U64(v[1], 31);       /* 31·2^40 + 7 */
}
TEST(storage_failures) {
    CHECK(t_run(P("список A[4×9]; x:=A[1]; стоп"), "", v) == R_UNINIT);
    CHECK(t_run(P("список A[4×9]; i:=0; A[i]:=1; стоп"), "", v) == R_INDEX_ZERO);
    CHECK(t_run(P("список A[4×9]; A[1000]:=1; стоп"), "", v) == R_BAD_ADDRESS);
    CHECK(t_run(P("список A[0×7]; x:=A[1]; стоп"), "", v) == R_BAD_ADDRESS);
    CHECK(t_run(P("список A[4×9]; i:=1; j:=2; A[i-j]:=1; стоп"), "", v) == R_NEGATIVE);
    CHECK(t_run_with(P("список A[1000×45]; стоп"), (VmOpts){ .memory_words = 64, .max_call_depth = 1024 }, "", v) == R_OUT_OF_MEMORY);
}
TEST(definedness_per_bit) {                                     /* LS §6.1 */
    CHECK(t_run(P("список A[10×9]; A[1]:=1; x:=A[2]; стоп"), "", v) == R_UNINIT);
    CHECK(t_run(P("слово W[3:6]; W[1]:=1; x:=W[2]; стоп"), "", v) == R_UNINIT);
    CHECK(t_run(P("слово W[3:6]; W[1]:=1; W[2]:=2; x:=W[2]; стоп"), "x", v) == E_OK);
    CHECK_U64(v[0], 2);
}
TEST(failure_location) {
    CHECK(t_run("начало\n x:=1;\n y:=x-5;\n стоп\nконец*", "", v) == R_NEGATIVE);
    CHECK(t_loc().line == 3);
}
TEST(strings_in_memory) {
    CHECK(t_run(RS("список S[0×45]; S:=\"да\"; n:=S[1]; c:=S[2]; d:=S[3]; стоп"), "n,c,d", v) == E_OK);
    CHECK(v[0] == 2 && v[1] == 1076 && v[2] == 1072);
    CHECK(t_run(RS("список S[0×45]; S:=\"\"; n:=S[1]; стоп"), "n", v) == E_OK && v[0] == 0);
    CHECK(t_run(RS("список S[0×45]; S:=\"да\"; S[2]:=33; c:=S[2]; стоп"), "c", v) == E_OK && v[0] == 33);   /* writable */
}
TEST(strings_are_separate) {
    CHECK(t_run(RS("a:=\"я\"; b:=\"я\"; r:=0; a=b? да М; r:=1; М: d:=b-a; стоп"), "r,d", v) == E_OK);
    CHECK(v[0] == 1 && v[1] == 2);
    CHECK(t_run(RS("открытая процедура м(т, к); начало к:=т конец; м(\"я\", a); м(\"я\", b); d:=b-a; стоп"), "d", v) == E_OK);
    CHECK(v[0] == 2);
    CHECK(t_run(RS("a:=\"я\"; b:=\"я\"+1; d:=b-a; стоп"), "d", v) == E_OK && v[0] == 3);
}
TEST(strings_then_heap) {
    CHECK(t_run(RS("t:=\"абв\"; список L[2×45]; L[1]:=7; h:=L; d:=h-t; стоп"), "d", v) == E_OK);
    CHECK(v[0] == 4);                                              /* the vector starts right after the 4-cell text */
    VmOpts o = VM_DEFAULTS; o.memory_words = 2;
    CHECK(t_run_with(RS("t:=\"абв\"; стоп"), o, "", v) == R_OUT_OF_MEMORY);
}

TEST(data_label_as_subscript) {                                 /* [SYS72] p. 70: ТХ[R13] */
    CHECK(t_run("начало на M; T:(2); M: список A[4×9]; A[2]:=5; A[3]:=6; x:=A[T]; y:=A[T+1]; стоп конец*", "x,y", v) == E_OK
          && v[0] == 5 && v[1] == 6);
}
TEST(data_words) {                                              /* docs/fesm.md, "Data words" */
    CHECK(t_run(P("на M; T:(055,0450,4405,6057); (7); M: x:=T; a:=↑T; стоп"), "x,a", v) == E_OK
          && v[0] == (055ULL << 36 | 0450ULL << 24 | 04405ULL << 12 | 06057ULL));
    /* a vector over a block: 9-bit elements, five to a word, from the high end (PR74 p. 426) */
    CHECK(t_run(P("на M; T:(210026222141120); (121025034036117); M: список О[1×9]; О:=↑T; a:=О[1]; b:=О[5]; c:=О[6]; стоп"), "a,b,c", v) == E_OK
          && v[0] == 0210 && v[1] == 0120 && v[2] == 0121);
    /* writable, through the label and through a vector */
    CHECK(t_run(P("на M; T:(7); M: T:=T+1; список О[1×45]; О:=↑T; О[1]:=О[1]+1; x:=T; стоп"), "x", v) == E_OK && v[0] == 9);
    /* two blocks are consecutive cells in source order */
    CHECK(t_run(P("на M; T:(1); M: на N; U:(2); N: a:=↑T; b:=↑U; x:=U; стоп"), "a,b,x", v) == E_OK && v[1] == v[0] + 1 && v[2] == 2);
    /* texts first, then data words */
    CHECK(t_run(RS("на M; T:(1); M: s:=\"аб\"; a:=↑T; стоп"), "s,a", v) == E_OK && v[1] == v[0] + 3);
    /* a data word as a vector length and as a command's input */
    CHECK(t_run(P("на M; T:(3); M: список A[T×45]; A[3]:=4; x:=A[3]; стоп"), "x", v) == E_OK && v[0] == 4);
    /* executing data */
    CHECK(t_run(P("T:(7); x:=T; стоп"), "", v) == R_DATA_EXECUTED);
    CHECK(t_run(P("x:=T; T:(7)"), "", v) == R_DATA_EXECUTED);                       /* not R_FELL_OFF_END */
    /* inside a closed procedure */
    CHECK(t_run(P("замкнутая процедура П; начало на M; T:(5); M: x:=T конец; П; стоп"), "x", v) == E_OK && v[0] == 5);
    /* the data area must fit in memory */
    VmOpts o = VM_DEFAULTS; o.memory_words = 2;
    CHECK(t_run_with(P("на M; T:(1); (2); (3); M: x:=T; стоп"), o, "", v) == R_OUT_OF_MEMORY);
}
int main(void) {
    RUN(word_syllables);
    RUN(syllable_overflow_is_not_truncation);
    RUN(vector_packing);
    RUN(addresses);
    RUN(redeclaration_allocates_fresh);
    RUN(fictitious_header_aliases);
    RUN(word_vectors);
    RUN(data_label_as_subscript);
    RUN(data_words);
    RUN(storage_failures);
    RUN(definedness_per_bit);
    RUN(failure_location);
    RUN(strings_in_memory);
    RUN(strings_are_separate);
    RUN(strings_then_heap);
    return t_summary();
}
