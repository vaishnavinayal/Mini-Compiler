/*
 * codegen.h — Three-Address Code (TAC) Generation Header
 * Mini Compiler Project
 * Member 4: Code Generation & Optimization
 *
 * This header is kept for backward compatibility.
 * The true implementation lives in intermediate_code.h / intermediate_code.c.
 *
 * All symbols (TACOp, TACInstr, cg_*) are provided via aliasing in
 * intermediate_code.h.  Simply include this file as before — nothing breaks.
 */

#ifndef CODEGEN_H
#define CODEGEN_H

/* Delegate everything to the canonical IR header */
#include "intermediate_code.h"

#endif /* CODEGEN_H */
