const state = {
  mode: 'pure', // 'pure' | 'ds'
  dsType: 'list', // 'list' | 'stack' | 'queue' | 'tree'
  dsData: [10, 25, 42], // interactive sandbox data
  traceFrames: [], // parsed from [VDS] lines
  traceIndex: -1,
};

const PURE_TEMPLATES = [
  {
    name: 'Olá Mundo (C)',
    filename: 'ola_mundo.c',
    code: `#include <stdio.h>

int main() {
    int n;
    printf("Digite um numero inteiro: ");
    if (scanf("%d", &n) == 1) {
        printf("Voce digitou: %d\\n", n);
        printf("Dobro: %d\\n", n * 2);
    } else {
        printf("Ola, Mundo em C!\\n");
    }
    return 0;
}
`,
  },
  {
    name: 'Vetores e Laços',
    filename: 'vetores.c',
    code: `#include <stdio.h>

int main() {
    int v[5] = {10, 20, 30, 40, 50};
    int soma = 0;

    for (int i = 0; i < 5; i++) {
        soma += v[i];
        printf("v[%d] = %d\\n", i, v[i]);
    }
    printf("Soma total = %d\\n", soma);
    return 0;
}
`,
  },
  {
    name: 'Ponteiros & Malloc',
    filename: 'ponteiros.c',
    code: `#include <stdio.h>
#include <stdlib.h>

int main() {
    int *ptr = (int *)malloc(sizeof(int));
    if (!ptr) return 1;

    *ptr = 99;
    printf("Endereco: %p\\n", (void *)ptr);
    printf("Valor: %d\\n", *ptr);

    free(ptr);
    return 0;
}
`,
  },
];

const DS_TEMPLATES = [
  {
    name: 'Lista Encadeada (Visual)',
    filename: 'lista_encadeada.c',
    dsType: 'list',
    code: `#include <stdio.h>
#include <stdlib.h>
#include "visual_ds.h"

typedef struct No {
    int valor;
    struct No *prox;
} No;

void emitir_lista(No *head, const char *titulo) {
    VDS_BEGIN("list", titulo);
    No *atual = head;
    while (atual != NULL) {
        int next_id = atual->prox ? (int)(long long)atual->prox : -1;
        VDS_NODE((int)(long long)atual, atual->valor, next_id);
        atual = atual->prox;
    }
    VDS_END();
}

No* inserir_inicio(No *head, int v) {
    No *novo = (No *)malloc(sizeof(No));
    novo->valor = v;
    novo->prox = head;
    return novo;
}

int main() {
    No *lista = NULL;
    lista = inserir_inicio(lista, 30);
    emitir_lista(lista, "Inseriu 30");

    lista = inserir_inicio(lista, 20);
    emitir_lista(lista, "Inseriu 20");

    lista = inserir_inicio(lista, 10);
    emitir_lista(lista, "Inseriu 10");

    printf("Lista encadeada criada com sucesso!\\n");
    return 0;
}
`,
  },
  {
    name: 'Pilha Dinâmica (Stack)',
    filename: 'pilha.c',
    dsType: 'stack',
    code: `#include <stdio.h>
#include <stdlib.h>
#include "visual_ds.h"

typedef struct No {
    int valor;
    struct No *prox;
} No;

void emitir_pilha(No *topo, const char *titulo) {
    VDS_BEGIN("stack", titulo);
    No *atual = topo;
    while (atual != NULL) {
        int next_id = atual->prox ? (int)(long long)atual->prox : -1;
        VDS_NODE((int)(long long)atual, atual->valor, next_id);
        atual = atual->prox;
    }
    VDS_END();
}

No* push(No *topo, int v) {
    No *n = (No *)malloc(sizeof(No));
    n->valor = v;
    n->prox = topo;
    return n;
}

int main() {
    No *topo = NULL;
    topo = push(topo, 5);
    emitir_pilha(topo, "Push 5");
    topo = push(topo, 15);
    emitir_pilha(topo, "Push 15");
    topo = push(topo, 25);
    emitir_pilha(topo, "Push 25");

    printf("Topo da pilha: %d\\n", topo->valor);
    return 0;
}
`,
  },
  {
    name: 'Árvore Binária (BST)',
    filename: 'arvore_bst.c',
    dsType: 'tree',
    code: `#include <stdio.h>
#include <stdlib.h>
#include "visual_ds.h"

typedef struct No {
    int valor;
    struct No *esq, *dir;
} No;

No* inserir(No *r, int v) {
    if (!r) {
        No *n = (No *)malloc(sizeof(No));
        n->valor = v;
        n->esq = n->dir = NULL;
        return n;
    }
    if (v < r->valor) r->esq = inserir(r->esq, v);
    else if (v > r->valor) r->dir = inserir(r->dir, v);
    return r;
}

void emitir_nos(No *r) {
    if (!r) return;
    int esq_id = r->esq ? (int)(long long)r->esq : -1;
    int dir_id = r->dir ? (int)(long long)r->dir : -1;
    VDS_TREE_NODE((int)(long long)r, r->valor, esq_id, dir_id);
    emitir_nos(r->esq);
    emitir_nos(r->dir);
}

int main() {
    No *raiz = NULL;
    int vals[] = {50, 30, 70, 20, 40, 60, 80};
    for (int i = 0; i < 7; i++) {
        raiz = inserir(raiz, vals[i]);
    }
    VDS_BEGIN("tree", "Arvore BST Completa");
    emitir_nos(raiz);
    VDS_END();
    printf("Arvore BST construida!\\n");
    return 0;
}
`,
  },
];

const SNIPPETS = {
  printf: 'printf("Valor: %d\\n", x);',
  scanf: 'scanf("%d", &x);',
  for: 'for (int i = 0; i < n; i++) {\n    \n}',
  struct: 'typedef struct No {\n    int valor;\n    struct No *prox;\n} No;',
  malloc: 'No *novo = (No *)malloc(sizeof(No));',
  vds: '#include "visual_ds.h"\n',
};

// DOM Elements
const editor = document.getElementById('code-editor');
const lineNumbers = document.getElementById('line-numbers');
const filenameInput = document.getElementById('filename-input');
const fileList = document.getElementById('file-list');
const templateList = document.getElementById('template-list');
const templatesLabel = document.getElementById('templates-label');
const consoleOutput = document.getElementById('console-output');
const compilerOutput = document.getElementById('compiler-output');
const stdinInput = document.getElementById('stdin-input');
const exeBadge = document.getElementById('exe-badge');
const dsPanel = document.getElementById('ds-panel');
const dsTypeSelect = document.getElementById('ds-type-select');
const dsValueInput = document.getElementById('ds-value-input');
const dsSvg = document.getElementById('ds-svg');
const dsMemoryList = document.getElementById('ds-memory-list');
const dsStepCounter = document.getElementById('ds-step-counter');
const dsPrevStep = document.getElementById('ds-prev-step');
const dsNextStep = document.getElementById('ds-next-step');

// Line numbers & Tab support
function updateLineNumbers() {
  const lines = editor.value.split('\n').length;
  lineNumbers.innerHTML = Array.from({ length: lines }, (_, i) => i + 1).join('<br>');
}

editor.addEventListener('input', updateLineNumbers);
editor.addEventListener('scroll', () => {
  lineNumbers.scrollTop = editor.scrollTop;
});

editor.addEventListener('keydown', (e) => {
  if (e.key === 'Tab') {
    e.preventDefault();
    const start = editor.selectionStart;
    const end = editor.selectionEnd;
    editor.value = editor.value.substring(0, start) + '    ' + editor.value.substring(end);
    editor.selectionStart = editor.selectionEnd = start + 4;
    updateLineNumbers();
  }
  if (e.ctrlKey && e.key === 'Enter') {
    e.preventDefault();
    compileAndRun(true);
  }
});

// Mode switching
function setMode(mode) {
  state.mode = mode;
  document.getElementById('btn-mode-pure').classList.toggle('active', mode === 'pure');
  document.getElementById('btn-mode-ds').classList.toggle('active', mode === 'ds');
  dsPanel.classList.toggle('hidden', mode !== 'ds');
  document.querySelectorAll('.ds-only').forEach(el => el.classList.toggle('hidden', mode !== 'ds'));
  templatesLabel.textContent = mode === 'ds' ? 'Templates Estrutura de Dados' : 'Templates C Pura';
  renderTemplates();
  if (mode === 'ds') {
    renderDs();
  }
}

document.getElementById('btn-mode-pure').addEventListener('click', () => setMode('pure'));
document.getElementById('btn-mode-ds').addEventListener('click', () => setMode('ds'));

// Tabs
document.querySelectorAll('.tab-btn').forEach(btn => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('.tab-btn').forEach(b => b.classList.remove('active'));
    document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
    btn.classList.add('active');
    document.getElementById(`tab-${btn.dataset.tab}`).classList.add('active');
  });
});

// Snippets
document.querySelectorAll('.chip[data-snippet]').forEach(chip => {
  chip.addEventListener('click', () => {
    const text = SNIPPETS[chip.dataset.snippet] || '';
    const start = editor.selectionStart;
    editor.value = editor.value.substring(0, start) + text + editor.value.substring(editor.selectionEnd);
    editor.focus();
    updateLineNumbers();
  });
});

// Files & Templates
async function loadFiles() {
  try {
    const res = await fetch('/api/files');
    const data = await res.json();
    fileList.innerHTML = '';
    (data.files || []).forEach(f => {
      const li = document.createElement('li');
      li.textContent = f;
      li.addEventListener('click', async () => {
        const r = await fetch(`/api/files/${encodeURIComponent(f)}`);
        const d = await r.json();
        if (d.content !== undefined) {
          filenameInput.value = d.name;
          editor.value = d.content;
          updateLineNumbers();
        }
      });
      fileList.appendChild(li);
    });
  } catch (e) {
    console.error(e);
  }
}

function renderTemplates() {
  const list = state.mode === 'ds' ? DS_TEMPLATES : PURE_TEMPLATES;
  templateList.innerHTML = '';
  list.forEach(tpl => {
    const li = document.createElement('li');
    li.textContent = tpl.name;
    li.addEventListener('click', () => {
      filenameInput.value = tpl.filename;
      editor.value = tpl.code;
      updateLineNumbers();
      if (tpl.dsType) {
        state.dsType = tpl.dsType;
        dsTypeSelect.value = tpl.dsType;
        renderDs();
      }
    });
    templateList.appendChild(li);
  });
}

document.getElementById('btn-new-file').addEventListener('click', () => {
  filenameInput.value = 'novo_programa.c';
  editor.value = '#include <stdio.h>\n\nint main() {\n    \n    return 0;\n}\n';
  updateLineNumbers();
});

document.getElementById('btn-save').addEventListener('click', async () => {
  const res = await fetch('/api/files', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ name: filenameInput.value, content: editor.value }),
  });
  const data = await res.json();
  if (data.ok) {
    filenameInput.value = data.name;
    loadFiles();
    consoleOutput.textContent = `Arquivo "${data.name}" salvo em projects/.`;
  }
});

// Compile & Run
async function compileAndRun(run) {
  consoleOutput.textContent = run ? 'Compilando e executando...' : 'Compilando...';
  exeBadge.classList.add('hidden');

  const res = await fetch('/api/compile', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({
      filename: filenameInput.value,
      code: editor.value,
      stdin: stdinInput.value,
      run,
    }),
  });

  const data = await res.json();
  if (!data.compiled) {
    compilerOutput.textContent = data.compileStderr || 'Erro desconhecido na compilação.';
    consoleOutput.textContent = 'Falha na compilação. Veja a aba "Compilador (GCC)".';
    document.querySelector('.tab-btn[data-tab="compiler"]').click();
    return;
  }

  compilerOutput.textContent =
    `Compilado com sucesso em ${data.compileTimeMs}ms!\nExecutável gerado: ${data.exePath}\n` +
    (data.compileStderr ? `\nAvisos:\n${data.compileStderr}` : '');

  exeBadge.textContent = `EXE: ${data.exeName}`;
  exeBadge.classList.remove('hidden');

  if (run && data.runResult) {
    const rawOut = data.runResult.stdout || '';
    const { cleanOut, frames } = parseVdsTrace(rawOut);
    consoleOutput.textContent =
      (cleanOut || '(sem saída)') +
      (data.runResult.stderr ? `\n[stderr]\n${data.runResult.stderr}` : '') +
      `\n\n[Processo finalizado com código ${data.runResult.code} em ${data.runResult.durationMs}ms]`;

    document.querySelector('.tab-btn[data-tab="output"]').click();

    if (frames.length > 0) {
      state.traceFrames = frames;
      state.traceIndex = frames.length - 1;
      if (state.mode !== 'ds') setMode('ds');
      updatePlaybackControls();
      renderTraceFrame(frames[state.traceIndex]);
    }
  } else {
    consoleOutput.textContent = `Executável "${data.exeName}" gerado com sucesso em build/.`;
  }
}

document.getElementById('btn-compile').addEventListener('click', () => compileAndRun(false));
document.getElementById('btn-run').addEventListener('click', () => compileAndRun(true));

// Parse [VDS] trace lines from C stdout
function parseVdsTrace(stdout) {
  const lines = stdout.split(/\r?\n/);
  const cleanLines = [];
  const frames = [];
  let currentFrame = null;

  for (const line of lines) {
    if (line.startsWith('[VDS]')) {
      try {
        const evt = JSON.parse(line.slice(5));
        if (evt.event === 'begin') {
          currentFrame = { type: evt.type, title: evt.title, nodes: [] };
        } else if (evt.event === 'node' || evt.event === 'tree_node') {
          if (currentFrame) currentFrame.nodes.push(evt);
        } else if (evt.event === 'end') {
          if (currentFrame) frames.push(currentFrame);
          currentFrame = null;
        }
      } catch (_) {}
    } else {
      cleanLines.push(line);
    }
  }

  return { cleanOut: cleanLines.join('\n').trim(), frames };
}

function updatePlaybackControls() {
  const total = state.traceFrames.length;
  dsStepCounter.textContent = total > 0 ? `${state.traceIndex + 1} / ${total}` : '0 / 0';
  dsPrevStep.disabled = state.traceIndex <= 0;
  dsNextStep.disabled = state.traceIndex >= total - 1;
}

dsPrevStep.addEventListener('click', () => {
  if (state.traceIndex > 0) {
    state.traceIndex--;
    updatePlaybackControls();
    renderTraceFrame(state.traceFrames[state.traceIndex]);
  }
});

dsNextStep.addEventListener('click', () => {
  if (state.traceIndex < state.traceFrames.length - 1) {
    state.traceIndex++;
    updatePlaybackControls();
    renderTraceFrame(state.traceFrames[state.traceIndex]);
  }
});

// Interactive DS Sandbox Controls
dsTypeSelect.addEventListener('change', () => {
  state.dsType = dsTypeSelect.value;
  state.traceFrames = [];
  state.traceIndex = -1;
  updatePlaybackControls();
  renderDs();
});

document.getElementById('ds-btn-insert').addEventListener('click', () => {
  const val = parseInt(dsValueInput.value, 10);
  if (Number.isNaN(val)) return;
  state.traceFrames = [];
  state.dsData.push(val);
  dsValueInput.value = '';
  renderDs();
});

document.getElementById('ds-btn-remove').addEventListener('click', () => {
  if (state.dsData.length === 0) return;
  state.traceFrames = [];
  if (state.dsType === 'queue') state.dsData.shift();
  else state.dsData.pop();
  renderDs();
});

document.getElementById('ds-btn-clear').addEventListener('click', () => {
  state.traceFrames = [];
  state.dsData = [];
  updatePlaybackControls();
  renderDs();
});

// SVG Rendering
function renderTraceFrame(frame) {
  if (!frame) return;
  dsTypeSelect.value = frame.type;
  state.dsType = frame.type;
  if (frame.type === 'tree') {
    renderTreeNodes(frame.nodes, frame.title);
  } else {
    const values = frame.nodes.map(n => n.value);
    renderLinearDs(frame.type, values, frame.title);
  }
}

function renderDs() {
  if (state.dsType === 'tree') {
    // Build simple BST from state.dsData
    const nodes = [];
    let root = null;
    function insert(node, val, id) {
      if (!node) return { id, value: val, left: -1, right: -1, _l: null, _r: null };
      if (val < node.value) {
        node._l = insert(node._l, val, id);
        node.left = node._l.id;
      } else {
        node._r = insert(node._r, val, id);
        node.right = node._r.id;
      }
      return node;
    }
    state.dsData.forEach((v, i) => { root = insert(root, v, i + 1); });
    function collect(n) {
      if (!n) return;
      nodes.push({ id: n.id, value: n.value, left: n.left, right: n.right });
      collect(n._l);
      collect(n._r);
    }
    collect(root);
    renderTreeNodes(nodes, 'Árvore BST (Simulação)');
  } else {
    renderLinearDs(state.dsType, state.dsData, 'Simulação Interativa');
  }
}

function renderLinearDs(type, values, title) {
  dsSvg.innerHTML = '';
  dsMemoryList.innerHTML = '';

  const label = document.createElementNS('http://www.w3.org/2000/svg', 'text');
  label.setAttribute('x', '16');
  label.setAttribute('y', '24');
  label.setAttribute('fill', '#8b949e');
  label.setAttribute('font-size', '12');
  label.textContent = title || type.toUpperCase();
  dsSvg.appendChild(label);

  if (values.length === 0) {
    const empty = document.createElementNS('http://www.w3.org/2000/svg', 'text');
    empty.setAttribute('x', '300');
    empty.setAttribute('y', '180');
    empty.setAttribute('text-anchor', 'middle');
    empty.setAttribute('fill', '#4b5563');
    empty.textContent = 'Estrutura vazia (NULL)';
    dsSvg.appendChild(empty);
    dsMemoryList.innerHTML = '<span class="muted">Nenhum nó alocado.</span>';
    return;
  }

  values.forEach((val, i) => {
    const x = type === 'stack' ? 250 : 30 + i * 105;
    const y = type === 'stack' ? 290 - i * 54 : 150;
    const w = type === 'stack' ? 100 : 72;
    const h = 42;

    const rect = document.createElementNS('http://www.w3.org/2000/svg', 'rect');
    rect.setAttribute('x', x);
    rect.setAttribute('y', y);
    rect.setAttribute('width', w);
    rect.setAttribute('height', h);
    rect.setAttribute('rx', '8');
    rect.setAttribute('fill', '#1e2430');
    rect.setAttribute('stroke', '#3b82f6');
    rect.setAttribute('stroke-width', '2');
    dsSvg.appendChild(rect);

    const txt = document.createElementNS('http://www.w3.org/2000/svg', 'text');
    txt.setAttribute('x', x + w / 2);
    txt.setAttribute('y', y + h / 2 + 5);
    txt.setAttribute('text-anchor', 'middle');
    txt.setAttribute('fill', '#e6edf3');
    txt.setAttribute('font-size', '14');
    txt.setAttribute('font-weight', 'bold');
    txt.textContent = val;
    dsSvg.appendChild(txt);

    if (type !== 'stack' && i < values.length - 1) {
      const line = document.createElementNS('http://www.w3.org/2000/svg', 'line');
      line.setAttribute('x1', x + w);
      line.setAttribute('y1', y + h / 2);
      line.setAttribute('x2', x + 105);
      line.setAttribute('y2', y + h / 2);
      line.setAttribute('stroke', '#22c55e');
      line.setAttribute('stroke-width', '2');
      dsSvg.appendChild(line);
    }

    const card = document.createElement('div');
    card.className = 'mem-card';
    card.textContent = `No[${i}] val=${val} -> ${i < values.length - 1 ? `No[${i + 1}]` : 'NULL'}`;
    dsMemoryList.appendChild(card);
  });
}

function renderTreeNodes(nodes, title) {
  dsSvg.innerHTML = '';
  dsMemoryList.innerHTML = '';

  const label = document.createElementNS('http://www.w3.org/2000/svg', 'text');
  label.setAttribute('x', '16');
  label.setAttribute('y', '24');
  label.setAttribute('fill', '#8b949e');
  label.setAttribute('font-size', '12');
  label.textContent = title || 'Árvore Binária';
  dsSvg.appendChild(label);

  if (!nodes.length) return;
  const byId = new Map(nodes.map(n => [n.id, n]));
  const root = nodes[0];

  function draw(node, x, y, dx) {
    if (!node) return;
    if (node.left !== -1 && byId.has(node.left)) {
      const ln = byId.get(node.left);
      drawLine(x, y, x - dx, y + 68);
      draw(ln, x - dx, y + 68, dx * 0.55);
    }
    if (node.right !== -1 && byId.has(node.right)) {
      const rn = byId.get(node.right);
      drawLine(x, y, x + dx, y + 68);
      draw(rn, x + dx, y + 68, dx * 0.55);
    }

    const c = document.createElementNS('http://www.w3.org/2000/svg', 'circle');
    c.setAttribute('cx', x);
    c.setAttribute('cy', y);
    c.setAttribute('r', '20');
    c.setAttribute('fill', '#1e2430');
    c.setAttribute('stroke', '#3b82f6');
    c.setAttribute('stroke-width', '2');
    dsSvg.appendChild(c);

    const t = document.createElementNS('http://www.w3.org/2000/svg', 'text');
    t.setAttribute('x', x);
    t.setAttribute('y', y + 5);
    t.setAttribute('text-anchor', 'middle');
    t.setAttribute('fill', '#e6edf3');
    t.setAttribute('font-size', '13');
    t.setAttribute('font-weight', 'bold');
    t.textContent = node.value;
    dsSvg.appendChild(t);
  }

  function drawLine(x1, y1, x2, y2) {
    const l = document.createElementNS('http://www.w3.org/2000/svg', 'line');
    l.setAttribute('x1', x1);
    l.setAttribute('y1', y1);
    l.setAttribute('x2', x2);
    l.setAttribute('y2', y2);
    l.setAttribute('stroke', '#4b5563');
    l.setAttribute('stroke-width', '2');
    dsSvg.appendChild(l);
  }

  draw(root, 300, 60, 120);

  nodes.forEach(n => {
    const card = document.createElement('div');
    card.className = 'mem-card';
    card.textContent = `val=${n.value} (L:${n.left !== -1 ? 'ok' : 'NULL'}, R:${n.right !== -1 ? 'ok' : 'NULL'})`;
    dsMemoryList.appendChild(card);
  });
}

// Init
editor.value = PURE_TEMPLATES[0].code;
updateLineNumbers();
renderTemplates();
loadFiles();
