/*
 * parser.y — Bison Parser
 * Mini Compiler Project
 * Member 2: Syntax Analysis (Grammar & Parsing)
 *
 * Grammar supports:
 *   - int / float / char declarations with optional initialiser
 *   - Assignment statements
 *   - if / if-else  (dangling-else resolved by Bison's default: shift)
 *   - while loops
 *   - print statements
 *   - Arithmetic & relational expressions
 *
 * Code generation strategy:
 *   Three-Address Code (TAC) is emitted during parsing via action code.
 *   Nested if/while labels are managed with two small stacks (if_stk, whl_stk).
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbol_table.h"
#include "semantic.h"
#include "codegen.h"

/* ── Provided by the lexer ───────────────────────────────────── */
extern int  yylex   (void);
extern int  line_num;

/* ── Error handler ───────────────────────────────────────────── */
void yyerror(const char *msg) {
    fprintf(stderr, "\nSyntax Error [line %d]: %s\n", line_num, msg);
}

/* ═══════════════════════════════════════════════════════════════
   Label stacks for nested control flow
   Each nested if/while pushes a frame; it pops on exit.
   This avoids any global-label or parameterised-rule hacks.
   ═══════════════════════════════════════════════════════════════ */
#define CTRL_STACK_SIZE 32

typedef struct { char else_l[64]; char end_l[64]; } IfFrame;
static IfFrame  if_stk[CTRL_STACK_SIZE];
static int      if_sp = 0;   /* stack pointer: next free slot */

typedef struct { char start_l[64]; char end_l[64]; } WhlFrame;
static WhlFrame whl_stk[CTRL_STACK_SIZE];
static int      whl_sp = 0;
%}

/* %code requires is copied verbatim into parser.tab.h, ensuring
   DataType is defined before the %union that references it. */
%code requires {
#include "symbol_table.h"
}

/* ── Semantic value union ────────────────────────────────────── */
%union {
    int      ival;       /* integer literal value          */
    float    fval;       /* float literal value            */
    char     cval;       /* char literal value             */
    char     sval[64];   /* identifier / expr result name  */
    DataType dtype;      /* type for type_spec             */
}

/* ── Token declarations ──────────────────────────────────────── */
%token <sval>  IDENTIFIER
%token <ival>  INT_LIT
%token <fval>  FLOAT_LIT
%token <cval>  CHAR_LIT

%token INT_KW FLOAT_KW CHAR_KW
%token IF ELSE WHILE PRINT
%token PLUS MINUS MUL DIV
%token EQ NEQ LT GT LE GE ASSIGN
%token LPAREN RPAREN LBRACE RBRACE SEMICOLON

/* ── Operator precedence (low → high) ────────────────────────── */
%left  EQ NEQ
%left  LT GT LE GE
%left  PLUS MINUS
%left  MUL DIV
%right UMINUS

/* ── Non-terminal types ──────────────────────────────────────── */
%type <sval>  expr
%type <dtype> type_spec

%%

/* ═══════════════════════════════════════════════════════════════
   Grammar
   ═══════════════════════════════════════════════════════════════ */

program
    : stmt_list
        {
            printf("\n[Parser] Parsing complete — program accepted.\n");
        }
    ;

stmt_list
    : stmt_list stmt
    | /* empty */
    ;

stmt
    : decl_stmt
    | assign_stmt
    | if_stmt
    | while_stmt
    | print_stmt
    ;

/* ────────────────────────────────────────────────────────────────
   Declaration:  int x;  |  int x = expr;
   ──────────────────────────────────────────────────────────────── */
decl_stmt
    : type_spec IDENTIFIER ASSIGN expr SEMICOLON
        {
            printf("[Parser] Declaration: %s %s = %s\n",
                   type_to_str($1), $2, $4);
            sem_declare($2, $1);
            cg_emit(OP_ASSIGN, $2, $4, "");
        }
    | type_spec IDENTIFIER SEMICOLON
        {
            printf("[Parser] Declaration: %s %s\n",
                   type_to_str($1), $2);
            sem_declare($2, $1);
        }
    ;

/* ────────────────────────────────────────────────────────────────
   Assignment:  x = expr;
   ──────────────────────────────────────────────────────────────── */
assign_stmt
    : IDENTIFIER ASSIGN expr SEMICOLON
        {
            printf("[Parser] Assignment: %s = %s\n", $1, $3);
            sem_use($1);                       /* check variable declared */
            cg_emit(OP_ASSIGN, $1, $3, "");
        }
    ;

/* ────────────────────────────────────────────────────────────────
   If-Else with label stack
   TAC structure produced:
       if_false <cond> goto L_else
       <then block>
       goto L_end
     L_else:
       <else block — may be empty>
     L_end:
   ──────────────────────────────────────────────────────────────── */
if_stmt
    : IF LPAREN expr RPAREN
        {
            /* == Mid-rule 1: push IF frame, emit conditional branch == */
            if (if_sp >= CTRL_STACK_SIZE) {
                yyerror("if nesting too deep"); YYABORT;
            }
            /* generate else_label then end_label  (copy before next call!) */
            strncpy(if_stk[if_sp].else_l, cg_new_label(), 63);
            strncpy(if_stk[if_sp].end_l,  cg_new_label(), 63);

            cg_emit(OP_IF_FALSE, $3, if_stk[if_sp].else_l, "");
            if_sp++;
        }
      LBRACE stmt_list RBRACE
        {
            /* == Mid-rule 2: then-block done; jump to end, place else label == */
            cg_emit(OP_GOTO,  if_stk[if_sp - 1].end_l,  "", "");
            cg_emit(OP_LABEL, if_stk[if_sp - 1].else_l, "", "");
        }
      opt_else
        {
            /* == Final: place end label, pop frame == */
            cg_emit(OP_LABEL, if_stk[if_sp - 1].end_l, "", "");
            if_sp--;
            printf("[Parser] if-else processed.\n");
        }
    ;

/* Optional else clause.
   Note: The classic dangling-else shift/reduce conflict is resolved
   by Bison's default (shift), which binds ELSE to the closest IF. */
opt_else
    : ELSE LBRACE stmt_list RBRACE
    | /* empty */
    ;

/* ────────────────────────────────────────────────────────────────
   While loop with label stack
   TAC structure produced:
     L_start:
       if_false <cond> goto L_end
       <body>
       goto L_start
     L_end:
   ──────────────────────────────────────────────────────────────── */
while_stmt
    : WHILE
        {
            /* == Mid-rule 1: push while frame, emit start label == */
            if (whl_sp >= CTRL_STACK_SIZE) {
                yyerror("while nesting too deep"); YYABORT;
            }
            strncpy(whl_stk[whl_sp].start_l, cg_new_label(), 63);
            strncpy(whl_stk[whl_sp].end_l,   cg_new_label(), 63);

            cg_emit(OP_LABEL, whl_stk[whl_sp].start_l, "", "");
            whl_sp++;
        }
      LPAREN expr RPAREN
        {
            /* == Mid-rule 2: emit conditional exit == */
            /* $4 = expr result (sval) — counted after the mid-rule at $2 */
            cg_emit(OP_IF_FALSE, $4, whl_stk[whl_sp - 1].end_l, "");
        }
      LBRACE stmt_list RBRACE
        {
            /* == Final: loop-back + end label, pop frame == */
            cg_emit(OP_GOTO,  whl_stk[whl_sp - 1].start_l, "", "");
            cg_emit(OP_LABEL, whl_stk[whl_sp - 1].end_l,   "", "");
            whl_sp--;
            printf("[Parser] while loop processed.\n");
        }
    ;

/* ────────────────────────────────────────────────────────────────
   Print:  print(expr);
   ──────────────────────────────────────────────────────────────── */
print_stmt
    : PRINT LPAREN expr RPAREN SEMICOLON
        {
            printf("[Parser] Print: %s\n", $3);
            cg_emit(OP_PRINT, $3, "", "");
        }
    ;

/* ────────────────────────────────────────────────────────────────
   Expressions
   Each rule stores the result name (temp var, literal, or id) in $$
   ──────────────────────────────────────────────────────────────── */
expr
    : expr PLUS  expr  { char *t = cg_new_temp(); cg_emit(OP_ADD, t, $1, $3); strncpy($$, t, 63); }
    | expr MINUS expr  { char *t = cg_new_temp(); cg_emit(OP_SUB, t, $1, $3); strncpy($$, t, 63); }
    | expr MUL   expr  { char *t = cg_new_temp(); cg_emit(OP_MUL, t, $1, $3); strncpy($$, t, 63); }
    | expr DIV   expr  { char *t = cg_new_temp(); cg_emit(OP_DIV, t, $1, $3); strncpy($$, t, 63); }
    | expr LT    expr  { char *t = cg_new_temp(); cg_emit(OP_LT,  t, $1, $3); strncpy($$, t, 63); }
    | expr GT    expr  { char *t = cg_new_temp(); cg_emit(OP_GT,  t, $1, $3); strncpy($$, t, 63); }
    | expr LE    expr  { char *t = cg_new_temp(); cg_emit(OP_LE,  t, $1, $3); strncpy($$, t, 63); }
    | expr GE    expr  { char *t = cg_new_temp(); cg_emit(OP_GE,  t, $1, $3); strncpy($$, t, 63); }
    | expr EQ    expr  { char *t = cg_new_temp(); cg_emit(OP_EQ,  t, $1, $3); strncpy($$, t, 63); }
    | expr NEQ   expr  { char *t = cg_new_temp(); cg_emit(OP_NE,  t, $1, $3); strncpy($$, t, 63); }
    | MINUS expr %prec UMINUS
        {
            char *t = cg_new_temp();
            cg_emit(OP_SUB, t, "0", $2);
            strncpy($$, t, 63);
        }
    | LPAREN expr RPAREN
        {
            strncpy($$, $2, 63);
        }
    | INT_LIT
        {
            /* Convert integer literal to string so it can be stored in sval */
            snprintf($$, 64, "%d", $1);
        }
    | FLOAT_LIT
        {
            snprintf($$, 64, "%g", $1);
        }
    | CHAR_LIT
        {
            snprintf($$, 64, "'%c'", $1);
        }
    | IDENTIFIER
        {
            sem_use($1);              /* semantic: must be declared */
            strncpy($$, $1, 63);
        }
    ;

/* ────────────────────────────────────────────────────────────────
   Type specifiers
   ──────────────────────────────────────────────────────────────── */
type_spec
    : INT_KW   { $$ = TYPE_INT;   }
    | FLOAT_KW { $$ = TYPE_FLOAT; }
    | CHAR_KW  { $$ = TYPE_CHAR;  }
    ;

%%
