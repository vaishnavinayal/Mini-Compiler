/*
 * codegen.c — Three-Address Code (TAC) Generation (backward-compat shim)
 * Mini Compiler Project
 * Member 4: Code Generation & Optimization
 *
 * The actual implementation was moved to intermediate_code.c.
 * This file is now empty except for the include so that any build
 * system that still lists codegen.c compiles without errors.
 *
 * Canonical source: src/intermediate_code.c
 */

/*
 * NOTE: intermediate_code.c already provides all the symbols.
 * This file intentionally contains no code — it is a placeholder
 * kept so that the Makefile's codegen.o rule still succeeds even
 * if someone forgets to update it.
 *
 * If you want to add codegen-specific helpers (e.g. machine-code backend),
 * do so here and include "intermediate_code.h".
 */
