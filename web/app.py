"""
app.py — Flask Web Interface for Mini Compiler
Mini Compiler Project

Runs the compiled compiler binary and returns structured per-phase output.

Usage (WSL Ubuntu):
    cd web
    pip install flask
    python app.py          # → http://localhost:5000

The compiler binary is expected at ../compiler relative to this file.
Build it first with:   make   (in the project root)
"""

import subprocess
import os
import re
from flask import Flask, render_template, request, jsonify

app = Flask(__name__)

# ── Resolve compiler path (absolute, works from any CWD) ──────────────────
COMPILER_PATH = os.path.abspath(
    os.path.join(os.path.dirname(__file__), '..', 'compiler')
)


# ══════════════════════════════════════════════════════════════════════════
# Phase extraction
# ══════════════════════════════════════════════════════════════════════════

def parse_phases(stdout: str, stderr: str) -> dict:
    """
    Split the raw compiler stdout into per-phase buckets.

    Bucket keys:
      lexer       — Phase 1 token dump
      symtable    — Phase 3 symbol table
      semantic    — semantic summary line from stdout
      tac         — Phase 4 TAC (before optimisation)
      optimized   — Phase 5 optimised TAC
      optimizer_log — [Optimizer] lines
      stderr      — stderr text (semantic / syntax errors)
    """
    phases = {
        'lexer':         '',
        'symtable':      '',
        'semantic':      '',
        'tac':           '',
        'optimized':     '',
        'optimizer_log': '',
        'status':        'success',
    }

    # ── State machine over stdout lines ───────────────────────────────────
    current = None
    optimised_section = False

    for raw_line in stdout.splitlines():
        line = raw_line.rstrip()

        # Phase headers
        if 'PHASE 1: LEXICAL' in line:
            current = 'lexer'
            continue
        if 'PHASE 3: SYMBOL' in line:
            current = 'symtable'
            continue
        if 'PHASE 4: THREE' in line:
            current = 'tac'
            optimised_section = False
            continue
        if 'PHASE 5: OPTIM' in line:
            current = None          # optimizer log lines come here
            optimised_section = False
            continue
        if 'OPTIMISED TAC' in line:
            current = 'optimized'
            optimised_section = True
            continue

        # Semantic summary line (e.g. "[Semantic] No errors. 0 warning(s).")
        if '[Semantic]' in line:
            phases['semantic'] += line + '\n'
            current = None
            continue

        # [Optimizer] messages
        if '[Optimizer]' in line:
            phases['optimizer_log'] += line + '\n'
            # Don't reset current — optimised TAC follows in its own section
            if current != 'optimized':
                continue

        if current:
            phases[current] += line + '\n'

    # ── Clean up trailing whitespace in each bucket ───────────────────────
    for key in phases:
        if isinstance(phases[key], str):
            phases[key] = phases[key].rstrip()

    return phases


# ══════════════════════════════════════════════════════════════════════════
# Routes
# ══════════════════════════════════════════════════════════════════════════

@app.route('/')
def index():
    return render_template('index.html')


@app.route('/compile', methods=['POST'])
def compile_code():
    data   = request.get_json(force=True, silent=True) or {}
    source = data.get('source', '').strip()

    if not source:
        return jsonify({'error': 'Empty source code submitted.'}), 400

    # Guard: compiler binary must exist
    if not os.path.isfile(COMPILER_PATH):
        return jsonify({
            'error': (
                f'Compiler binary not found at:\n  {COMPILER_PATH}\n'
                'Please run  make  in the project root inside WSL first.'
            )
        }), 500

    # Run compiler with source piped to stdin
    try:
        proc = subprocess.run(
            [COMPILER_PATH],
            input=source,
            capture_output=True,
            text=True,
            timeout=10,
            encoding='utf-8',
            errors='replace',
        )
    except subprocess.TimeoutExpired:
        return jsonify({'error': 'Compilation timed out (> 10 s).'}), 500
    except OSError as exc:
        return jsonify({'error': f'Failed to run compiler: {exc}'}), 500

    # Parse structured output
    phases = parse_phases(proc.stdout, proc.stderr)

    if proc.returncode != 0:
        phases['status'] = 'error'

    # Always forward stderr so the UI can show it on the Semantic tab
    phases['stderr'] = proc.stderr.strip()

    # Raw combined output (useful for debugging)
    phases['raw'] = (proc.stdout + '\n' + proc.stderr).strip()

    return jsonify(phases)


# ══════════════════════════════════════════════════════════════════════════
# Entry point
# ══════════════════════════════════════════════════════════════════════════

if __name__ == '__main__':
    print(f'Mini Compiler Web Interface')
    print(f'  Compiler binary : {COMPILER_PATH}')
    print(f'  Serving at      : http://localhost:5000')
    print()
    app.run(debug=True, port=5000)
