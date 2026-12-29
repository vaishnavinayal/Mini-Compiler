#!/usr/bin/env bash
# run.sh — One-step build and run script for the Mini Compiler
# Usage:
#   chmod +x run.sh
#   ./run.sh                    → build + run test1.txt
#   ./run.sh tests/test2.txt    → build + run specific file
#   ./run.sh --web              → start the Flask web interface

set -e

PROJECT_ROOT="$(cd "$(dirname "$0")" && pwd)"
COMPILER="$PROJECT_ROOT/compiler"
WEB_DIR="$PROJECT_ROOT/web"

print_header() {
  echo "╔══════════════════════════════════════════════════════╗"
  echo "║         MINI COMPILER — Build & Run Script          ║"
  echo "╚══════════════════════════════════════════════════════╝"
}

build() {
  echo ""
  echo "━━━━━  Building compiler...  ━━━━━━━━━━━━━━━━━━━━━━━━━━"
  cd "$PROJECT_ROOT"
  make
  echo "━━━━━  Build complete.  ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
}

run_file() {
  local input="$1"
  if [ ! -f "$input" ]; then
    echo "Error: file '$input' not found."
    exit 1
  fi
  echo ""
  echo "━━━━━  Compiling: $input  ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
  "$COMPILER" < "$input"
}

start_web() {
  echo ""
  echo "━━━━━  Starting Flask Web Interface  ━━━━━━━━━━━━━━━━━━"
  echo "  → Make sure the compiler binary exists (run 'make' first)"

  cd "$WEB_DIR"

  # Prefer the project venv if it exists, otherwise fall back to system Python
  if [ -f "$WEB_DIR/venv/bin/python" ]; then
    PYTHON="$WEB_DIR/venv/bin/python"
    PIP="$WEB_DIR/venv/bin/pip"
  elif [ -f "$WEB_DIR/venv/bin/python3" ]; then
    PYTHON="$WEB_DIR/venv/bin/python3"
    PIP="$WEB_DIR/venv/bin/pip3"
  else
    # Create a fresh venv
    echo "  → Creating Python venv in web/venv ..."
    python3 -m venv "$WEB_DIR/venv"
    PYTHON="$WEB_DIR/venv/bin/python"
    PIP="$WEB_DIR/venv/bin/pip"
  fi

  echo "  → Installing/upgrading Flask if needed..."
  "$PIP" install --quiet --upgrade flask

  echo "  → Starting server on http://localhost:5000"
  echo "  Press Ctrl+C to stop."
  "$PYTHON" app.py
}

# ── Entry point ────────────────────────────────────────────────
print_header

case "$1" in
  --web)
    build
    start_web
    ;;
  "")
    build
    run_file "$PROJECT_ROOT/tests/test1.txt"
    ;;
  *)
    build
    run_file "$1"
    ;;
esac
