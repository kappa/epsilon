#ifndef EPSILON_TEST_HELPERS_H
#define EPSILON_TEST_HELPERS_H

#include <stdbool.h>

#include "diag.h"
#include "translate.h"
#include "vm.h"

/* Every helper translates with the named machine as a command-line selection,
   non-strict unless stated, and keeps its Diag for t_loc / t_msg. */
ErrCode     t_err(const char *src, const char *machine, Stage upto);
ErrCode     t_err_strict(const char *src, Stage upto);     /* t_err for ФЭСМ, strict */
const Selection *t_sel(const char *machine);         /* static; valid until the next call; NULL: no machine */
void        t_libs(const char **dirs, size_t n);     /* library directories of every later t_sel; default lib/ */
const char *t_kinds(const char *src, bool strict);   /* "BEGIN NAME ASSIGN …" without EOF, or err_name on failure */
const char *t_expanded(const char *src);             /* token texts joined by one space (QUOTED shown with quotes), or err_name */
Program    *t_parse(const char *src);                /* ФЭСМ; NULL on failure */
const Sema *t_sema(const char *src);                 /* ФЭСМ, checked; NULL on failure */
/* Translates and runs under ФЭСМ. names: comma-separated storage names
   ("" = none); vals[i] is filled via vm_peek after the run, UINT64_MAX if
   undefined. Returns the translation code if translation fails, else vm_run's. */
ErrCode     t_run(const char *src, const char *names, uint64_t *vals);          /* VM_DEFAULTS */
ErrCode     t_run_with(const char *src, VmOpts, const char *names, uint64_t *vals);
/* As t_run, with the printer's output, as far as the run got, copied to out
   (at most n - 1 bytes, NUL-terminated). */
ErrCode     t_run_out(const char *src, const char *names, uint64_t *vals, char *out, size_t n);
ErrCode     t_warn(void);                            /* code of the last warning of the last translation, E_OK if none */
SrcLoc      t_warn_loc(void);
int         t_warns(void);                           /* how many warnings the last translation gave */
/* As t_run_out, with the n_in bytes at input as the program's standard input. */
ErrCode     t_run_io(const char *src, const char *input, size_t n_in,
                     const char *names, uint64_t *vals, char *out, size_t n);
ErrCode     t_run_io_with(const char *src, VmOpts o, const char *input, size_t n_in,
                          const char *names, uint64_t *vals, char *out, size_t n);
SrcLoc      t_loc(void);                             /* location of the last failure */
const char *t_msg(void);                             /* message of the last failure */

#endif
