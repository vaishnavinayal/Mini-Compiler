/**
 * script.js — Mini Compiler Web Interface
 * Features:
 *   • Live line numbers that sync with the textarea
 *   • Pipeline step animations (active / done / error states)
 *   • Syntax-highlighted output rendering
 *   • Tab switching with ARIA support
 *   • Example loader, clear, Ctrl+Enter shortcut
 *   • Global status pill updates
 *   • Tab badges (token count, error count)
 */

'use strict';

/* ══════════════════════════════════════════════════════════════════════════
   Sample programs
   ══════════════════════════════════════════════════════════════════════════ */
const EXAMPLES = {
  1: `// Example 1: Variable Declarations & Arithmetic
// Tests: lexer tokens, symbol table, constant folding optimisation

int x = 10;
float y = 3.14;
int z = 3 + 4;    // constant folding: 3+4 → 7

x = x + 2;
y = y * 2.0;
print(x);
print(y);
print(z);
`,

  2: `// Example 2: Control Flow — if-else and while loop
// Tests: label generation, conditional branching in TAC

int count = 5;
int result = 0;

if (count > 3) {
    result = count * 2;
} else {
    result = count + 1;
}

while (count > 0) {
    count = count - 1;
    result = result + count;
}

print(result);
print(count);
`,

  3: `// Example 3: Semantic Errors & Warnings
// Tests: undeclared variable → error; float→int → warning

int a = 5;
a = a + b;        // ERROR  : 'b' is not declared
float f = 3.14;
int c = f + 1;    // WARNING: float → int truncation
print(c);
`
};

/* ══════════════════════════════════════════════════════════════════════════
   DOM references
   ══════════════════════════════════════════════════════════════════════════ */
const editor      = document.getElementById('code-editor');
const lineNumbers = document.getElementById('line-numbers');
const btnCompile  = document.getElementById('btn-compile');
const btnLabel    = document.getElementById('btn-label');
const btnSpinner  = document.getElementById('btn-spinner');
const btnContent  = document.getElementById('btn-content');
const statusBar   = document.getElementById('status-bar');
const globalPill  = document.getElementById('global-status');
const outputMeta  = document.getElementById('output-meta');

/* ══════════════════════════════════════════════════════════════════════════
   Live line numbers
   ══════════════════════════════════════════════════════════════════════════ */
function updateLineNumbers() {
  const lines  = editor.value.split('\n').length;
  const nums   = Array.from({ length: lines }, (_, i) => i + 1).join('\n');
  lineNumbers.textContent = nums;

  // Sync vertical scroll
  lineNumbers.scrollTop = editor.scrollTop;
}

editor.addEventListener('input',  updateLineNumbers);
editor.addEventListener('scroll', () => { lineNumbers.scrollTop = editor.scrollTop; });
updateLineNumbers();

/* ══════════════════════════════════════════════════════════════════════════
   Tab switching (accessible)
   ══════════════════════════════════════════════════════════════════════════ */
document.querySelectorAll('.tab').forEach(tab => {
  tab.addEventListener('click', () => {
    // Deactivate all
    document.querySelectorAll('.tab').forEach(t => {
      t.classList.remove('active');
      t.setAttribute('aria-selected', 'false');
    });
    document.querySelectorAll('.output-box').forEach(b => b.classList.remove('active'));

    // Activate clicked tab
    tab.classList.add('active');
    tab.setAttribute('aria-selected', 'true');
    const panel = document.getElementById(tab.dataset.tab);
    if (panel) panel.classList.add('active');
  });
});

/* ══════════════════════════════════════════════════════════════════════════
   Example loaders
   ══════════════════════════════════════════════════════════════════════════ */
document.getElementById('btn-example1').addEventListener('click', () => loadExample(1));
document.getElementById('btn-example2').addEventListener('click', () => loadExample(2));
document.getElementById('btn-example3').addEventListener('click', () => loadExample(3));
document.getElementById('btn-clear').addEventListener('click', clearAll);

function loadExample(n) {
  editor.value = EXAMPLES[n];
  updateLineNumbers();
  clearOutputs();
  hideStatus();
  setGlobalStatus('idle', 'Ready');
}

function clearAll() {
  editor.value = '';
  updateLineNumbers();
  clearOutputs();
  hideStatus();
  setGlobalStatus('idle', 'Ready');
  resetPipeline();
}

/* ══════════════════════════════════════════════════════════════════════════
   Pipeline visualiser helpers
   ══════════════════════════════════════════════════════════════════════════ */
const PIPE_PHASES = ['lex', 'parse', 'sem', 'ir', 'opt'];

// Maps each pipeline phase to the output tab it should open
const PIPE_TAB_MAP = {
  lex:   'tab-btn-lexer',
  parse: 'tab-btn-lexer',    // parser output shows in lexer tab (stderr → semantic)
  sem:   'tab-btn-semantic',
  ir:    'tab-btn-tac',
  opt:   'tab-btn-optimized',
};

// Wire up pipeline steps as clickable tab shortcuts
document.querySelectorAll('.pipe-step').forEach(step => {
  const phase  = step.dataset.phase;
  const tabId  = PIPE_TAB_MAP[phase];
  if (!tabId) return;
  step.style.cursor = 'pointer';
  step.setAttribute('role', 'button');
  step.setAttribute('tabindex', '0');
  step.addEventListener('click', () => {
    const tabBtn = document.getElementById(tabId);
    if (tabBtn) tabBtn.click();
  });
  step.addEventListener('keydown', e => {
    if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); step.click(); }
  });
});

function resetPipeline() {
  PIPE_PHASES.forEach(p => {
    const el = document.querySelector(`.pipe-step[data-phase="${p}"]`);
    if (el) el.className = 'pipe-step';
  });
}

function setPipelinePhase(phase, state) {
  const el = document.querySelector(`.pipe-step[data-phase="${phase}"]`);
  if (el) {
    el.classList.remove('active', 'done', 'error');
    el.classList.add(state);
  }
}

/**
 * Animate the pipeline steps one by one, then settle on done/error.
 * @param {boolean} success — whether compilation succeeded
 */
function animatePipeline(success) {
  resetPipeline();

  let i = 0;
  const interval = setInterval(() => {
    if (i > 0) setPipelinePhase(PIPE_PHASES[i - 1], 'done');
    if (i < PIPE_PHASES.length) {
      setPipelinePhase(PIPE_PHASES[i], 'active');
      i++;
    } else {
      clearInterval(interval);
      // Mark all as done or last as error
      PIPE_PHASES.forEach((p, idx) => {
        if (!success && idx === PIPE_PHASES.length - 1) {
          setPipelinePhase(p, 'error');
        } else {
          setPipelinePhase(p, 'done');
        }
      });
    }
  }, 180);
}

/* ══════════════════════════════════════════════════════════════════════════
   Compile
   ══════════════════════════════════════════════════════════════════════════ */
btnCompile.addEventListener('click', doCompile);

async function doCompile() {
  const source = editor.value.trim();
  if (!source) {
    showStatus('Please enter some source code first.', 'warn');
    return;
  }

  setLoading(true);
  clearOutputs();
  hideStatus();
  resetPipeline();
  setGlobalStatus('running', 'Compiling…');
  outputMeta.textContent = '';

  try {
    const res  = await fetch('/compile', {
      method:  'POST',
      headers: { 'Content-Type': 'application/json' },
      body:    JSON.stringify({ source })
    });

    const data = await res.json();

    if (data.error) {
      animatePipeline(false);
      showStatus('⚠  ' + data.error, 'error');
      setGlobalStatus('err', 'Error');
      renderOutput('panel-lexer', data.error);
    } else {
      const isOk = data.status !== 'error';
      animatePipeline(isOk);

      renderOutput('panel-lexer',     data.lexer     || '(no lexer output)');
      renderOutput('panel-symtable',  data.symtable  || '(no symbol table)');
      renderOutput('panel-semantic',  buildSemanticText(data));
      renderOutput('panel-tac',       data.tac       || '(no TAC generated)');
      renderOutput('panel-optimized', data.optimized || '(no optimized TAC)');

      // Update badges
      updateBadge('badge-lexer',    countLines(data.lexer));
      updateBadge('badge-tac',      countNonEmptyLines(data.tac));
      updateSemanticBadge(data);

      // Meta info
      const now = new Date();
      outputMeta.textContent = `Compiled at ${now.toLocaleTimeString()}`;

      if (isOk) {
        showStatus('✓  Compilation successful!', 'success');
        setGlobalStatus('ok', 'Success');
      } else {
        showStatus('✗  Compilation finished with errors — see Semantic tab.', 'error');
        setGlobalStatus('err', 'Errors found');
        // Auto-switch to semantic tab if there are errors
        const semTab = document.getElementById('tab-btn-semantic');
        if (semTab) semTab.click();
      }
    }
  } catch (err) {
    animatePipeline(false);
    showStatus('Network error: ' + err.message, 'error');
    setGlobalStatus('err', 'Network error');
  } finally {
    setLoading(false);
  }
}

/* ══════════════════════════════════════════════════════════════════════════
   Rendering helpers
   ══════════════════════════════════════════════════════════════════════════ */

/**
 * Render output text into a panel with syntax highlighting.
 */
function renderOutput(id, text) {
  const box = document.getElementById(id);
  if (!box) return;
  box.innerHTML = highlight(escapeHtml(text));
}

/**
 * Apply span-based syntax highlighting to already-escaped HTML text.
 */
function highlight(html) {
  return html
    // Errors (red, bold)
    .replace(/(Semantic Error[^<\n]*)/g,        '<span class="hl-err">$1</span>')
    .replace(/(Lexer Error[^<\n]*)/g,           '<span class="hl-err">$1</span>')
    .replace(/(Syntax Error[^<\n]*)/g,          '<span class="hl-err">$1</span>')
    .replace(/(Code-gen error[^<\n]*)/g,        '<span class="hl-err">$1</span>')

    // Warnings (yellow)
    .replace(/(Semantic Warning[^<\n]*)/g,      '<span class="hl-warn">$1</span>')
    .replace(/(Optimizer Warning[^<\n]*)/g,     '<span class="hl-warn">$1</span>')

    // Parser messages (cyan)
    .replace(/(\[Parser\][^<\n]*)/g,            '<span class="hl-info">$1</span>')

    // Optimizer messages (purple)
    .replace(/(\[Optimizer\][^<\n]*)/g,         '<span class="hl-opt">$1</span>')

    // Labels in TAC (orange, bold)
    .replace(/(L\d+:)/g,                        '<span class="hl-label">$1</span>')

    // Success markers (green)
    .replace(/(✓[^<\n]*)/g,                    '<span class="hl-ok">$1</span>')
    .replace(/(Compilation successful[^<\n]*)/g,'<span class="hl-ok">$1</span>')

    // Box-drawing characters (table borders) — always keep readable
    .replace(/([╔═╦╣╚╩╗╝╠╬║╪╡╤╧╨╥┬┴├│─┤┌┐└┘┼][^\n]*)/g, '<span class="hl-dimmed">$1</span>');
}

function buildSemanticText(data) {
  let out = '';
  if (data.stderr) out += data.stderr.trim() + '\n';
  if (data.semantic) out += data.semantic.trim();
  if (!out.trim()) out = '✓ No semantic errors or warnings.';
  return out;
}

function escapeHtml(str) {
  return String(str)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');
}

/* ── Badge helpers ──────────────────────────────────────────── */
function countLines(text) {
  if (!text || !text.trim()) return 0;
  return text.trim().split('\n').filter(l => l.trim()).length;
}

function countNonEmptyLines(text) {
  if (!text || !text.trim()) return 0;
  return text.trim().split('\n').filter(l =>
    l.trim() && !l.includes('╔') && !l.includes('╚') && !l.includes('╠') &&
    !l.includes('╩') && !l.trim().startsWith('║') && l.trim() !== '').length;
}

function updateBadge(id, count) {
  const el = document.getElementById(id);
  if (!el) return;
  if (count > 0) {
    el.textContent = count;
    el.hidden = false;
  } else {
    el.hidden = true;
  }
}

function updateSemanticBadge(data) {
  const combined = (data.stderr || '') + (data.semantic || '');
  const errCount = (combined.match(/Semantic Error/g) || []).length
                 + (combined.match(/Syntax Error/g)   || []).length;
  const el = document.getElementById('badge-semantic');
  if (!el) return;
  if (errCount > 0) {
    el.textContent = errCount + (errCount === 1 ? ' err' : ' errs');
    el.hidden = false;
    el.className = 'tab-badge err';
  } else {
    el.hidden = true;
  }
}

/* ══════════════════════════════════════════════════════════════════════════
   UI state helpers
   ══════════════════════════════════════════════════════════════════════════ */
function setLoading(on) {
  btnCompile.disabled = on;
  if (on) {
    btnContent.classList.add('hidden');
    btnSpinner.classList.remove('hidden');
  } else {
    btnContent.classList.remove('hidden');
    btnSpinner.classList.add('hidden');
  }
}

function showStatus(msg, type) {
  statusBar.textContent = msg;
  statusBar.className   = `status-bar ${type}`;
  statusBar.classList.remove('hidden');
}

function hideStatus() {
  statusBar.classList.add('hidden');
}

function clearOutputs() {
  document.querySelectorAll('.output-box').forEach(box => {
    box.textContent = '';
  });
  ['badge-lexer', 'badge-tac', 'badge-semantic'].forEach(id => {
    const el = document.getElementById(id);
    if (el) el.hidden = true;
  });
  outputMeta.textContent = '';
}

function setGlobalStatus(state, text) {
  const dot  = globalPill.querySelector('.status-dot');
  const span = globalPill.querySelector('.status-text');
  dot.className  = `status-dot ${state}`;
  span.textContent = text;
}

/* ══════════════════════════════════════════════════════════════════════════
   Keyboard shortcuts
   ══════════════════════════════════════════════════════════════════════════ */
editor.addEventListener('keydown', e => {
  // Ctrl+Enter / Cmd+Enter → compile
  if ((e.ctrlKey || e.metaKey) && e.key === 'Enter') {
    e.preventDefault();
    btnCompile.click();
  }

  // Tab key → insert 4 spaces (don't lose focus)
  if (e.key === 'Tab') {
    e.preventDefault();
    const start = editor.selectionStart;
    const end   = editor.selectionEnd;
    editor.value = editor.value.substring(0, start) + '    ' + editor.value.substring(end);
    editor.selectionStart = editor.selectionEnd = start + 4;
    updateLineNumbers();
  }
});
