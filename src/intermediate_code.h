/*
 * intermediate_code.h — Intermediate Code (Three-Address Code) Header
 * Mini Compiler Project
 * Member 4: Intermediate Code Generation
 *
 * Defines the Three-Address Code (TAC) instruction set and the public API
 * used by the parser to emit instructions and by the optimizer to walk them.
 *
 * TAC design:
 *   Each instruction has the form:   result = arg1  op  arg2
 *   Instructions that do not need all three fields leave them empty ("").
 *
 *   Examples:
 *     OP_ASSIGN :  x = y
 *     OP_ADD    :  t0 = x + y
 *     OP_IF_FALSE: if_false t0 goto L1
 *     OP_GOTO   :  goto L0
 *     OP_LABEL  :  L0:
 *     OP_PRINT  :  print x
 *
 * This file is the authoritative definition of the IR.
 * codegen.h simply re-exports it for backward compatibility.
 */

#ifndef INTERMEDIATE_CODE_H
#define INTERMEDIATE_CODE_H

/* Maximum number of TAC instructions supported */
#define MAX_TAC     1024
/* Maximum length of an operand string (identifier, literal, temp, label) */
#define MAX_OPERAND 64

/* ── Opcode enumeration ──────────────────────────────────────────────────
   Arithmetic / relational ops must stay contiguous between OP_ADD..OP_NE
   so the optimizer can range-check them easily.
   ──────────────────────────────────────────────────────────────────────── */
typedef enum {
    OP_ASSIGN,      /* result = arg1                                     */
    OP_ADD,         /* result = arg1 + arg2                              */
    OP_SUB,         /* result = arg1 - arg2                              */
    OP_MUL,         /* result = arg1 * arg2                              */
    OP_DIV,         /* result = arg1 / arg2                              */
    OP_LT,          /* result = arg1 < arg2   (1 if true, 0 if false)   */
    OP_GT,          /* result = arg1 > arg2                              */
    OP_LE,          /* result = arg1 <= arg2                             */
    OP_GE,          /* result = arg1 >= arg2                             */
    OP_EQ,          /* result = arg1 == arg2                             */
    OP_NE,          /* result = arg1 != arg2                             */
    OP_IF_FALSE,    /* if result == 0  goto arg1  (conditional branch)  */
    OP_GOTO,        /* goto result               (unconditional branch)  */
    OP_LABEL,       /* result:                   (branch target)        */
    OP_PRINT,       /* print result                                      */
    OP_NOP          /* no-op — marks instructions eliminated by the opt  */
} TACOp;

/* ── A single TAC instruction ──────────────────────────────────────────── */
typedef struct {
    TACOp  op;
    char   result[MAX_OPERAND];   /* destination / branch target / label  */
    char   arg1  [MAX_OPERAND];   /* first source operand / branch label  */
    char   arg2  [MAX_OPERAND];   /* second source operand (may be "")    */
} TACInstr;

/* ════════════════════════════════════════════════════════════════════════
   Public API — all functions are implemented in intermediate_code.c
   ════════════════════════════════════════════════════════════════════════ */

/* Initialise (or re-initialise) the instruction store and counters.
   Must be called once before any emit / new_temp / new_label calls. */
void  ic_init       (void);

/* Append one TAC instruction to the store.
   NULL operands are treated as empty strings. */
void  ic_emit       (TACOp      op,
                     const char *result,
                     const char *arg1,
                     const char *arg2);

/* Allocate a fresh temporary name: t0, t1, t2, …
   Returns a pointer into an internal ring-buffer; the caller must
   copy the string (e.g. strncpy) before the next call if storing it. */
char *ic_new_temp   (void);

/* Allocate a fresh label name: L0, L1, L2, …
   Same lifetime caveat as ic_new_temp(). */
char *ic_new_label  (void);

/* Pretty-print all non-NOP instructions to stdout in a bordered table. */
void  ic_print      (void);

/* Return the total number of slots used (including NOP'd instructions). */
int   ic_count      (void);

/* Return a pointer to the i-th instruction, or NULL if out of range. */
TACInstr *ic_get    (int i);

/* ── Backward-compatible aliases used by codegen.h ── */
#define cg_init      ic_init
#define cg_emit      ic_emit
#define cg_new_temp  ic_new_temp
#define cg_new_label ic_new_label
#define cg_print     ic_print
#define cg_count     ic_count
#define cg_get       ic_get

#endif /* INTERMEDIATE_CODE_H */
