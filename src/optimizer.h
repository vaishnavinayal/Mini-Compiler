/*
 * optimizer.h — Basic Optimization Header
 * Mini Compiler Project
 * Member 4: Code Generation & Optimization
 */

#ifndef OPTIMIZER_H
#define OPTIMIZER_H

/* Run all optimisation passes on the TAC instruction list.
   Modifies the list in-place (marks dead/folded instrs as OP_NOP). */
void opt_run (void);

/* Individual passes (exported so main can call them individually) */
void opt_constant_folding    (void);
void opt_dead_code_elim      (void);

#endif /* OPTIMIZER_H */
