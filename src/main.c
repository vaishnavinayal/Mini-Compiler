/*
 * main.c — Compiler Driver
 * Mini Compiler Project
 *
 * Orchestrates all four phases:
 *   Phase 1 — Lexical Analysis  (via yylex, printed inside lexer.l)
 *   Phase 2 — Syntax Analysis   (via yyparse)
 *   Phase 3 — Semantic Analysis (via sem_* functions called from parser)
 *   Phase 4 — Code Generation   (TAC printed here)
 *   Phase 5 — Optimisation      (passes run here)
 *
 * Usage:
 *   ./compiler < input.txt
 */

#include <stdio.h>
#include <stdlib.h>
#include "symbol_table.h"
#include "semantic.h"
#include "codegen.h"
#include "optimizer.h"

extern int yyparse(void);

int main(void) {
    printf("╔══════════════════════════════════════════════════════╗\n");
    printf("║         MINI COMPILER — Lex & Yacc Edition          ║\n");
    printf("╚══════════════════════════════════════════════════════╝\n\n");

    /* ── Phase 1 & 2: Lexing + Parsing ── */
    printf("━━━━━  PHASE 1: LEXICAL ANALYSIS  ━━━━━━━━━━━━━━━━━━━━\n");
    printf("  %-15s  %s\n", "TOKEN TYPE", "VALUE");
    printf("  %-15s  %s\n", "──────────", "─────");

    sym_init();
    cg_init();

    int parse_result = yyparse();

    /* ── Phase 3: Symbol Table dump ── */
    printf("\n━━━━━  PHASE 3: SYMBOL TABLE  ━━━━━━━━━━━━━━━━━━━━━━━━\n");
    sym_print();

    if (sem_errors > 0)
        printf("\n[Semantic] %d error(s), %d warning(s) found.\n",
               sem_errors, sem_warnings);
    else
        printf("\n[Semantic] No errors. %d warning(s).\n", sem_warnings);

    /* ── Phase 4: TAC output ── */
    printf("\n━━━━━  PHASE 4: THREE-ADDRESS CODE  ━━━━━━━━━━━━━━━━━━\n");
    cg_print();

    /* ── Phase 5: Optimisation ── */
    printf("\n━━━━━  PHASE 5: OPTIMISATION  ━━━━━━━━━━━━━━━━━━━━━━━━\n");
    opt_run();

    printf("\n━━━━━  OPTIMISED TAC  ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    cg_print();

    /* Cleanup */
    sym_free();

    printf("\n╔══════════════════════════════════════════════════════╗\n");
    if (parse_result == 0 && sem_errors == 0)
        printf("║  ✓  Compilation successful!                          ║\n");
    else
        printf("║  ✗  Compilation finished with errors.                ║\n");
    printf("╚══════════════════════════════════════════════════════╝\n");

    return (parse_result != 0 || sem_errors > 0) ? 1 : 0;
}
