#!/bin/bash
# fix_and_build.sh
# Run this from WSL: bash fix_and_build.sh
# Strips Windows carriage-returns from all src/ files, then builds.
#
# NOTE: We deliberately do NOT strip non-ASCII bytes from C/H files because
# the source files contain UTF-8 box-drawing characters (╔, ║, ═, etc.)
# used in the pretty-print output. Removing them would break the UI tables.

set -e
cd "$(dirname "$0")"

echo "=== Stripping CR (\\r) from all src/ files ==="
for f in src/*.l src/*.y src/*.c src/*.h; do
    [ -f "$f" ] && sed -i 's/\r$//' "$f" && echo "  fixed: $f"
done

echo ""
echo "=== Stripping CR from shell scripts ==="
for f in run.sh fix_and_build.sh; do
    [ -f "$f" ] && sed -i 's/\r$//' "$f" && echo "  fixed: $f"
done

echo ""
echo "=== Stripping CR from Makefile ==="
sed -i 's/\r$//' Makefile && echo "  fixed: Makefile"

echo ""
echo "=== Checking for non-ASCII bytes ONLY in lexer.l ==="
if LC_ALL=C grep -Pn '[^\x00-\x7F]' src/lexer.l > /dev/null 2>&1; then
    echo "WARNING: Non-ASCII bytes found in lexer.l (token patterns should be ASCII)."
    echo "Inspect manually — NOT auto-removing, as src/*.c files use UTF-8 box chars."
else
    echo "  lexer.l is clean (ASCII only)."
fi

echo ""
echo "=== Running make ==="
make
