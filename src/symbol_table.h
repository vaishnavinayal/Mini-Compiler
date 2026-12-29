/*
 * symbol_table.h — Symbol Table Header
 * Mini Compiler Project
 * Member 3: Symbol Table & Semantic Analysis
 */

#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#define TABLE_SIZE 211   /* prime for better hashing */
#define MAX_NAME   64

/* Supported types */
typedef enum {
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_CHAR,
    TYPE_UNKNOWN
} DataType;

/* A single symbol entry */
typedef struct SymbolEntry {
    char       name[MAX_NAME];
    DataType   type;
    int        scope;           /* 0 = global */
    int        is_initialized;
    union {
        int   ival;
        float fval;
        char  cval;
    } value;
    struct SymbolEntry *next;   /* chaining for collisions */
} SymbolEntry;

/* Public API */
void         sym_init      (void);
SymbolEntry *sym_insert    (const char *name, DataType type, int scope);
SymbolEntry *sym_lookup    (const char *name);
void         sym_print     (void);
void         sym_free      (void);
const char  *type_to_str   (DataType t);

#endif /* SYMBOL_TABLE_H */
