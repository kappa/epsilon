#include "test.h"
#include "helpers.h"
#include "vm.h"

#define P(body) "начало " body " конец*"

static uint64_t v[8];
TEST(word_fields) {                                             /* KR72 p. 12 */
    CHECK(t_run(P("слово A[3:6:13:20]; A:=0; A[4]:=1; x:=A; A[1]:=5; y:=A; z:=A[1]; i:=4; w:=A[i]; стоп"), "x,y,z,w", v) == E_OK);
    CHECK_U64(v[0], 8); CHECK_U64(v[1], 21990232555528); CHECK(v[2] == 5 && v[3] == 1);
}
TEST(field_overflow_is_not_truncation) {                        /* KR72 p. 20 */
    CHECK(t_run(P("слово A[3:6:13:2]; A:=0; A[4]:=6; стоп"), "", v) == R_FIELD_OVERFLOW);
    CHECK(t_run(P("слово A[3:6]; A:=0; i:=3; x:=A[i]; стоп"), "", v) == R_FIELD_INDEX);
}
TEST(list_packing) {                                            /* 9-bit elements: 5 per word; Ф reads raw cells */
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
TEST(word_lists) {
    CHECK(t_run(P("список слов L[3×5:40]; L[2]:=0; L[2,1]:=31; L[2,2]:=7; x:=L[2]; y:=L[2,1]; стоп"), "x,y", v) == E_OK);
    CHECK_U64(v[0], 34084860461063); CHECK_U64(v[1], 31);       /* 31·2^40 + 7 */
}
TEST(storage_failures) {
    CHECK(t_run(P("список A[4×9]; x:=A[1]; стоп"), "", v) == R_UNINIT);
    CHECK(t_run(P("список A[4×9]; i:=0; A[i]:=1; стоп"), "", v) == R_INDEX_ZERO);
    CHECK(t_run(P("список A[4×9]; A[1000]:=1; стоп"), "", v) == R_BAD_ADDRESS);
    CHECK(t_run(P("список A[0×7]; x:=A[1]; стоп"), "", v) == R_BAD_ADDRESS);
    CHECK(t_run(P("список A[4×9]; i:=1; j:=2; A[i−j]:=1; стоп"), "", v) == R_NEGATIVE);
    CHECK(t_run_with(P("список A[1000×45]; стоп"), (VmOpts){ 64, 0, 1024 }, "", v) == R_OUT_OF_MEMORY);
}
/* A list larger than the host address space but within --memory: the host
   allocation fails and is reported, not aborted. ASan must return NULL
   (it still prints one "failed to allocate" warning). */
const char *__asan_default_options(void);
const char *__asan_default_options(void) { return "allocator_may_return_null=1"; }
TEST(host_allocation_failure) {
    CHECK(t_run_with(P("список A[30000000000000×45]; стоп"), (VmOpts){ (uint64_t)1 << 50, 0, 1024 }, "", v)
          == R_OUT_OF_MEMORY);
}
TEST(failure_location) {
    CHECK(t_run("начало\n x:=1;\n y:=x−5;\n стоп\nконец*", "", v) == R_NEGATIVE);
    CHECK(t_loc().line == 3);
}

int main(void) {
    RUN(word_fields);
    RUN(field_overflow_is_not_truncation);
    RUN(list_packing);
    RUN(addresses);
    RUN(redeclaration_allocates_fresh);
    RUN(fictitious_header_aliases);
    RUN(word_lists);
    RUN(storage_failures);
    RUN(host_allocation_failure);
    RUN(failure_location);
    return t_summary();
}
