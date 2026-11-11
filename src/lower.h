#ifndef EPSILON_LOWER_H
#define EPSILON_LOWER_H

#include "util.h"
#include "diag.h"
#include "profile.h"
#include "ast.h"
#include "sema.h"
#include "ir.h"

/* Lowers a checked program. A check-only profile fails with P_NO_BACKEND and a
   raw machine command with P_MACHINE_COMMAND through diag_fail; the checked
   input is otherwise assumed valid. */
IrProgram *lower(Arena *, Diag *, const Profile *, const Program *, const Sema *);

#endif
