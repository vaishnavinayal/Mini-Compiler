/*
 * optimizer.c — Basic Optimization Passes
 * Mini Compiler Project
 * Member 4: Code Generation & Optimization
 *
 * Pass 1: Constant Folding
 *   Replaces expressions with constant operands by a computed constant.
 *   e.g.  t0 = 3 + 4  →  t0 = 7
 *
 * Pass 2: Dead Code Elimination
 *   Removes assignments to temporaries that are never used afterwards.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "optimizer.h"
#include "codegen.h"

/* ── Utility: is a string a numeric literal? ─────────────────── */
static int is_number(const char *s) {
    if (!s || !*s) return 0;
    const char *p = s;
    if (*p == '-') p++;            /* optional leading minus */
    int dot = 0, digit = 0;
    while (*p) {
        if (*p == '.') { if (dot++) return 0; }
        else if (isdigit((unsigned char)*p)) digit = 1;
        else return 0;
        p++;
    }
    return digit;
}

/* ── Pass 1: Constant Folding ────────────────────────────────── */
void opt_constant_folding(void) {
    int folded = 0;
    for (int i = 0; i < cg_count(); i++) {
        TACInstr *ins = cg_get(i);
        if (!ins || ins->op == OP_NOP) continue;

        /* Only arithmetic / comparison ops with two operands */
        if (ins->op < OP_ADD || ins->op > OP_NE) continue;
        if (!is_number(ins->arg1) || !is_number(ins->arg2)) continue;

        double a = atof(ins->arg1);
        double b = atof(ins->arg2);
        double r = 0;
        int computed = 1;

        switch (ins->op) {
            case OP_ADD: r = a + b; break;
            case OP_SUB: r = a - b; break;
            case OP_MUL: r = a * b; break;
            case OP_DIV:
                if (b == 0) { fprintf(stderr,
                    "Optimizer Warning: division by zero detected.\n");
                    computed = 0; }
                else r = a / b;
                break;
            case OP_LT:  r = (a <  b); break;
            case OP_GT:  r = (a >  b); break;
            case OP_LE:  r = (a <= b); break;
            case OP_GE:  r = (a >= b); break;
            case OP_EQ:  r = (a == b); break;
            case OP_NE:  r = (a != b); break;
            default: computed = 0;
        }

        if (computed) {
            /* Convert to OP_ASSIGN with the folded constant */
            char val[32];
            if (r == (int)r)
                snprintf(val, sizeof val, "%d", (int)r);
            else
                snprintf(val, sizeof val, "%g",  r);

            ins->op = OP_ASSIGN;
            strncpy(ins->arg1, val, MAX_OPERAND - 1);
            ins->arg2[0] = '\0';
            folded++;
            printf("[Optimizer] Constant fold: %s = %s\n",
                   ins->result, val);
        }
    }
    printf("[Optimizer] Constant folding: %d expression(s) folded.\n", folded);
}

/* ── Pass 2: Dead Code Elimination ───────────────────────────── */
void opt_dead_code_elim(void) {
    int removed = 0;
    int n = cg_count();

    for (int i = 0; i < n; i++) {
        TACInstr *ins = cg_get(i);
        if (!ins || ins->op == OP_NOP) continue;

        /* Only consider assignments to temporaries (tN) */
        if (ins->op != OP_ASSIGN) continue;
        if (ins->result[0] != 't') continue;

        /* Check if this temporary is ever used after this point */
        int used = 0;
        for (int j = i + 1; j < n; j++) {
            TACInstr *later = cg_get(j);
            if (!later || later->op == OP_NOP) continue;
            if (strcmp(later->arg1,   ins->result) == 0 ||
                strcmp(later->arg2,   ins->result) == 0 ||
                strcmp(later->result, ins->result) == 0) {
                used = 1;
                break;
            }
        }

        if (!used) {
            printf("[Optimizer] Dead code removed: %s = %s\n",
                   ins->result, ins->arg1);
            ins->op = OP_NOP;
            removed++;
        }
    }
    printf("[Optimizer] Dead code elimination: %d instruction(s) removed.\n",
           removed);
}

/* ── Run all passes ──────────────────────────────────────────── */
void opt_run(void) {
    printf("\n[Optimizer] Running optimisation passes...\n");
    opt_constant_folding();
    opt_dead_code_elim();
    printf("[Optimizer] Done.\n");
}
