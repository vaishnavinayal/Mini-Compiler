# Mini Compiler — Lex & Yacc Edition

A complete, modular mini-compiler for a custom C-like language built with **Flex**, **Bison**, and **C**, with a **Flask** web interface for interactive visualisation of every compilation phase.

---

## Team Members

| Member | Role | Module(s) |
|--------|------|-----------|
| Member 1 | Lexical Analysis | `src/lexer.l` |
| Member 2 | Syntax Analysis | `src/parser.y` |
| Member 3 | Semantic Analysis + Symbol Table | `src/semantic.c/h`, `src/symbol_table.c/h` |
| Member 4 | Intermediate Code + Optimisation | `src/intermediate_code.c/h`, `src/optimizer.c/h` |

---

## Language Supported

```c
// Declarations
int x = 10;
float y = 3.14;
char c = 'a';

// Arithmetic (all four operators)
x = x + y * 2;

// Conditionals
if (x > 5) {
    x = x - 1;
} else {
    x = 0;
}

// Looping
while (x > 0) {
    x = x - 1;
}

// Output
print(x);
```

Operators: `+  -  *  /  ==  !=  <  >  <=  >=  =`  
Types: `int`, `float`, `char`  
Comments: `// single-line`

---

## Project Structure

```
mini-compiler-using-lex-and-yacc/
├── src/
│   ├── lexer.l               ← Flex lexer      (Member 1)
│   ├── parser.y              ← Bison grammar   (Member 2)
│   ├── symbol_table.c/h      ← Hash-table based symbol table  (Member 3)
│   ├── semantic.c/h          ← Type checking & scope analysis (Member 3)
│   ├── intermediate_code.c/h ← TAC IR generation (canonical)  (Member 4)
│   ├── codegen.c/h           ← Backward-compat shim → delegates to IC (Member 4)
│   ├── optimizer.c/h         ← Constant folding + dead-code elim      (Member 4)
│   └── main.c                ← Compiler driver
├── web/
│   ├── app.py                ← Flask backend
│   ├── requirements.txt
│   ├── templates/
│   │   └── index.html        ← Premium web UI
│   └── static/
│       ├── style.css         ← Dark glassmorphism theme
│       └── script.js         ← Interactive frontend logic
├── tests/
│   ├── test1.txt             ← Simple arithmetic (tests constant folding)
│   ├── test2.txt             ← If-else + while loop
│   └── test3.txt             ← Semantic errors
├── build/                    ← Auto-generated (Bison/Flex output, .o files)
├── Makefile
├── run.sh
└── README.md
```

---

## Prerequisites (WSL Ubuntu)

```bash
sudo apt update
sudo apt install flex bison gcc make
```

For the web interface:

```bash
pip install flask
# or
pip install -r web/requirements.txt
```

---

## Building & Running (CLI)

### Step 1 — Build the compiler

```bash
make
```

This runs Bison → Flex → GCC across all modules and produces `./compiler`.

### Step 2 — Run a test

```bash
./compiler < tests/test1.txt
./compiler < tests/test2.txt
./compiler < tests/test3.txt
```

### Run all tests at once

```bash
make test
```

### One-step convenience script

```bash
chmod +x run.sh
./run.sh                    # build + run test1
./run.sh tests/test2.txt   # specific input file
./run.sh --web              # start the Flask web interface
```

---

## Web Interface

```bash
./run.sh --web
# → http://localhost:5000
```

Or manually:

```bash
cd web
python app.py
```

### Features

- 🖊 Code editor with live line numbers and `Tab`-key indentation
- ▶ `Ctrl+Enter` shortcut to compile instantly
- 🔢 Three built-in example programs
- 🎬 Animated compilation pipeline visualiser (shows active phase)
- 📑 Five output tabs: **Lexer · Symbol Table · Semantic · IR/TAC · Optimized**
- 🏷 Token and error count badges on tabs
- 🔴 Global status pill (Ready / Compiling… / Success / Error)
- 🎨 Syntax-highlighted output (errors in red, warnings in yellow, labels in orange, etc.)

---

## Compilation Phases

| # | Phase | Description | Key Output |
|---|-------|-------------|-----------|
| 1 | **Lexical Analysis** | Tokenises source → keywords, identifiers, operators, literals | Token table |
| 2 | **Syntax Analysis** | Validates against the grammar; builds implicit AST | Parser messages |
| 3 | **Semantic Analysis** | Checks declarations, type compatibility, fills symbol table | Symbol table + errors/warnings |
| 4 | **Intermediate Code Generation** | Produces Three-Address Code (TAC) via `intermediate_code.c` | TAC listing |
| 5 | **Optimisation** | Constant folding + dead code elimination in-place on the TAC | Optimised TAC |

---

## Intermediate Representation (TAC)

Every expression and statement is lowered to three-address instructions:

| Instruction | Meaning |
|-------------|---------|
| `x = y` | Assignment |
| `t0 = y + z` | Binary arithmetic (`+  -  *  /`) |
| `t1 = y < z` | Relational operation |
| `if_false t1 goto L2` | Conditional branch |
| `goto L0` | Unconditional jump |
| `L0:` | Branch label |
| `print x` | Output statement |

Temporaries: `t0, t1, t2, …`  
Labels: `L0, L1, L2, …`

---

## Sample Output (Test 1)

```
━━━━━  PHASE 1: LEXICAL ANALYSIS  ━━━━━━━━━━━━━━━━━━━━
  TOKEN TYPE       VALUE
  ──────────       ─────
  KEYWORD          int
  IDENTIFIER       x
  OPERATOR         =
  INT_LIT          10
  ...

━━━━━  PHASE 3: SYMBOL TABLE  ━━━━━━━━━━━━━━━━━━━━━━━━
╔═══════════════╦══════════╦═══════╦══════════════════╗
║  Name         ║  Type    ║ Scope ║  Initialized     ║
╠═══════════════╬══════════╬═══════╬══════════════════╣
║  x            ║  int     ║  0    ║  yes             ║
║  y            ║  float   ║  0    ║  yes             ║
║  z            ║  int     ║  0    ║  yes             ║
╚═══════════════╩══════════╩═══════╩══════════════════╝

━━━━━  PHASE 4: THREE-ADDRESS CODE  ━━━━━━━━━━━━━━━━━━
╔════╦═════════════════════════════════════════════════╗
║  0 ║   x = 10                                       ║
║  1 ║   y = 3.14                                     ║
║  2 ║   t0 = 3 + 4                                   ║
║  3 ║   z = t0                                       ║
...
╚════╩═════════════════════════════════════════════════╝

━━━━━  PHASE 5: OPTIMISATION  ━━━━━━━━━━━━━━━━━━━━━━━━
[Optimizer] Constant fold: t0 = 7
[Optimizer] Dead code removed: t0 = 7
```

### Test 3 — Semantic Errors

```
Semantic Error: variable 'b' used without declaration.
Semantic Warning: implicit float→int truncation for 'c'.
```

---

## Clean Build

```bash
make clean
```

---

## Notes for Viva

### Lexer (`lexer.l`)
- `%option noyywrap` — single-file input; no multi-file I/O needed
- `%option yylineno` — automatic line tracking via `yylineno`
- FLOAT pattern listed **before** INT to avoid prefix match ambiguity
- Two-character operators (`==`, `!=`, `<=`, `>=`) listed before single-char

### Parser (`parser.y`)
- `%union` holds `ival/fval/cval/sval/dtype` — typed semantic values
- `%left / %right` precedence declarations resolve shift-reduce conflicts
- Mid-rule actions are used for nested `if/while` — avoids extra nonterminals
- Label stacks (`if_stk`, `whl_stk`) handle arbitrary nesting depth

### Symbol Table (`symbol_table.c`)
- **Hash table** (size 211, prime) with **djb2** hash function
- **Chaining** (linked list per bucket) for collision resolution
- **Scope-aware lookup** — inner scope wins (highest scope number)

### Semantic Analysis (`semantic.c`)
- Runs **during parsing** via grammar action code — not a separate pass
- Checks: undeclared variable use, same-scope redeclaration, type mismatches
- Counters `sem_errors` / `sem_warnings` readable by `main.c`

### Intermediate Code (`intermediate_code.c`)
- Flat array of `TACInstr` structs (no dynamic allocation)
- **Ring-buffer pools** for `ic_new_temp()` and `ic_new_label()` — prevents
  buffer aliasing when the parser calls them in quick succession
- `codegen.c/h` is a thin backward-compat shim that delegates here via macros

### Optimizer (`optimizer.c`)
- **Pass 1 — Constant Folding**: Replaces `tN = <const> OP <const>` with
  `tN = <result>` at compile time
- **Pass 2 — Dead Code Elimination**: Marks assignments to temporaries never
  used afterwards as `OP_NOP` (skipped when printing)
- Both passes iterate the flat TAC array in O(n²) — acceptable for small programs
