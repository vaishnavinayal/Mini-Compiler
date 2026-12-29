/*
 * symbol_table.c — Symbol Table Implementation
 * Mini Compiler Project
 * Member 3: Symbol Table & Semantic Analysis
 *
 * Uses a hash table with chaining for collision resolution.
 * Supports scoped lookup (inner scope shadows outer).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbol_table.h"

/* ── Internal table ──────────────────────────────────────────── */
static SymbolEntry *table[TABLE_SIZE];

/* ── Hash function (djb2) ────────────────────────────────────── */
static unsigned int hash(const char *s) {
    unsigned int h = 5381;
    while (*s)
        h = ((h << 5) + h) ^ (unsigned char)(*s++);
    return h % TABLE_SIZE;
}

/* ── Initialise table (zero‑fill) ────────────────────────────── */
void sym_init(void) {
    memset(table, 0, sizeof(table));
}

/* ── Insert a new symbol ─────────────────────────────────────── */
SymbolEntry *sym_insert(const char *name, DataType type, int scope) {
    unsigned int idx = hash(name);

    /* Check for redeclaration in the same scope */
    SymbolEntry *e = table[idx];
    while (e) {
        if (strcmp(e->name, name) == 0 && e->scope == scope) {
            fprintf(stderr,
                    "Semantic Warning: '%s' redeclared in same scope.\n", name);
            return e;
        }
        e = e->next;
    }

    /* Allocate new entry */
    SymbolEntry *entry = calloc(1, sizeof(SymbolEntry));
    if (!entry) { perror("sym_insert: calloc"); exit(1); }

    strncpy(entry->name, name, MAX_NAME - 1);
    entry->type  = type;
    entry->scope = scope;
    entry->is_initialized = 0;

    /* Prepend to chain */
    entry->next  = table[idx];
    table[idx]   = entry;
    return entry;
}

/* ── Look up a symbol (inner scope wins) ─────────────────────── */
SymbolEntry *sym_lookup(const char *name) {
    unsigned int idx = hash(name);
    SymbolEntry *best = NULL;

    SymbolEntry *e = table[idx];
    while (e) {
        if (strcmp(e->name, name) == 0) {
            /* prefer entry with higher scope number (inner) */
            if (!best || e->scope > best->scope)
                best = e;
        }
        e = e->next;
    }
    return best;
}

/* ── Print the symbol table ──────────────────────────────────── */
void sym_print(void) {
    /* All rows must be exactly 56 chars wide to match the ╔══════════════════════════════════════════════════════╗ header */
    printf("\n╔══════════════════════════════════════════════════════╗\n");
    printf("║                    SYMBOL TABLE                     ║\n");
    /* Separators: ╠(1)+16═+╦+10═+╦+7═+╦+18═+╣ = 1+16+1+10+1+7+1+18+1 = 56 */
    printf("╠════════════════╦══════════╦═══════╦══════════════════╣\n");
    /* Header row: ║+2+%-14s+║+2+%-8s+║+1+%-5s+1+║+2+%-16s+║ = 3+14+3+8+2+6+3+16+1 = 56 */
    printf("║  %-14s║  %-8s║ %-5s ║  %-16s║\n",
           "Name", "Type", "Scope", "Initialized");
    printf("╠════════════════╬══════════╬═══════╬══════════════════╣\n");

    int found = 0;
    for (int i = 0; i < TABLE_SIZE; i++) {
        SymbolEntry *e = table[i];
        while (e) {
            printf("║  %-14s║  %-8s║  %-4d ║  %-16s║\n",
                   e->name,
                   type_to_str(e->type),
                   e->scope,
                   e->is_initialized ? "yes" : "no");
            found = 1;
            e = e->next;
        }
    }
    if (!found)
        printf("║  %-52s║\n", "(empty)");

    printf("╚════════════════╩══════════╩═══════╩══════════════════╝\n");
}

/* ── Free all entries ────────────────────────────────────────── */
void sym_free(void) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        SymbolEntry *e = table[i];
        while (e) {
            SymbolEntry *nxt = e->next;
            free(e);
            e = nxt;
        }
        table[i] = NULL;
    }
}

/* ── Type → string helper ────────────────────────────────────── */
const char *type_to_str(DataType t) {
    switch (t) {
        case TYPE_INT:     return "int";
        case TYPE_FLOAT:   return "float";
        case TYPE_CHAR:    return "char";
        default:           return "unknown";
    }
}
