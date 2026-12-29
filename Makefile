# ============================================================
# Makefile — Mini Compiler (Flex + Bison + GCC)
# ============================================================
#
# Quick start (WSL Ubuntu):
#   make          → build compiler binary
#   make test     → run all three test cases
#   make clean    → remove generated files
#
# Prerequisites:
#   sudo apt install flex bison gcc make
# ============================================================

CC      = gcc
CFLAGS  = -Wall -Wno-unused-function -g

SRCDIR  = src
# BDIR — directory for ALL generated files
BDIR    = build

# ── Source files ─────────────────────────────────────────────
LEX_SRC  = $(SRCDIR)/lexer.l
YACC_SRC = $(SRCDIR)/parser.y

# ── Generated C files (placed in build/) ─────────────────────
YACC_C   = $(BDIR)/parser.tab.c
YACC_H   = $(BDIR)/parser.tab.h
LEX_C    = $(BDIR)/lex.yy.c

# ── Object files ─────────────────────────────────────────────
OBJS = \
    $(BDIR)/parser.tab.o       \
    $(BDIR)/lex.yy.o           \
    $(BDIR)/symbol_table.o     \
    $(BDIR)/semantic.o         \
    $(BDIR)/intermediate_code.o \
    $(BDIR)/optimizer.o        \
    $(BDIR)/main.o

TARGET = compiler

# Include path: build/ (for parser.tab.h) + src/ (for hand-written headers)
INC = -I$(BDIR) -I$(SRCDIR)

.PHONY: all test clean

# ── Default target ────────────────────────────────────────────
all: $(BDIR) $(TARGET)
	@echo ""
	@echo "  ✓ Build complete  →  ./$(TARGET)"
	@echo "  Usage:  ./$(TARGET) < tests/test1.txt"
	@echo ""

# ── Create build directory ────────────────────────────────────
$(BDIR):
	mkdir -p $(BDIR)

# ── Step 1: Bison  parser.y  →  build/parser.tab.c + build/parser.tab.h
$(YACC_C) $(YACC_H): $(YACC_SRC) | $(BDIR)
	bison -d -o $(YACC_C) $(YACC_SRC)

# ── Step 2: Flex   lexer.l   →  build/lex.yy.c
#    (depends on parser.tab.h so token names are defined)
$(LEX_C): $(LEX_SRC) $(YACC_H) | $(BDIR)
	flex -o $(LEX_C) $(LEX_SRC)

# ── Step 3: Compile generated files ───────────────────────────
$(BDIR)/parser.tab.o: $(YACC_C) $(YACC_H)
	$(CC) $(CFLAGS) $(INC) -c $(YACC_C) -o $@

$(BDIR)/lex.yy.o: $(LEX_C) $(YACC_H)
	$(CC) $(CFLAGS) $(INC) -c $(LEX_C) -o $@

# ── Step 4: Compile hand-written modules ─────────────────────
$(BDIR)/symbol_table.o: $(SRCDIR)/symbol_table.c $(SRCDIR)/symbol_table.h
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

$(BDIR)/semantic.o: $(SRCDIR)/semantic.c $(SRCDIR)/semantic.h $(SRCDIR)/symbol_table.h
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

# intermediate_code.c is the canonical IR implementation
$(BDIR)/intermediate_code.o: $(SRCDIR)/intermediate_code.c $(SRCDIR)/intermediate_code.h
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

$(BDIR)/optimizer.o: $(SRCDIR)/optimizer.c $(SRCDIR)/optimizer.h $(SRCDIR)/intermediate_code.h
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

$(BDIR)/main.o: $(SRCDIR)/main.c \
                $(SRCDIR)/symbol_table.h $(SRCDIR)/semantic.h \
                $(SRCDIR)/intermediate_code.h $(SRCDIR)/optimizer.h
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

# ── Step 5: Link everything ───────────────────────────────────
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "  Linked → ./$(TARGET)"

# ── Run all test cases ────────────────────────────────────────
test: all
	@echo ""
	@echo "════════════ TEST 1 — Simple Arithmetic ════════════"
	./$(TARGET) < tests/test1.txt
	@echo ""
	@echo "════════════ TEST 2 — If-Else & While ════════════"
	./$(TARGET) < tests/test2.txt
	@echo ""
	@echo "════════════ TEST 3 — Semantic Errors ════════════"
	-./$(TARGET) < tests/test3.txt
	@echo ""
	@echo "All tests complete."

# ── Clean generated files ─────────────────────────────────────
clean:
	rm -rf $(BDIR) $(TARGET)
	@echo "Cleaned."
