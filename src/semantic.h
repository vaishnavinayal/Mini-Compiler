/*
 * semantic.h — Semantic Analysis Header
 * Mini Compiler Project
 * Member 3: Symbol Table & Semantic Analysis
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "symbol_table.h"

/* Semantic error / warning counter (readable by main) */
extern int sem_errors;
extern int sem_warnings;

/* Called during parsing to record declarations */
void sem_declare (const char *name, DataType type);

/* Called on every variable use — checks declared & returns type */
DataType sem_use (const char *name);

/* Type compatibility check for assignments / expressions */
DataType sem_check_assign   (DataType lhs, DataType rhs, const char *var);
DataType sem_check_binop    (DataType left, DataType right, const char *op);

/* Scope management */
void sem_enter_scope (void);
void sem_exit_scope  (void);

#endif /* SEMANTIC_H */
