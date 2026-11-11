#ifndef EPSILON_TEST_HELPERS_H
#define EPSILON_TEST_HELPERS_H

#include <stdbool.h>

#include "diag.h"
#include "translate.h"

/* Every helper translates under the named profile, non-strict unless stated,
   and keeps its Diag for t_loc / t_msg. */
ErrCode     t_err(const char *src, const char *profile, Stage upto);
const char *t_kinds(const char *src, bool strict);   /* "BEGIN NAME ASSIGN …" without EOF, or err_name on failure */
const char *t_expanded(const char *src);             /* token texts joined by one space (QUOTED shown with quotes), or err_name */
Program    *t_parse(const char *src);                /* portable-45; NULL on failure */
SrcLoc      t_loc(void);                             /* location of the last failure */
const char *t_msg(void);                             /* message of the last failure */

#endif
