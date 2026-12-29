/*
 * semantic.c — Semantic Analysis Implementation
 * Mini Compiler Project
 * Member 3: Symbol Table & Semantic Analysis
 *
 * Checks performed during parsing:
 *   1. Variable declared before use
 *   2. Redeclaration in the same scope (warning)
 *   3. Type compatibility in assignments (warning)
 *   4. Type compatibility in binary expressions (warning)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "semantic.h"
#include "symbol_table.h"

int sem_errors   = 0;
int sem_warnings = 0;

static int current_scope = 0;

/* ── Internal: is this string a compiler-generated name? ─────── */
/*   Temps:  t0, t1, t2 …   Labels: L0, L1, L2 …
     Numeric literals start with digit; char literals start with '  */
static int is_synthetic(const char *name) {
    if (!name || !name[0]) return 1;
    /* char literal  */
    if (name[0] == '\'') return 1;
    /* numeric literal */
    if (isdigit((unsigned char)name[0])) return 1;
    /* negative numeric literal */
    if (name[0] == '-' && isdigit((unsigned char)name[1])) return 1;
    /* compiler temp  tN */
    if (name[0] == 't' && isdigit((unsigned char)name[1])) return 1;
    /* compiler label LN */
    if (name[0] == 'L' && isdigit((unsigned char)name[1])) return 1;
    return 0;
}

/* ── Record a declaration ─────────────────────────────────────── */
void sem_declare(const char *name, DataType type) {
    SymbolEntry *e = sym_insert(name, type, current_scope);
    if (e) e->is_initialized = 1;
}

/* ── Check a variable use, return its type ────────────────────── */
DataType sem_use(const char *name) {
    if (is_synthetic(name))
        return TYPE_UNKNOWN;   /* not a real identifier — skip */

    SymbolEntry *e = sym_lookup(name);
    if (!e) {
        fprintf(stderr,
            "Semantic Error: variable '%s' used without declaration.\n",
            name);
        sem_errors++;
        return TYPE_UNKNOWN;
    }
    return e->type;
}

/* ── Assignment type-compatibility check ─────────────────────── */
DataType sem_check_assign(DataType lhs, DataType rhs, const char *var) {
    if (lhs == TYPE_UNKNOWN || rhs == TYPE_UNKNOWN)
        return lhs;   /* already reported elsewhere */

    if (lhs == TYPE_INT && rhs == TYPE_FLOAT) {
        fprintf(stderr,
            "Semantic Warning: implicit float→int truncation for '%s'.\n",
            var);
        sem_warnings++;
    } else if (lhs != rhs) {
        fprintf(stderr,
            "Semantic Warning: type mismatch in assignment to '%s' "
            "(%s ← %s).\n",
            var, type_to_str(lhs), type_to_str(rhs));
        sem_warnings++;
    }
    return lhs;
}

/* ── Binary-op type-compatibility check ──────────────────────── */
DataType sem_check_binop(DataType left, DataType right, const char *op) {
    if (left == TYPE_UNKNOWN || right == TYPE_UNKNOWN)
        return TYPE_UNKNOWN;

    if (left == TYPE_CHAR || right == TYPE_CHAR) {
        fprintf(stderr,
            "Semantic Warning: char operand in arithmetic/relational "
            "expression (op: '%s').\n", op);
        sem_warnings++;
    }
    /* float dominates int */
    return (left == TYPE_FLOAT || right == TYPE_FLOAT)
               ? TYPE_FLOAT : TYPE_INT;
}

/* ── Scope management ─────────────────────────────────────────── */
void sem_enter_scope(void) { current_scope++; }
void sem_exit_scope (void) { if (current_scope > 0) current_scope--; }
