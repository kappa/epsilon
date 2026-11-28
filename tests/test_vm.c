#include "test.h"
#include "helpers.h"
#include "vm.h"

#define P(body) "начало " body " конец*"

static uint64_t v[8];
TEST(example_7_12) {
    CHECK(t_run("начало i:=0; s:=0; М1: i:=i+1; s:=s+i; i<10? да М1; стоп конец*", "s,i", v) == E_OK);
    CHECK_U64(v[0], 55); CHECK_U64(v[1], 10);
}
TEST(arithmetic) {
    CHECK(t_run(P("a:=7/2; b:=12&10; c:=12∨10; d:=12⊕10; e:=9-9; стоп"), "a,b,c,d,e", v) == E_OK);
    CHECK(v[0] == 3 && v[1] == 8 && v[2] == 14 && v[3] == 6 && v[4] == 0);
    CHECK(t_run(P("x:=68719476735; y:=x+1; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=68719476736; y:=x+0; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=262144; y:=x×x; стоп"), "", v) == R_ARITH_RANGE);
    CHECK(t_run(P("x:=3; y:=x-5; стоп"), "", v) == R_NEGATIVE);
    CHECK(t_run(P("z:=0; y:=5/z; стоп"), "", v) == R_DIV_ZERO);
}
TEST(shifts) {
    CHECK(t_run(P("x:=1; a:=x←44; b:=x←45; c:=a→44; d:=x→1; стоп"), "a,b,c,d", v) == E_OK);
    CHECK_U64(v[0], 17592186044416); CHECK(v[1] == 0 && v[2] == 1 && v[3] == 0);
}
TEST(comparisons) {
    CHECK(t_run(P("x:=5; r:=0; x≥5? да А; стоп; А: r:=1; x≠5? да Б; x≤4? да Б; x>5? да Б; x=5? да В; стоп;"
                  " Б: r:=9; стоп; В: r:=2; стоп"), "r", v) == E_OK);
    CHECK_U64(v[0], 2);
}
#define IN(code, val) "код 'к'=" code "; x:=" val "; r:=0; x∈'к'? да Д; стоп; Д: r:=1; стоп"
TEST(membership) {
    CHECK(t_run(P(IN("10**", "9")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("10**", "12")), "r", v) == E_OK && v[0] == 0);
    CHECK(t_run(P(IN("10**", "25")), "r", v) == E_OK && v[0] == 0);       /* bits above the pattern must be zero */
    CHECK(t_run(P(IN("0100:1101", "4")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("0100:1101", "13")), "r", v) == E_OK && v[0] == 1);
    CHECK(t_run(P(IN("0100:1101", "14")), "r", v) == E_OK && v[0] == 0);
}
TEST(closed_calls) {
    CHECK(t_run(P("замкнутая процедура Σ(n); начало s:=0; Ц: s:=s+n; n:=n-1; n>0? да Ц конец; Σ(10); стоп"), "s,n", v) == E_OK);
    CHECK(v[0] == 55 && v[1] == 0);
    CHECK(t_run(P("замкнутая процедура П(a,b); начало конец; a:=1; b:=2; П(b,a); стоп"), "a,b", v) == E_OK);
    CHECK(v[0] == 2 && v[1] == 2);                                        /* a:=b, then b:=a ([SYS72] §1.6.5.3) */
    CHECK(t_run(P("замкнутая процедура Р; начало Р конец; Р; стоп"), "", v) == R_CALL_DEPTH);
    CHECK(t_run(P("на В; замкнутая процедура Р; начало В: x:=1 конец; стоп"), "", v) == R_RETURN_WITHOUT_CALL);
}
TEST(ls_0_4) {                                                    /* [SYS72] §§1.3.7, 1.4.3, 1.6.5.3 */
    CHECK(t_run(P("k:=3; a:=1; a:=a←k; b:=a→k; k:=45; c:=a←k; стоп"), "a,b,c", v) == E_OK && v[0] == 8 && v[1] == 1 && v[2] == 0);
    CHECK(t_run(P("k:=46; a:=1; a:=a←k; стоп"), "a", v) == R_SHIFT_COUNT);
    CHECK(t_run(P("код 's'=10**, 'r'=0010:1010; a:='s'; b:='r'; стоп"), "a,b", v) == E_OK && v[0] == 8 && v[1] == 2);
    CHECK(t_run(P("константа c='7'; код 's'=10**; список Ф[0×45]; Ф:=↑5; a:=Ф[1]; Ф:=↑c; b:=Ф[1]; Ф:=↑'s'; d:=Ф[1]; стоп"),
                "a,b,d", v) == E_OK && v[0] == 5 && v[1] == 7 && v[2] == 8);
    CHECK(t_run(P("a:=↑5; b:=↑5; d:=↑6; стоп"), "a,b,d", v) == E_OK && v[0] == v[1] && v[2] != v[0]);
    /* actuals are assigned to the formals one by one, in order */
    CHECK(t_run(P("замкнутая процедура П(p,q); начало a:=p; b:=q конец; p:=1; q:=2; П(q,p); стоп"), "a,b", v) == E_OK
          && v[0] == 2 && v[1] == 2);
}
TEST(jump_out_of_body_abandons_call) {                          /* LS §7.8 */
    CHECK(t_run(P("замкнутая процедура П; начало на Д конец; i:=0; Ц: П; Д: i:=i+1; i<2000? да Ц; стоп"), "i", v) == E_OK);
    CHECK_U64(v[0], 2000);
    CHECK(t_run(P("замкнутая процедура A; начало замкнутая процедура B; начало на M конец; B; r:=1; M: s:=1 конец; A; стоп"),
                "r,s", v) == E_OK);
    CHECK(v[0] == UINT64_MAX && v[1] == 1);                     /* B's frame is dropped; A returns to the top level */
}
TEST(termination) {
    CHECK(t_run(P("x:=1"), "x", v) == R_FELL_OFF_END);                    /* LS §7.7: no implicit stop */
    CHECK(t_run(P("x:=y+1; стоп"), "", v) == R_UNINIT);
    CHECK(t_run_with(P("М: на М"), (VmOpts){ .memory_words = 1u << 20, .max_steps = 1000, .max_call_depth = 1024 }, "", v) == R_STEP_LIMIT);
}
TEST(printer) {
    char out[64];
    CHECK(t_run_out(P("(1,72,1,a); x:=1076; (1,x,1,b); (1,10,1,c); стоп"), "a,b,c", v, out, sizeof out) == E_OK);
    CHECK_STR(out, "Hд\n");
    CHECK(v[0] == 0 && v[1] == 0 && v[2] == 0);
    CHECK(t_run_out(P("(1,128512,1,r); стоп"), "", v, out, sizeof out) == E_OK);
    CHECK_STR(out, "\xF0\x9F\x98\x80");
    CHECK(t_run_out(P("(1,0,1,r); стоп"), "", v, out, sizeof out) == E_OK);
    CHECK(t_run_out(P("список A[2×9]; (1,65,1,A[2]); r:=A[2]; стоп"), "r", v, out, sizeof out) == E_OK && v[0] == 0);
}
TEST(printer_failures) {
    char out[8];
    CHECK(t_run_out(P("(1,55296,1,r); стоп"), "", v, out, sizeof out) == R_BAD_CHARACTER);
    CHECK(t_run_out(P("(1,57343,1,r); стоп"), "", v, out, sizeof out) == R_BAD_CHARACTER);
    CHECK(t_run_out(P("(1,1114112,1,r); стоп"), "", v, out, sizeof out) == R_BAD_CHARACTER);
    CHECK(t_run_out(P("(1,x,1,r); стоп"), "", v, out, sizeof out) == R_UNINIT);
    CHECK(t_run_out(P("слово W[3:6]; (1,65,1,W[1]); i:=3; (1,65,1,W[i]); стоп"), "", v, out, sizeof out) == R_SYLLABLE_INDEX);
    CHECK(t_run(P("(1,65,1,r); стоп"), "r", v) == E_OK && v[0] == 0);          /* no printer attached */
}
TEST(printer_rejects_wide_value) {
    char out[8];
    CHECK(t_run_out(P("x:=4294967361; (1,x,1,r); стоп"), "", v, out, sizeof out) == R_BAD_CHARACTER);   /* 2^32 + 65 */
    CHECK_STR(out, "");
}
TEST(printer_prints_before_bad_output) {
    char out[8];
    CHECK(t_run_out(P("i:=3; слово W[3:6]; (1,65,1,W[1]); (1,66,1,W[i]); стоп"), "", v, out, sizeof out) == R_SYLLABLE_INDEX);
    CHECK_STR(out, "AB");
}
TEST(run_out_with_no_room) {
    char out[1] = { 'x' };
    CHECK(t_run_out(P("(1,65,1,r); стоп"), "", v, out, 0) == E_OK);
    CHECK(out[0] == 'x');
}
TEST(printer_counts_one_step) {
    VmOpts o = VM_DEFAULTS; o.max_steps = 2;
    CHECK(t_run_with(P("(1,65,1,r); (1,65,1,r); (1,65,1,r); стоп"), o, "", v) == R_STEP_LIMIT);
}
TEST(command_as_jump_target) {
    char out[8];
    CHECK(t_run_out(P("i:=0; М: (1,65,1,r); i:=i+1; i<3? да М; стоп"), "", v, out, sizeof out) == E_OK);
    CHECK_STR(out, "AAA");
}
TEST(command_reads_vector_element) {
    char out[8];
    CHECK(t_run_out(P("список A[2×9]; A[1]:=72; (1,A[1],1,r); стоп"), "", v, out, sizeof out) == E_OK);
    CHECK_STR(out, "H");
}

TEST(english_programs) {
    CHECK(t_run("begin vector a[10*9]; i := 0; k: i := i+1; a[i] := i; i < 10 ? yes k; s := a[7]; stop end*", "s", v) == E_OK && v[0] == 7);
    CHECK(t_run("begin word w[18:3:11]; const c = 101; code 'p' = 1010; w[2] := 5; x := w[2]; stop end*", "x", v) == E_OK && v[0] == 5);
    CHECK(t_run("begin closed procedure P(a); begin r := a + 1 end; open procedure Q(b); begin b := 2 end; P(4); Q(y); goto m; m: stop end*", "r,y", v) == E_OK && v[0] == 5 && v[1] == 2);
    CHECK(t_run("begin vector of words L[4*3:6]; L[2,1] := 3; x := L[2,1]; stop end*", "x", v) == E_OK && v[0] == 3);
    CHECK(t_run("begin vector of words id list[4*3:6]; id list[1,2] := 9; x := idlist[1,2]; stop end*", "x", v) == E_OK && v[0] == 9);
    CHECK(t_run("begin of := 1; words := 2; x := of + words; stop end*", "x", v) == E_OK && v[0] == 3);   /* not reserved */
    CHECK(t_run("begin vector of[4*9]; of[1] := 1; x := of[1]; stop end*", "x", v) == E_OK && v[0] == 1);
    CHECK(t_run("начало список of words[4×9]; ofwords[1] := 2; x := of words[1]; стоп конец*", "x", v) == E_OK && v[0] == 2);   /* only after `vector` */
    CHECK(t_err("начало список of words L[4×3:6]; стоп конец*", "ФЭСМ", STAGE_SEMA) == E_SYNTAX);
    CHECK(t_err_strict("начало список of words[4×9]; стоп конец*", STAGE_SEMA) == E_OK);
    CHECK(t_err_strict("начало замкнутая процедура П(a); we begin here начало r := a конец; П(1); стоп конец*", STAGE_SEMA) == E_OK);
    CHECK(t_run("begin proc := 4; x := proc; stop end*", "x", v) == E_OK && v[0] == 4);
    /* LS §3.6: the free text after a closed-procedure header ends at begin or начало */
    CHECK(t_run("begin closed procedure P(a); adds one to a begin r := a + 1 end; P(1); stop end*", "r", v) == E_OK && v[0] == 2);
    CHECK(t_run("начало замкнутая процедура П(a); a note begin r := a + 1 конец; П(1); стоп конец*", "r", v) == E_OK && v[0] == 2);
    CHECK(t_run("begin closed procedure P(a); прибавляет начало r := a + 1 end; P(1); stop end*", "r", v) == E_OK && v[0] == 2);
}
/* ФЭСМ-4 (2, 0, 0, r), docs/fesm.md: the next character of standard input. */
#define R3 P("(2,0,0,a); (2,0,0,b); (2,0,0,c); стоп")
static VmOpts reader_opts;
#define READS(input, x, y, z) (t_run_io_with(R3, reader_opts, input, sizeof input - 1, "a,b,c", v, out, sizeof out) == E_OK \
                               && v[0] == (x) && v[1] == (y) && v[2] == (z))
enum { END = 1114112, BAD = 1114113, REP = 65533 };
TEST(reader) {
    char out[8];
    reader_opts = VM_DEFAULTS;
    CHECK(READS("AB", 65, 66, END));
    CHECK(READS("", END, END, END));
    CHECK(READS("я\n", 1103, 10, END));
    CHECK(READS("\xF0\x9F\x98\x80", 128512, END, END));
    CHECK(t_run(R3, "a,b,c", v) == E_OK && v[0] == END);         /* no input stream: end of input */
}
TEST(reader_undecodable) {                                        /* one result for each byte that is not part of valid UTF-8 */
    char out[8];
    for (int stops = 0; stops < 2; stops++) {
        uint64_t B = stops ? BAD : REP;                           /* by default the replacement character U+FFFD */
        reader_opts = VM_DEFAULTS;
        reader_opts.undecodable_stops = stops;
        CHECK(READS("\xFF" "A", B, 65, END));
        CHECK(READS("\xD1", B, END, END));                        /* cut short by the end of input */
        CHECK(READS("\xE2\x82", B, B, END));
        CHECK(READS("\xD1" "A", B, 65, END));                     /* cut short by another character */
        CHECK(READS("\xC0\x80", B, B, END));                     /* overlong */
        CHECK(READS("\xED\xA0\x80", B, B, B));                   /* a surrogate */
        CHECK(READS("\xF4\x90\x80\x80", B, B, B));               /* above U+10FFFF */
    }
}
/* ФЭСМ-4 (3, x, 1, r) and (4, 0, 0, r), docs/fesm.md: one byte out, one byte in. */
TEST(bytes) {
    char out[8];
    CHECK(t_run_io(P("(4,0,0,a); (4,0,0,b); (4,0,0,c); (4,0,0,d); стоп"), "\xFF\x00" "A", 3, "a,b,c,d", v, out, sizeof out) == E_OK);
    CHECK(v[0] == 255 && v[1] == 0 && v[2] == 65 && v[3] == 256);            /* 256: the input has ended */
    CHECK(t_run(P("(4,0,0,a); стоп"), "a", v) == E_OK && v[0] == 256);
    CHECK(t_run_out(P("(3,255,1,r); (3,0,1,r); (3,65,1,r); стоп"), "r", v, out, sizeof out) == E_OK && v[0] == 0);
    CHECK(memcmp(out, "\xFF\x00" "A", 3) == 0);
    CHECK(t_run_out(P("(3,256,1,r); стоп"), "", v, out, sizeof out) == R_BAD_BYTE);
    CHECK(t_run_out(P("x:=4294967361; (3,x,1,r); стоп"), "", v, out, sizeof out) == R_BAD_BYTE);
    CHECK(t_run_io(P("(4,0,0,a); (2,0,0,b); (4,0,0,c); стоп"), "A\xD1\x8F" "B", 4, "a,b,c", v, out, sizeof out) == E_OK);
    CHECK(v[0] == 65 && v[1] == 1103 && v[2] == 66);                         /* a character is taken whole */
}
/* ФЭСМ-4, docs/fesm.md, "Channels": the second field of the four commands selects a channel;
   (5, name, mode, r) opens, (6, 0, k, r) closes, (7, n, k, r) moves, (10, 0, k, r) tells; the operation code is written in octal. */
#define F(body) "нужно строки; начало " body " стоп конец*"
#define NAME "\"build/t_channel.bin\""
TEST(channels) {
    char out[16];
    remove("build/t_channel.bin");
    CHECK(t_run(F("(5, " NAME ", 1, k);"), "k", v) == E_OK && v[0] == 0);                    /* nothing to read: not opened */
    CHECK(t_run(F("(5, " NAME ", 2, k); (3, 65, k, r); (1, 1103, k, q); (6, 0, k, c); (6, 0, k, d);"), "k,r,q,c,d", v) == E_OK);
    CHECK(v[0] == 3 && v[1] == 0 && v[2] == 0 && v[3] == 0 && v[4] == 1);                    /* closing twice fails */
    CHECK(t_run(F("(5, " NAME ", 1, k); (4, 0, k, a); (2, 0, k, b); (4, 0, k, e); (10, 0, k, p);"
                  "(7, 1, k, s); (4, 0, k, f); (7, 2, k, s); (4, 0, k, g); (3, 66, k, w);"), "a,b,e,p,f,g,w", v) == E_OK);
    CHECK(v[0] == 65 && v[1] == 1103 && v[2] == 256 && v[3] == 3 && v[4] == 0xD1 && v[5] == 0x8F && v[6] == 1);   /* opened to read */
    CHECK(t_run(F("(5, " NAME ", 3, k); (3, 67, k, r); (6, 0, k, c); (5, " NAME ", 1, k); (7, 3, k, s); (4, 0, k, a); (2, 0, k, b);"),
                "a,b", v) == E_OK && v[0] == 67 && v[1] == 1114112);                          /* appended; then the end */
    CHECK(t_run(F("(5, " NAME ", 3, k); (10, 0, k, p);"), "p", v) == E_OK && v[0] == 4);    /* appending starts at the end, and says so */
    CHECK(t_run(F("(5, " NAME ", 4, k); (4, 0, k, a); (7, 0, k, s); (3, 90, k, r); (7, 0, k, s); (4, 0, k, b); (7, 4, k, s); (10, 0, k, p);"),
                "a,b,p", v) == E_OK && v[0] == 65 && v[1] == 90 && v[2] == 4);                /* both ways, not truncated */
    CHECK(t_run(F("(5, " NAME ", 2, k); (6, 0, k, c); (5, " NAME ", 1, k); (4, 0, k, a);"), "a", v) == E_OK && v[0] == 256);   /* truncated */
    CHECK(t_run(F("(5, " NAME ", 9, k);"), "k", v) == E_OK && v[0] == 0);                    /* no such mode */
    CHECK(t_run(F("список т[3000×45]; т[1]:=2049; и:=1; ц: и:=и+1; т[и]:=1103; и<2049? да ц; т[2050]:=128512; (5, т, 1, k);"),
                "k", v) == E_OK && v[0] == 0);                                                /* 4096 bytes and one character more: too long */
    CHECK(t_run(F("(1, 65, 7, r); (3, 65, 7, q); (2, 0, 7, a); (4, 0, 7, b); (6, 0, 7, c); (7, 0, 7, s); (10, 0, 7, p);"),
                "r,q,a,b,c,s,p", v) == E_OK);                                                 /* a channel that is not open */
    CHECK(v[0] == 1 && v[1] == 1 && v[2] == 1114114 && v[3] == 257 && v[4] == 1 && v[5] == 1 && v[6] == 35184372088831);
    CHECK(t_run(F("(6, 0, 0, c); (6, 0, 1, d); (6, 0, 2, e);"), "c,d,e", v) == E_OK && v[0] == 1 && v[1] == 1 && v[2] == 1);   /* the standard ones stay */
    CHECK(t_run_io(F("(2, 0, 1, a); (4, 0, 2, b); (1, 65, 0, r); (3, 65, 0, q);"), "Z", 1, "a,b,r,q", v, out, sizeof out) == E_OK);
    CHECK(v[0] == 1114114 && v[1] == 257 && v[2] == 1 && v[3] == 1);                          /* each has one direction */
    CHECK(t_run_out(F("k:=1; (1, 65, k, r); (3, 66, 1, r);"), "r", v, out, sizeof out) == E_OK && v[0] == 0);
    CHECK_STR(out, "AB");
    remove("build/t_channel.bin");
}
TEST(reader_across_buffers) {
    static char big[70000]; char out[8];
    for (size_t i = 0; i < sizeof big; i += 2) memcpy(big + i, "я", 2);
    CHECK(t_run_io(P("n:=0; bad:=0; М: (2,0,0,c); c=1114112? да К; c≠1103? да Б; n:=n+1; на М; Б: bad:=bad+1; на М; К: стоп"),
                   big, sizeof big, "n,bad", v, out, sizeof out) == E_OK && v[0] == 35000 && v[1] == 0);
}
TEST(reader_prompt) {                                             /* the printer transmits before the reader waits */
    char out[8];
    CHECK(t_run_io(P("(1,63,1,r); (2,0,0,c); (1,c,1,r); (1,10,1,r); стоп"), "Q", 1, "c", v, out, sizeof out) == E_OK);
    CHECK_STR(out, "?Q\n");
}
int main(void) {
    RUN(example_7_12);
    RUN(arithmetic);
    RUN(shifts);
    RUN(comparisons);
    RUN(membership);
    RUN(closed_calls);
    RUN(ls_0_4);
    RUN(jump_out_of_body_abandons_call);
    RUN(termination);
    RUN(printer);
    RUN(printer_failures);
    RUN(printer_rejects_wide_value);
    RUN(printer_prints_before_bad_output);
    RUN(run_out_with_no_room);
    RUN(printer_counts_one_step);
    RUN(command_as_jump_target);
    RUN(reader);
    RUN(reader_undecodable);
    RUN(bytes);
    RUN(channels);
    RUN(reader_across_buffers);
    RUN(reader_prompt);
    RUN(english_programs);
    RUN(command_reads_vector_element);
    return t_summary();
}
