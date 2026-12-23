#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* IDs de Controles */
#define ID_TAB_CLASSIC     100
#define ID_TAB_VISUAL      101
#define ID_BTN_MODE_PURE   102
#define ID_BTN_MODE_DS     103
#define ID_BTN_OPEN        104
#define ID_BTN_SAVE        105
#define ID_BTN_COMPILE     106
#define ID_BTN_RUN         107

#define ID_EDIT_CODE       108
#define ID_EDIT_OUTPUT     109
#define ID_EDIT_STDIN      110

#define ID_COMBO_DS        111
#define ID_EDIT_DS_VAL     112
#define ID_BTN_DS_INS      113
#define ID_BTN_DS_REM      114
#define ID_BTN_DS_CLR      115
#define ID_DS_CANVAS       116

/* Controles do Modo Visual (Blocos) */
#define ID_LIST_PALETTE    120
#define ID_BTN_BLK_ADD     121
#define ID_EDIT_BLK_P1     122
#define ID_EDIT_BLK_P2     123
#define ID_BTN_BLK_APPLY   124
#define ID_BTN_BLK_UP      125
#define ID_BTN_BLK_DOWN    126
#define ID_BTN_BLK_DEL     127
#define ID_BTN_BLK_CLR     128
#define ID_BLK_CANVAS      129
#define ID_COMBO_BLK_TYPE  130

#define TAB_CLASSIC 0
#define TAB_VISUAL  1

#define MODE_PURE 0
#define MODE_DS   1

#define DS_LIST  0
#define DS_STACK 1
#define DS_QUEUE 2
#define DS_TREE  3

#define MAX_NODES  64
#define MAX_BLOCKS 128

/* Paleta 2010s (Visual Studio 2012/2015 + Metro Flat UI) */
#define COL_BG_APP       RGB(34, 35, 38)
#define COL_BG_HEADER    RGB(45, 46, 50)
#define COL_BG_EDITOR    RGB(26, 27, 30)
#define COL_BG_PANEL     RGB(42, 43, 47)
#define COL_BORDER       RGB(65, 67, 72)
#define COL_TEXT         RGB(242, 244, 248)
#define COL_TEXT_MUTED   RGB(165, 170, 180)
#define COL_ACCENT_BLUE  RGB(0, 122, 204)
#define COL_ACCENT_GREEN RGB(22, 163, 74)
#define COL_ACCENT_RED   RGB(202, 52, 51)
#define COL_BTN_IDLE     RGB(60, 62, 68)
#define COL_BTN_PRESSED  RGB(0, 95, 160)

typedef enum {
    BLK_STRUCT_DEF = 0,
    BLK_VAR,
    BLK_ASSIGN,
    BLK_PRINTF,
    BLK_SCANF,
    BLK_IF,
    BLK_ELSE,
    BLK_FOR,
    BLK_WHILE,
    BLK_END_BLOCK,
    BLK_DS_INIT,
    BLK_DS_INSERT,
    BLK_DS_REMOVE,
    BLK_DS_SEARCH,
    BLK_DS_PRINT,
    BLK_DS_EMIT_VDS,
    BLK_COUNT
} BlockType;

typedef struct {
    BlockType type;
    char p1[64];
    char p2[64];
    char p3[64];
} VisualBlock;

typedef struct {
    BlockType type;
    const char *label;
    const char *defP1;
    const char *defP2;
    const char *defP3;
    int isDS;
    COLORREF color;
} BlockDef;

static const BlockDef BLOCK_DEFS[BLK_COUNT] = {
    { BLK_STRUCT_DEF,  "[C] Criar Struct",        "Aluno",         "int id; float nota;", "",      0, RGB(124, 58, 237) },
    { BLK_VAR,         "[C] Variavel (Tipada)",   "x",             "10",                  "int",   0, RGB(0, 122, 204)  },
    { BLK_ASSIGN,      "[C] Atribuir (x = ...)",  "x",             "x + 1",               "",      0, RGB(0, 122, 204)  },
    { BLK_PRINTF,      "[C] Imprimir (printf)",   "Valor: %d\\n",  "x",                   "",      0, RGB(22, 163, 74)  },
    { BLK_SCANF,       "[C] Ler (scanf)",         "%d",            "&x",                  "",      0, RGB(22, 163, 74)  },
    { BLK_IF,          "[C] Se (if)",             "x > 5",         "",                    "",      0, RGB(217, 119, 6)  },
    { BLK_ELSE,        "[C] Senao (else)",        "",              "",                    "",      0, RGB(217, 119, 6)  },
    { BLK_FOR,         "[C] Para (for)",          "i",             "5",                   "",      0, RGB(217, 119, 6)  },
    { BLK_WHILE,       "[C] Enquanto (while)",    "x > 0",         "",                    "",      0, RGB(217, 119, 6)  },
    { BLK_END_BLOCK,   "[C] Fim do Bloco }",      "",              "",                    "",      0, RGB(100, 116, 139)},

    { BLK_DS_INIT,     "[ED] Criar Estrutura",    "minha_lista",   "",                    "Lista", 1, RGB(124, 58, 237) },
    { BLK_DS_INSERT,   "[ED] Inserir No",         "42",            "",                    "",      1, RGB(124, 58, 237) },
    { BLK_DS_REMOVE,   "[ED] Remover No",         "",              "",                    "",      1, RGB(190, 40, 65)  },
    { BLK_DS_SEARCH,   "[ED] Buscar Valor",       "42",            "",                    "",      1, RGB(14, 140, 155) },
    { BLK_DS_PRINT,    "[ED] Imprimir Estrutura", "",              "",                    "",      1, RGB(22, 163, 74)  },
    { BLK_DS_EMIT_VDS, "[ED] Desenhar no Painel", "Visualizacao",  "",                    "",      1, RGB(217, 119, 6)  },
};

static const char *NATIVE_TYPES[] = { "int", "float", "double", "char" };
static const char *VALID_DS_TYPES[] = { "Lista", "Pilha", "Fila", "Arvore" };

static int g_uiTab = TAB_CLASSIC;
static int g_mode = MODE_PURE;
static int g_dsType = DS_LIST;
static int g_dsValues[MAX_NODES];
static int g_dsCount = 3;

static VisualBlock g_blocks[MAX_BLOCKS];
static int g_blockCount = 0;
static int g_selectedBlock = -1;
static int g_paletteMap[BLK_COUNT];
static int g_paletteCount = 0;

/* Estado de Drag & Drop (Blocos, Paleta e Estrutura de Dados) */
static int g_dragBlkIdx = -1;
static int g_dropBlkTarget = -1;
static int g_dragBlkX = 0;
static int g_dragBlkY = 0;
static int g_hoverBlkIdx = -1;

static int g_palDragActive = 0;
static int g_palDragIdx = -1;
static POINT g_palDragStart = {0, 0};
static POINT g_palDragCanvasPt = {-1, -1};

static int g_dsDragIdx = -1;
static int g_dsDropIdx = -1;
static POINT g_dsDragPos = {0, 0};

static HWND hMainWnd;
static HWND hTabClassic, hTabVisual, hBtnPure, hBtnDS, hBtnOpen, hBtnSave, hBtnCompile, hBtnRun;
static HWND hEditCode, hEditOutput, hEditStdin, hLabelStdin, hLabelOut;
static HWND hComboDS, hEditDsVal, hBtnDsIns, hBtnDsRem, hBtnDsClr, hDsCanvas;
static HWND hListPalette, hBtnBlkAdd, hLabelType, hComboBlkType, hLabelP1, hEditBlkP1, hLabelP2, hEditBlkP2;
static HWND hBtnBlkApply, hBtnBlkUp, hBtnBlkDown, hBtnBlkDel, hBtnBlkClr, hBlkCanvas;
static WNDPROC g_origPaletteProc = NULL;
static HFONT hFontMono, hFontUI, hFontTitle, hFontSmall;
static HBRUSH hBrApp, hBrEditor, hBrPanel;
static char g_currentFile[MAX_PATH] = "projects\\programa.c";
static char g_statusText[256] = "Pronto | GCC MinGW-W64 | Arraste blocos ou estruturas para reorganizar";

static const char *DEFAULT_PURE_CODE =
    "#include <stdio.h>\r\n\r\n"
    "int main() {\r\n"
    "    int n;\r\n"
    "    printf(\"Digite um numero: \");\r\n"
    "    if (scanf(\"%d\", &n) == 1) {\r\n"
    "        printf(\"Dobro = %d\\n\", n * 2);\r\n"
    "    } else {\r\n"
    "        printf(\"Ola, Mundo em C!\\n\");\r\n"
    "    }\r\n"
    "    return 0;\r\n"
    "}\r\n";

static const char *DEFAULT_DS_CODE =
    "#include <stdio.h>\r\n"
    "#include <stdlib.h>\r\n"
    "#include \"visual_ds.h\"\r\n\r\n"
    "typedef struct No {\r\n"
    "    int valor;\r\n"
    "    struct No *prox;\r\n"
    "} No;\r\n\r\n"
    "int main() {\r\n"
    "    VDS_BEGIN(\"list\", \"Lista Encadeada\");\r\n"
    "    VDS_NODE(1, 10, 2);\r\n"
    "    VDS_NODE(2, 25, 3);\r\n"
    "    VDS_NODE(3, 42, -1);\r\n"
    "    VDS_END();\r\n"
    "    printf(\"Estrutura emitida para o visualizador!\\n\");\r\n"
    "    return 0;\r\n"
    "}\r\n";

void UpdateStatus(HWND hwnd, const char *msg) {
    snprintf(g_statusText, sizeof(g_statusText), "%s", msg);
    RECT rc;
    GetClientRect(hwnd, &rc);
    rc.top = rc.bottom - 26;
    InvalidateRect(hwnd, &rc, FALSE);
}

void AppendOutput(const char *text) {
    SetWindowTextA(hEditOutput, text);
}

int DsTypeFromString(const char *s) {
    if (!s) return DS_LIST;
    if (strcmp(s, "Pilha") == 0) return DS_STACK;
    if (strcmp(s, "Fila") == 0) return DS_QUEUE;
    if (strcmp(s, "Arvore") == 0) return DS_TREE;
    return DS_LIST;
}

void PopulateTypeComboForBlock(int idx) {
    SendMessageA(hComboBlkType, CB_RESETCONTENT, 0, 0);
    if (idx < 0 || idx >= g_blockCount) {
        EnableWindow(hComboBlkType, FALSE);
        return;
    }

    VisualBlock *b = &g_blocks[idx];
    if (b->type == BLK_VAR) {
        EnableWindow(hComboBlkType, TRUE);
        int sel = 0, count = 0;
        for (int i = 0; i < 4; i++) {
            SendMessageA(hComboBlkType, CB_ADDSTRING, 0, (LPARAM)NATIVE_TYPES[i]);
            if (strcmp(b->p3, NATIVE_TYPES[i]) == 0) sel = count;
            count++;
        }
        for (int i = 0; i < idx; i++) {
            if (g_blocks[i].type == BLK_STRUCT_DEF && g_blocks[i].p1[0]) {
                char st[80];
                snprintf(st, sizeof(st), "struct %s", g_blocks[i].p1);
                SendMessageA(hComboBlkType, CB_ADDSTRING, 0, (LPARAM)st);
                if (strcmp(b->p3, st) == 0) sel = count;
                count++;
            }
        }
        SendMessageA(hComboBlkType, CB_SETCURSEL, sel, 0);
    } else if (b->type == BLK_DS_INIT) {
        EnableWindow(hComboBlkType, TRUE);
        int sel = 0;
        for (int i = 0; i < 4; i++) {
            SendMessageA(hComboBlkType, CB_ADDSTRING, 0, (LPARAM)VALID_DS_TYPES[i]);
            if (strcmp(b->p3, VALID_DS_TYPES[i]) == 0) sel = i;
        }
        SendMessageA(hComboBlkType, CB_SETCURSEL, sel, 0);
    } else {
        EnableWindow(hComboBlkType, FALSE);
    }
}

void PopulatePalette(void) {
    SendMessageA(hListPalette, LB_RESETCONTENT, 0, 0);
    g_paletteCount = 0;
    for (int i = 0; i < BLK_COUNT; i++) {
        if (g_mode == MODE_PURE && BLOCK_DEFS[i].isDS) continue;
        g_paletteMap[g_paletteCount++] = i;
        SendMessageA(hListPalette, LB_ADDSTRING, 0, (LPARAM)BLOCK_DEFS[i].label);
    }
    if (g_paletteCount > 0) SendMessageA(hListPalette, LB_SETCURSEL, 0, 0);
}

void LoadDefaultBlocksForMode(void) {
    g_blockCount = 0;
    g_selectedBlock = -1;
    if (g_mode == MODE_PURE) {
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_STRUCT_DEF, "Ponto", "int x; int y;", "" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_VAR, "x", "10", "int" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_FOR, "i", "3", "" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_PRINTF, "Iteracao %d: x=%d\\n", "i, x", "" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_ASSIGN, "x", "x + 5", "" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_END_BLOCK, "", "", "" };
    } else {
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_DS_INIT, "minha_lista", "", "Lista" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_DS_INSERT, "10", "", "" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_DS_INSERT, "25", "", "" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_DS_INSERT, "42", "", "" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_DS_PRINT, "", "", "" };
        g_blocks[g_blockCount++] = (VisualBlock){ BLK_DS_EMIT_VDS, "Lista Gerada por Blocos", "", "" };
    }
}

void GenerateCodeFromBlocks(void) {
    char *buf = (char *)malloc(65536);
    if (!buf) return;
    buf[0] = '\0';

    int usesDS = 0;
    for (int i = 0; i < g_blockCount; i++) {
        if (BLOCK_DEFS[g_blocks[i].type].isDS) { usesDS = 1; break; }
    }

    strcat(buf, "#include <stdio.h>\r\n#include <stdlib.h>\r\n\r\n");

    for (int i = 0; i < g_blockCount; i++) {
        if (g_blocks[i].type == BLK_STRUCT_DEF && g_blocks[i].p1[0]) {
            char st[256];
            snprintf(st, sizeof(st), "struct %s { %s };\r\n", g_blocks[i].p1, g_blocks[i].p2[0] ? g_blocks[i].p2 : "int valor;");
            strcat(buf, st);
        }
    }

    if (usesDS) {
        strcat(buf, "#include \"visual_ds.h\"\r\n\r\n"
                    "typedef struct No {\r\n"
                    "    int valor;\r\n"
                    "    struct No *prox;\r\n"
                    "} No;\r\n\r\n"
                    "No* ds_inserir(No *head, int v, int is_stack) {\r\n"
                    "    No *novo = (No *)malloc(sizeof(No));\r\n"
                    "    novo->valor = v;\r\n"
                    "    if (is_stack || !head) { novo->prox = head; return novo; }\r\n"
                    "    No *p = head; while (p->prox) p = p->prox;\r\n"
                    "    novo->prox = NULL; p->prox = novo; return head;\r\n"
                    "}\r\n\r\n"
                    "No* ds_remover(No *head, int is_queue) {\r\n"
                    "    if (!head) return NULL;\r\n"
                    "    if (is_queue || !head->prox) { No *n = head->prox; free(head); return n; }\r\n"
                    "    No *p = head; while (p->prox->prox) p = p->prox;\r\n"
                    "    free(p->prox); p->prox = NULL; return head;\r\n"
                    "}\r\n\r\n"
                    "void ds_imprimir(No *head) {\r\n"
                    "    No *p = head; printf(\"Estrutura: \");\r\n"
                    "    while (p) { printf(\"[%d] -> \", p->valor); p = p->prox; }\r\n"
                    "    printf(\"NULL\\n\");\r\n"
                    "}\r\n\r\n"
                    "void ds_emitir(No *head, const char *tipo, const char *titulo) {\r\n"
                    "    VDS_BEGIN(tipo, titulo);\r\n"
                    "    No *p = head;\r\n"
                    "    while (p) {\r\n"
                    "        int nid = p->prox ? (int)(long long)p->prox : -1;\r\n"
                    "        VDS_NODE((int)(long long)p, p->valor, nid);\r\n"
                    "        p = p->prox;\r\n"
                    "    }\r\n"
                    "    VDS_END();\r\n"
                    "}\r\n");
    }

    strcat(buf, "\r\nint main() {\r\n");
    if (usesDS) strcat(buf, "    No *ds_head = NULL;\r\n");

    int indent = 1;
    int activeDsType = g_dsType;

    for (int i = 0; i < g_blockCount; i++) {
        VisualBlock *b = &g_blocks[i];
        if (b->type == BLK_STRUCT_DEF) continue;
        if (b->type == BLK_END_BLOCK || b->type == BLK_ELSE) {
            if (indent > 1) indent--;
        }

        char pad[32] = "";
        for (int k = 0; k < indent && k < 7; k++) strcat(pad, "    ");

        if (b->type == BLK_DS_INIT) activeDsType = DsTypeFromString(b->p3);

        const char *dsModeName = (activeDsType == DS_STACK) ? "stack" :
                                 (activeDsType == DS_QUEUE) ? "queue" :
                                 (activeDsType == DS_TREE)  ? "tree"  : "list";
        int isStack = (activeDsType == DS_STACK);
        int isQueue = (activeDsType == DS_QUEUE);

        char line[512] = "";
        switch (b->type) {
            case BLK_VAR: {
                const char *vtype = b->p3[0] ? b->p3 : "int";
                if (b->p2[0])
                    snprintf(line, sizeof(line), "%s%s %s = %s;\r\n", pad, vtype, b->p1, b->p2);
                else
                    snprintf(line, sizeof(line), "%s%s %s;\r\n", pad, vtype, b->p1);
                break;
            }
            case BLK_ASSIGN:
                snprintf(line, sizeof(line), "%s%s = %s;\r\n", pad, b->p1, b->p2);
                break;
            case BLK_PRINTF:
                if (b->p2[0])
                    snprintf(line, sizeof(line), "%sprintf(\"%s\", %s);\r\n", pad, b->p1, b->p2);
                else
                    snprintf(line, sizeof(line), "%sprintf(\"%s\");\r\n", pad, b->p1);
                break;
            case BLK_SCANF:
                snprintf(line, sizeof(line), "%sscanf(\"%s\", %s);\r\n", pad, b->p1, b->p2);
                break;
            case BLK_IF:
                snprintf(line, sizeof(line), "%sif (%s) {\r\n", pad, b->p1);
                indent++;
                break;
            case BLK_ELSE:
                snprintf(line, sizeof(line), "%s} else {\r\n", pad);
                indent++;
                break;
            case BLK_FOR:
                snprintf(line, sizeof(line), "%sfor (int %s = 0; %s < %s; %s++) {\r\n",
                         pad, b->p1, b->p1, b->p2[0] ? b->p2 : "5", b->p1);
                indent++;
                break;
            case BLK_WHILE:
                snprintf(line, sizeof(line), "%swhile (%s) {\r\n", pad, b->p1);
                indent++;
                break;
            case BLK_END_BLOCK:
                snprintf(line, sizeof(line), "%s}\r\n", pad);
                break;
            case BLK_DS_INIT:
                snprintf(line, sizeof(line), "%sds_head = NULL; /* %s (%s) */\r\n",
                         pad, b->p1[0] ? b->p1 : "ed", b->p3[0] ? b->p3 : "Lista");
                break;
            case BLK_DS_INSERT:
                snprintf(line, sizeof(line), "%sds_head = ds_inserir(ds_head, %s, %d);\r\n",
                         pad, b->p1[0] ? b->p1 : "0", isStack);
                break;
            case BLK_DS_REMOVE:
                snprintf(line, sizeof(line), "%sds_head = ds_remover(ds_head, %d);\r\n",
                         pad, isQueue || isStack);
                break;
            case BLK_DS_SEARCH:
                snprintf(line, sizeof(line),
                         "%s{ No *p = ds_head; int achou = 0; while (p) { if (p->valor == %s) achou = 1; p = p->prox; } printf(\"Busca %s: %%s\\n\", achou ? \"Encontrado\" : \"Nao encontrado\"); }\r\n",
                         pad, b->p1[0] ? b->p1 : "0", b->p1[0] ? b->p1 : "0");
                break;
            case BLK_DS_PRINT:
                snprintf(line, sizeof(line), "%sds_imprimir(ds_head);\r\n", pad);
                break;
            case BLK_DS_EMIT_VDS:
                snprintf(line, sizeof(line), "%sds_emitir(ds_head, \"%s\", \"%s\");\r\n",
                         pad, dsModeName, b->p1[0] ? b->p1 : "Visualizacao");
                break;
            default:
                break;
        }
        strcat(buf, line);
    }

    while (indent > 1) {
        indent--;
        for (int k = 0; k < indent; k++) strcat(buf, "    ");
        strcat(buf, "}\r\n");
    }

    strcat(buf, "    return 0;\r\n}\r\n");
    SetWindowTextA(hEditCode, buf);
    free(buf);
}

void SelectBlock(int idx) {
    g_selectedBlock = idx;
    if (idx >= 0 && idx < g_blockCount) {
        SetWindowTextA(hEditBlkP1, g_blocks[idx].p1);
        SetWindowTextA(hEditBlkP2, g_blocks[idx].p2);
    } else {
        SetWindowTextA(hEditBlkP1, "");
        SetWindowTextA(hEditBlkP2, "");
    }
    PopulateTypeComboForBlock(idx);
    InvalidateRect(hBlkCanvas, NULL, FALSE);
}

void InsertBlockAt(BlockType bt, int pos) {
    if (g_blockCount >= MAX_BLOCKS) return;
    if (pos < 0 || pos > g_blockCount) pos = g_blockCount;
    for (int i = g_blockCount; i > pos; i--) g_blocks[i] = g_blocks[i - 1];
    VisualBlock nb;
    nb.type = bt;
    strncpy(nb.p1, BLOCK_DEFS[bt].defP1, 63); nb.p1[63] = '\0';
    strncpy(nb.p2, BLOCK_DEFS[bt].defP2, 63); nb.p2[63] = '\0';
    strncpy(nb.p3, BLOCK_DEFS[bt].defP3, 63); nb.p3[63] = '\0';
    g_blocks[pos] = nb;
    g_blockCount++;
    SelectBlock(pos);
    GenerateCodeFromBlocks();
}

void MoveBlockTo(int fromIdx, int toIdx) {
    if (fromIdx < 0 || fromIdx >= g_blockCount || toIdx < 0 || toIdx > g_blockCount) return;
    if (fromIdx == toIdx || fromIdx + 1 == toIdx) return;
    VisualBlock tmp = g_blocks[fromIdx];
    if (fromIdx < toIdx) {
        for (int i = fromIdx; i < toIdx - 1; i++) g_blocks[i] = g_blocks[i + 1];
        g_blocks[toIdx - 1] = tmp;
        SelectBlock(toIdx - 1);
    } else {
        for (int i = fromIdx; i > toIdx; i--) g_blocks[i] = g_blocks[i - 1];
        g_blocks[toIdx] = tmp;
        SelectBlock(toIdx);
    }
    GenerateCodeFromBlocks();
}

void LayoutControls(HWND hwnd) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;

    int topBarH = 52;
    int statusH = 26;
    int outH = 165;
    int dsW = (g_mode == MODE_DS) ? 400 : 0;
    int mainW = w - dsW - 24;
    int mainH = h - topBarH - outH - statusH - 24;
    if (mainH < 140) mainH = 140;

    int showClassic = (g_uiTab == TAB_CLASSIC) ? SW_SHOW : SW_HIDE;
    int showVisual  = (g_uiTab == TAB_VISUAL)  ? SW_SHOW : SW_HIDE;

    ShowWindow(hEditCode, showClassic);
    if (g_uiTab == TAB_CLASSIC) {
        MoveWindow(hEditCode, 12, topBarH + 8, mainW, mainH, TRUE);
    }

    ShowWindow(hListPalette, showVisual);
    ShowWindow(hBtnBlkAdd, showVisual);
    ShowWindow(hLabelType, showVisual);
    ShowWindow(hComboBlkType, showVisual);
    ShowWindow(hLabelP1, showVisual);
    ShowWindow(hEditBlkP1, showVisual);
    ShowWindow(hLabelP2, showVisual);
    ShowWindow(hEditBlkP2, showVisual);
    ShowWindow(hBtnBlkApply, showVisual);
    ShowWindow(hBtnBlkUp, showVisual);
    ShowWindow(hBtnBlkDown, showVisual);
    ShowWindow(hBtnBlkDel, showVisual);
    ShowWindow(hBtnBlkClr, showVisual);
    ShowWindow(hBlkCanvas, showVisual);

    if (g_uiTab == TAB_VISUAL) {
        int palW = 215;
        MoveWindow(hListPalette, 12, topBarH + 8, palW, mainH - 40, TRUE);
        MoveWindow(hBtnBlkAdd, 12, topBarH + mainH - 26, palW, 30, TRUE);

        int bx = 12 + palW + 12;
        int bw = mainW - palW - 12;
        int typeW = 125;
        int paramEditW = (bw - typeW - 190) / 2;
        if (paramEditW < 95) paramEditW = 95;

        MoveWindow(hLabelType,    bx,                              topBarH + 11, 38, 22, TRUE);
        MoveWindow(hComboBlkType, bx + 40,                         topBarH + 8, typeW, 140, TRUE);
        MoveWindow(hLabelP1,      bx + 46 + typeW,                 topBarH + 11, 56, 22, TRUE);
        MoveWindow(hEditBlkP1,    bx + 104 + typeW,                topBarH + 8, paramEditW, 26, TRUE);
        MoveWindow(hLabelP2,      bx + 110 + typeW + paramEditW,   topBarH + 11, 56, 22, TRUE);
        MoveWindow(hEditBlkP2,    bx + 168 + typeW + paramEditW,   topBarH + 8, paramEditW, 26, TRUE);

        MoveWindow(hBtnBlkApply, bx,       topBarH + 40, 84, 26, TRUE);
        MoveWindow(hBtnBlkUp,    bx + 90,  topBarH + 40, 34, 26, TRUE);
        MoveWindow(hBtnBlkDown,  bx + 128, topBarH + 40, 34, 26, TRUE);
        MoveWindow(hBtnBlkDel,   bx + 168, topBarH + 40, 82, 26, TRUE);
        MoveWindow(hBtnBlkClr,   bx + 256, topBarH + 40, 76, 26, TRUE);

        MoveWindow(hBlkCanvas, bx, topBarH + 72, bw, mainH - 64, TRUE);
    }

    int bottomY = topBarH + mainH + 14;
    int stdinW = 230;
    MoveWindow(hLabelOut, 12, bottomY, 240, 18, TRUE);
    MoveWindow(hEditOutput, 12, bottomY + 20, mainW - stdinW - 12, outH - 24, TRUE);

    MoveWindow(hLabelStdin, 12 + mainW - stdinW, bottomY, stdinW, 18, TRUE);
    MoveWindow(hEditStdin, 12 + mainW - stdinW, bottomY + 20, stdinW, outH - 24, TRUE);

    int showDS = (g_mode == MODE_DS) ? SW_SHOW : SW_HIDE;
    ShowWindow(hComboDS, showDS);
    ShowWindow(hEditDsVal, showDS);
    ShowWindow(hBtnDsIns, showDS);
    ShowWindow(hBtnDsRem, showDS);
    ShowWindow(hBtnDsClr, showDS);
    ShowWindow(hDsCanvas, showDS);

    if (g_mode == MODE_DS) {
        int dsX = mainW + 24;
        MoveWindow(hComboDS, dsX, topBarH + 8, 152, 140, TRUE);
        MoveWindow(hEditDsVal, dsX + 158, topBarH + 8, 64, 26, TRUE);
        MoveWindow(hBtnDsIns, dsX + 228, topBarH + 8, 68, 26, TRUE);
        MoveWindow(hBtnDsRem, dsX + 302, topBarH + 8, 76, 26, TRUE);
        MoveWindow(hBtnDsClr, dsX, topBarH + 40, 84, 26, TRUE);
        MoveWindow(hDsCanvas, dsX, topBarH + 72, dsW - 12, h - topBarH - statusH - 80, TRUE);
    }
}

void SetUITab(HWND hwnd, int tab) {
    g_uiTab = tab;
    if (tab == TAB_VISUAL && g_blockCount == 0) LoadDefaultBlocksForMode();
    if (tab == TAB_VISUAL) {
        GenerateCodeFromBlocks();
        PopulateTypeComboForBlock(g_selectedBlock);
    }
    LayoutControls(hwnd);
    UpdateStatus(hwnd, tab == TAB_VISUAL ? "Modo Visual (Blocos) | Arraste blocos da paleta ou reordene com o mouse" : "Modo Classico (Editor C) ativo");
    InvalidateRect(hwnd, NULL, TRUE);
}

void SetMode(HWND hwnd, int mode) {
    g_mode = mode;
    PopulatePalette();
    if (g_uiTab == TAB_VISUAL) {
        LoadDefaultBlocksForMode();
        GenerateCodeFromBlocks();
    }
    LayoutControls(hwnd);
    UpdateStatus(hwnd, mode == MODE_DS ? "Modo: Estrutura de Dados em C (arraste os nos para reordenar)" : "Modo: Linguagem C Pura");
    InvalidateRect(hwnd, NULL, TRUE);
}

void ParseVdsFromOutput(const char *raw, char *cleanOut, size_t cleanSize) {
    cleanOut[0] = '\0';
    const char *p = raw;
    int parsedAny = 0, tempVals[MAX_NODES], tempCount = 0;

    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);

        if (len > 5 && strncmp(p, "[VDS]", 5) == 0) {
            if (strstr(p, "\"event\":\"begin\"")) {
                tempCount = 0;
                if (strstr(p, "\"stack\"")) g_dsType = DS_STACK;
                else if (strstr(p, "\"queue\"")) g_dsType = DS_QUEUE;
                else if (strstr(p, "\"tree\"")) g_dsType = DS_TREE;
                else g_dsType = DS_LIST;
                SendMessageA(hComboDS, CB_SETCURSEL, g_dsType, 0);
            } else if (strstr(p, "\"event\":\"node\"") || strstr(p, "\"event\":\"tree_node\"")) {
                const char *vpos = strstr(p, "\"value\":");
                if (vpos && tempCount < MAX_NODES) tempVals[tempCount++] = atoi(vpos + 8);
            } else if (strstr(p, "\"event\":\"end\"")) {
                parsedAny = 1;
            }
        } else if (strlen(cleanOut) + len + 3 < cleanSize) {
            strncat(cleanOut, p, len);
            strcat(cleanOut, "\r\n");
        }
        if (!eol) break;
        p = eol + 1;
    }

    if (parsedAny) {
        g_dsCount = tempCount;
        for (int i = 0; i < tempCount; i++) g_dsValues[i] = tempVals[i];
        InvalidateRect(hDsCanvas, NULL, FALSE);
    }
}

void CompileAndRun(HWND hwnd, int doRun) {
    if (g_uiTab == TAB_VISUAL) GenerateCodeFromBlocks();
    CreateDirectoryA("build", NULL);
    CreateDirectoryA("projects", NULL);

    int len = GetWindowTextLengthA(hEditCode);
    char *code = (char *)malloc(len + 1);
    GetWindowTextA(hEditCode, code, len + 1);

    FILE *f = fopen("build\\temp_prog.c", "wb");
    if (f) { fwrite(code, 1, len, f); fclose(f); }
    free(code);

    UpdateStatus(hwnd, "Compilando com GCC...");
    int compRes = system("cmd /c gcc build\\temp_prog.c -o build\\temp_prog.exe -Iprojects -Wall -Wextra 2> build\\compile_err.txt");

    FILE *fe = fopen("build\\compile_err.txt", "rb");
    char errBuf[8192] = "";
    if (fe) {
        size_t n = fread(errBuf, 1, sizeof(errBuf) - 1, fe);
        errBuf[n] = '\0';
        fclose(fe);
    }

    if (compRes != 0) {
        char msg[8500];
        snprintf(msg, sizeof(msg), "=== ERRO DE COMPILACAO ===\r\n%s", errBuf);
        AppendOutput(msg);
        UpdateStatus(hwnd, "Falha na compilacao. Veja o Console de Saida.");
        return;
    }

    if (!doRun) {
        char msg[8500];
        snprintf(msg, sizeof(msg), "Compilado com sucesso!\r\nExecutavel gerado: build\\temp_prog.exe\r\n%s", errBuf);
        AppendOutput(msg);
        UpdateStatus(hwnd, "Compilado: build\\temp_prog.exe gerado com sucesso.");
        return;
    }

    int slen = GetWindowTextLengthA(hEditStdin);
    char *sbuf = (char *)malloc(slen + 1);
    GetWindowTextA(hEditStdin, sbuf, slen + 1);
    FILE *fs = fopen("build\\stdin.txt", "wb");
    if (fs) { fwrite(sbuf, 1, slen, fs); fclose(fs); }
    free(sbuf);

    system("cmd /c build\\temp_prog.exe < build\\stdin.txt > build\\stdout.txt 2>&1");

    FILE *fo = fopen("build\\stdout.txt", "rb");
    char outBuf[16384] = "";
    if (fo) {
        size_t n = fread(outBuf, 1, sizeof(outBuf) - 1, fo);
        outBuf[n] = '\0';
        fclose(fo);
    }

    char cleanOut[16384];
    ParseVdsFromOutput(outBuf, cleanOut, sizeof(cleanOut));
    AppendOutput(cleanOut[0] ? cleanOut : "(Programa executado sem saida)");
    UpdateStatus(hwnd, "Executado com sucesso (build\\temp_prog.exe).");
}

void DrawDotGrid(HDC hdc, RECT *rc) {
    for (int y = 16; y < rc->bottom; y += 20) {
        for (int x = 16; x < rc->right; x += 20) {
            SetPixelV(hdc, x, y, RGB(48, 50, 56));
        }
    }
}

/* Subclasse da Paleta para suportar Drag & Drop direto para a area de blocos */
LRESULT CALLBACK PaletteSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_LBUTTONDOWN) {
        g_palDragStart.x = LOWORD(lParam);
        g_palDragStart.y = HIWORD(lParam);
        g_palDragActive = 0;
        LRESULT res = CallWindowProcA(g_origPaletteProc, hwnd, msg, wParam, lParam);
        g_palDragIdx = (int)SendMessageA(hwnd, LB_GETCURSEL, 0, 0);
        return res;
    }
    if (msg == WM_MOUSEMOVE && (wParam & MK_LBUTTON) && g_palDragIdx >= 0) {
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        if (!g_palDragActive && (abs(x - g_palDragStart.x) > 6 || abs(y - g_palDragStart.y) > 6)) {
            g_palDragActive = 1;
            SetCapture(hwnd);
            SetCursor(LoadCursor(NULL, IDC_HAND));
        }
        if (g_palDragActive) {
            POINT pt = { x, y };
            ClientToScreen(hwnd, &pt);
            POINT ptCanvas = pt;
            ScreenToClient(hBlkCanvas, &ptCanvas);
            RECT rcc;
            GetClientRect(hBlkCanvas, &rcc);
            if (PtInRect(&rcc, ptCanvas)) {
                int target = (ptCanvas.y - 36 + 23) / 46;
                if (target < 0) target = 0;
                if (target > g_blockCount) target = g_blockCount;
                g_dropBlkTarget = target;
                g_palDragCanvasPt = ptCanvas;
            } else {
                g_dropBlkTarget = -1;
                g_palDragCanvasPt.x = -1;
                g_palDragCanvasPt.y = -1;
            }
            InvalidateRect(hBlkCanvas, NULL, FALSE);
        }
    }
    if (msg == WM_LBUTTONUP && g_palDragActive) {
        ReleaseCapture();
        SetCursor(LoadCursor(NULL, IDC_ARROW));
        if (g_dropBlkTarget >= 0 && g_palDragIdx >= 0 && g_palDragIdx < g_paletteCount) {
            InsertBlockAt((BlockType)g_paletteMap[g_palDragIdx], g_dropBlkTarget);
            UpdateStatus(hMainWnd, "Bloco adicionado por Drag & Drop!");
        }
        g_palDragActive = 0;
        g_palDragIdx = -1;
        g_dropBlkTarget = -1;
        g_palDragCanvasPt.x = -1;
        g_palDragCanvasPt.y = -1;
        InvalidateRect(hBlkCanvas, NULL, FALSE);
        return 0;
    }
    return CallWindowProcA(g_origPaletteProc, hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK BlockCanvasProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_LBUTTONDOWN) {
        int xPos = (short)LOWORD(lParam);
        int yPos = (short)HIWORD(lParam);
        int idx = (yPos - 36) / 46;
        if (idx >= 0 && idx < g_blockCount) {
            SelectBlock(idx);
            g_dragBlkIdx = idx;
            g_dropBlkTarget = idx;
            g_dragBlkX = xPos;
            g_dragBlkY = yPos;
            SetCapture(hwnd);
        }
        return 0;
    }
    if (msg == WM_MOUSEMOVE) {
        int xPos = (short)LOWORD(lParam);
        int yPos = (short)HIWORD(lParam);
        if (g_dragBlkIdx >= 0) {
            g_dragBlkX = xPos;
            g_dragBlkY = yPos;
            int target = (yPos - 36 + 23) / 46;
            if (target < 0) target = 0;
            if (target > g_blockCount) target = g_blockCount;
            g_dropBlkTarget = target;
            InvalidateRect(hwnd, NULL, FALSE);
        } else {
            int hov = (yPos - 36) / 46;
            if (hov < 0 || hov >= g_blockCount) hov = -1;
            if (hov != g_hoverBlkIdx) {
                g_hoverBlkIdx = hov;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;
    }
    if (msg == WM_LBUTTONUP && g_dragBlkIdx >= 0) {
        ReleaseCapture();
        if (g_dropBlkTarget >= 0) {
            MoveBlockTo(g_dragBlkIdx, g_dropBlkTarget);
        }
        g_dragBlkIdx = -1;
        g_dropBlkTarget = -1;
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdcReal = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        /* Double buffering sem flicker */
        HDC hdc = CreateCompatibleDC(hdcReal);
        HBITMAP bmp = CreateCompatibleBitmap(hdcReal, rc.right, rc.bottom);
        HBITMAP oldBmp = (HBITMAP)SelectObject(hdc, bmp);

        HBRUSH bg = CreateSolidBrush(COL_BG_EDITOR);
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);
        DrawDotGrid(hdc, &rc);

        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, hFontSmall);
        SetTextColor(hdc, COL_TEXT_MUTED);
        TextOutA(hdc, 16, 10, "Dica: Arraste blocos da paleta ou arraste '::' para reordenar", 61);

        SelectObject(hdc, hFontUI);
        if (g_blockCount == 0) {
            SetTextColor(hdc, COL_TEXT_MUTED);
            TextOutA(hdc, 24, 44, "Arraste um bloco da paleta a esquerda para ca, ou clique em '+ Adicionar Bloco'.", 81);
        }

        int ctrlIndent = 0, dsIndent = 0;
        HPEN penGuide = CreatePen(PS_SOLID, 2, RGB(140, 80, 190));

        for (int i = 0; i < g_blockCount; i++) {
            VisualBlock *b = &g_blocks[i];
            if ((b->type == BLK_END_BLOCK || b->type == BLK_ELSE) && ctrlIndent > 0) ctrlIndent--;
            if (b->type == BLK_DS_INIT) dsIndent = 0;

            int totalIndent = ctrlIndent + (BLOCK_DEFS[b->type].isDS && b->type != BLK_DS_INIT ? dsIndent : 0);
            int x = 16 + totalIndent * 28;
            int y = 36 + i * 46;
            int w = rc.right - x - 18;
            if (w < 180) w = 180;
            int h = 38;

            if (BLOCK_DEFS[b->type].isDS && b->type != BLK_DS_INIT && dsIndent > 0) {
                SelectObject(hdc, penGuide);
                int gx = 16 + ctrlIndent * 28 + 12;
                MoveToEx(hdc, gx, y - 10, NULL);
                LineTo(hdc, gx, y + h / 2);
                LineTo(hdc, x, y + h / 2);
            }

            /* Sombra sutil 2010s */
            RECT shadow = { x + 2, y + 2, x + w + 2, y + h + 2 };
            HBRUSH brSh = CreateSolidBrush(RGB(16, 17, 20));
            FillRect(hdc, &shadow, brSh);
            DeleteObject(brSh);

            COLORREF tileBg = (i == g_selectedBlock) ? RGB(54, 62, 76) :
                              (i == g_hoverBlkIdx)   ? RGB(50, 53, 60) : RGB(44, 46, 52);
            if (i == g_dragBlkIdx) tileBg = RGB(32, 35, 42);
            COLORREF accent = BLOCK_DEFS[b->type].color;

            HBRUSH brTile = CreateSolidBrush(tileBg);
            HPEN penTile = CreatePen(PS_SOLID, (i == g_selectedBlock) ? 2 : 1,
                                     (i == g_selectedBlock) ? COL_ACCENT_BLUE :
                                     (i == g_hoverBlkIdx)   ? RGB(100, 110, 125) : COL_BORDER);
            SelectObject(hdc, brTile);
            SelectObject(hdc, penTile);
            RoundRect(hdc, x, y, x + w, y + h, 6, 6);

            RECT strip = { x + 1, y + 1, x + 8, y + h - 1 };
            HBRUSH brStrip = CreateSolidBrush(accent);
            FillRect(hdc, &strip, brStrip);
            DeleteObject(brStrip);

            /* Grip visual de arraste "::" */
            SetTextColor(hdc, (i == g_hoverBlkIdx || i == g_selectedBlock) ? COL_TEXT : COL_TEXT_MUTED);
            TextOutA(hdc, x + 13, y + 10, "::", 2);

            char label[220];
            if (b->p3[0] && b->p1[0] && b->p2[0])
                snprintf(label, sizeof(label), "%d. %s   |   %s %s = %s", i + 1, BLOCK_DEFS[b->type].label, b->p3, b->p1, b->p2);
            else if (b->p3[0] && b->p1[0])
                snprintf(label, sizeof(label), "%d. %s   |   %s: %s", i + 1, BLOCK_DEFS[b->type].label, b->p3, b->p1);
            else if (b->p1[0] && b->p2[0])
                snprintf(label, sizeof(label), "%d. %s   |   %s , %s", i + 1, BLOCK_DEFS[b->type].label, b->p1, b->p2);
            else if (b->p1[0])
                snprintf(label, sizeof(label), "%d. %s   |   %s", i + 1, BLOCK_DEFS[b->type].label, b->p1);
            else
                snprintf(label, sizeof(label), "%d. %s", i + 1, BLOCK_DEFS[b->type].label);

            SetTextColor(hdc, (i == g_dragBlkIdx) ? COL_TEXT_MUTED : COL_TEXT);
            RECT tr = { x + 30, y, x + w - 10, y + h };
            DrawTextA(hdc, label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            DeleteObject(brTile);
            DeleteObject(penTile);

            if (b->type == BLK_IF || b->type == BLK_ELSE || b->type == BLK_FOR || b->type == BLK_WHILE) ctrlIndent++;
            if (b->type == BLK_DS_INIT) dsIndent = 1;
        }

        /* Indicador amigavel de Drop-Zone (linha azul + pill "Soltar aqui") */
        if (g_dropBlkTarget >= 0) {
            int dy = 32 + g_dropBlkTarget * 46;
            HPEN penDrop = CreatePen(PS_SOLID, 3, RGB(56, 189, 248));
            SelectObject(hdc, penDrop);
            MoveToEx(hdc, 12, dy, NULL);
            LineTo(hdc, rc.right - 12, dy);
            DeleteObject(penDrop);

            RECT pill = { rc.right - 110, dy - 10, rc.right - 16, dy + 10 };
            HBRUSH brPill = CreateSolidBrush(RGB(2, 132, 199));
            FillRect(hdc, &pill, brPill);
            DeleteObject(brPill);
            SelectObject(hdc, hFontSmall);
            SetTextColor(hdc, RGB(255, 255, 255));
            DrawTextA(hdc, "Soltar aqui", -1, &pill, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        /* Cartao fantasma (Ghost Preview) seguindo o mouse durante Drag & Drop */
        if (g_dragBlkIdx >= 0 && g_dragBlkIdx < g_blockCount) {
            VisualBlock *db = &g_blocks[g_dragBlkIdx];
            int gx = 32;
            int gy = g_dragBlkY - 18;
            int gw = rc.right - 80;
            if (gw < 180) gw = 180;
            HBRUSH brG = CreateSolidBrush(RGB(30, 64, 110));
            HPEN penG = CreatePen(PS_SOLID, 2, RGB(56, 189, 248));
            SelectObject(hdc, brG);
            SelectObject(hdc, penG);
            RoundRect(hdc, gx, gy, gx + gw, gy + 36, 6, 6);
            SelectObject(hdc, hFontUI);
            SetTextColor(hdc, RGB(255, 255, 255));
            RECT gtr = { gx + 12, gy, gx + gw - 10, gy + 36 };
            DrawTextA(hdc, BLOCK_DEFS[db->type].label, -1, &gtr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            DeleteObject(brG);
            DeleteObject(penG);
        } else if (g_palDragActive && g_palDragIdx >= 0 && g_palDragIdx < g_paletteCount && g_palDragCanvasPt.x >= 0) {
            BlockType pbt = (BlockType)g_paletteMap[g_palDragIdx];
            int gx = g_palDragCanvasPt.x - 80;
            if (gx < 12) gx = 12;
            int gy = g_palDragCanvasPt.y - 18;
            HBRUSH brG = CreateSolidBrush(BLOCK_DEFS[pbt].color);
            HPEN penG = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
            SelectObject(hdc, brG);
            SelectObject(hdc, penG);
            RoundRect(hdc, gx, gy, gx + 230, gy + 34, 6, 6);
            SelectObject(hdc, hFontUI);
            SetTextColor(hdc, RGB(255, 255, 255));
            RECT gtr = { gx + 10, gy, gx + 220, gy + 34 };
            DrawTextA(hdc, BLOCK_DEFS[pbt].label, -1, &gtr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            DeleteObject(brG);
            DeleteObject(penG);
        }

        DeleteObject(penGuide);
        BitBlt(hdcReal, 0, 0, rc.right, rc.bottom, hdc, 0, 0, SRCCOPY);
        SelectObject(hdc, oldBmp);
        DeleteObject(bmp);
        DeleteDC(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

typedef struct BstNode {
    int val;
    struct BstNode *left, *right;
} BstNode;

BstNode* BstInsert(BstNode *r, int v) {
    if (!r) {
        BstNode *n = (BstNode *)malloc(sizeof(BstNode));
        n->val = v; n->left = n->right = NULL;
        return n;
    }
    if (v < r->val) r->left = BstInsert(r->left, v);
    else r->right = BstInsert(r->right, v);
    return r;
}

void BstDraw(HDC hdc, BstNode *n, int x, int y, int dx, HPEN penLine, HPEN penNode, HBRUSH brNode) {
    if (!n) return;
    if (n->left) {
        SelectObject(hdc, penLine);
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x - dx, y + 60);
        BstDraw(hdc, n->left, x - dx, y + 60, dx / 2 > 22 ? dx / 2 : 22, penLine, penNode, brNode);
    }
    if (n->right) {
        SelectObject(hdc, penLine);
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, x + dx, y + 60);
        BstDraw(hdc, n->right, x + dx, y + 60, dx / 2 > 22 ? dx / 2 : 22, penLine, penNode, brNode);
    }
    SelectObject(hdc, penNode);
    SelectObject(hdc, brNode);
    Ellipse(hdc, x - 19, y - 19, x + 19, y + 19);
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", n->val);
    RECT tr = { x - 19, y - 19, x + 19, y + 19 };
    DrawTextA(hdc, buf, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void BstFree(BstNode *n) {
    if (!n) return;
    BstFree(n->left);
    BstFree(n->right);
    free(n);
}

int HitTestDsNode(RECT *rc, int x, int y) {
    if (g_dsType == DS_TREE) return -1;
    for (int i = 0; i < g_dsCount; i++) {
        int nx = (g_dsType == DS_STACK) ? 130 : 18 + i * 82;
        int ny = (g_dsType == DS_STACK) ? (rc->bottom - 66 - i * 48) : 95;
        int nw = (g_dsType == DS_STACK) ? 120 : 64;
        int nh = 38;
        if (x >= nx && x <= nx + nw && y >= ny && y <= ny + nh) return i;
    }
    return -1;
}

LRESULT CALLBACK DsCanvasProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_LBUTTONDOWN) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int x = (short)LOWORD(lParam);
        int y = (short)HIWORD(lParam);
        int hit = HitTestDsNode(&rc, x, y);
        if (hit >= 0) {
            g_dsDragIdx = hit;
            g_dsDropIdx = hit;
            g_dsDragPos.x = x;
            g_dsDragPos.y = y;
            SetCapture(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    if (msg == WM_MOUSEMOVE && g_dsDragIdx >= 0) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        g_dsDragPos.x = (short)LOWORD(lParam);
        g_dsDragPos.y = (short)HIWORD(lParam);
        int hit = HitTestDsNode(&rc, g_dsDragPos.x, g_dsDragPos.y);
        if (hit >= 0) g_dsDropIdx = hit;
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    if (msg == WM_LBUTTONUP && g_dsDragIdx >= 0) {
        ReleaseCapture();
        if (g_dsDropIdx >= 0 && g_dsDropIdx != g_dsDragIdx && g_dsDropIdx < g_dsCount) {
            int tmp = g_dsValues[g_dsDragIdx];
            g_dsValues[g_dsDragIdx] = g_dsValues[g_dsDropIdx];
            g_dsValues[g_dsDropIdx] = tmp;
            UpdateStatus(hMainWnd, "Nos da estrutura reordenados via Drag & Drop!");
        }
        g_dsDragIdx = -1;
        g_dsDropIdx = -1;
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdcReal = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        HDC hdc = CreateCompatibleDC(hdcReal);
        HBITMAP bmp = CreateCompatibleBitmap(hdcReal, rc.right, rc.bottom);
        HBITMAP oldBmp = (HBITMAP)SelectObject(hdc, bmp);

        HBRUSH bg = CreateSolidBrush(COL_BG_EDITOR);
        FillRect(hdc, &rc, bg);
        DeleteObject(bg);
        DrawDotGrid(hdc, &rc);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, COL_TEXT_MUTED);
        SelectObject(hdc, hFontTitle);

        const char *titles[] = { "Lista Encadeada (arraste nos)", "Pilha / Stack (arraste nos)", "Fila / Queue (arraste nos)", "Arvore Binaria (BST)" };
        TextOutA(hdc, 14, 12, titles[g_dsType], (int)strlen(titles[g_dsType]));

        SelectObject(hdc, hFontUI);
        HPEN penNode = CreatePen(PS_SOLID, 2, COL_ACCENT_BLUE);
        HPEN penDrag = CreatePen(PS_SOLID, 2, RGB(250, 204, 21));
        HPEN penArrow = CreatePen(PS_SOLID, 2, COL_ACCENT_GREEN);
        HBRUSH brNode = CreateSolidBrush(COL_BG_PANEL);
        SetTextColor(hdc, COL_TEXT);

        if (g_dsType == DS_TREE) {
            BstNode *root = NULL;
            for (int i = 0; i < g_dsCount; i++) root = BstInsert(root, g_dsValues[i]);
            BstDraw(hdc, root, (rc.right - rc.left) / 2, 68, 82, penArrow, penNode, brNode);
            BstFree(root);
        } else {
            for (int i = 0; i < g_dsCount; i++) {
                int x = (g_dsType == DS_STACK) ? 130 : 18 + i * 82;
                int y = (g_dsType == DS_STACK) ? (rc.bottom - 66 - i * 48) : 95;
                int w = (g_dsType == DS_STACK) ? 120 : 64;
                int h = 38;

                int isHover = (i == g_dsDropIdx && g_dsDragIdx >= 0);
                SelectObject(hdc, isHover ? penDrag : penNode);
                SelectObject(hdc, brNode);

                /* Caixa do No [ valor | *prox ] */
                RoundRect(hdc, x, y, x + w, y + h, 6, 6);
                MoveToEx(hdc, x + w - 20, y, NULL);
                LineTo(hdc, x + w - 20, y + h);

                char buf[32];
                snprintf(buf, sizeof(buf), "%d", g_dsValues[i]);
                RECT tr = { x, y, x + w - 20, y + h };
                DrawTextA(hdc, buf, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                /* Seta de ponteiro para o proximo no */
                if (g_dsType != DS_STACK && i < g_dsCount - 1) {
                    SelectObject(hdc, penArrow);
                    MoveToEx(hdc, x + w - 10, y + h / 2, NULL);
                    LineTo(hdc, x + 82, y + h / 2);
                    LineTo(hdc, x + 76, y + h / 2 - 4);
                    MoveToEx(hdc, x + 82, y + h / 2, NULL);
                    LineTo(hdc, x + 76, y + h / 2 + 4);
                }
            }
            if (g_dsCount > 0) {
                SelectObject(hdc, hFontSmall);
                SetTextColor(hdc, COL_ACCENT_GREEN);
                TextOutA(hdc, (g_dsType == DS_STACK) ? 130 : 18,
                         (g_dsType == DS_STACK) ? (rc.bottom - 84 - (g_dsCount - 1) * 48) : 74,
                         (g_dsType == DS_STACK) ? "TOPO" : "HEAD", 4);
            }
            /* No fantasma seguindo o mouse durante Drag & Drop */
            if (g_dsDragIdx >= 0 && g_dsDragIdx < g_dsCount) {
                int gx = g_dsDragPos.x - 32;
                int gy = g_dsDragPos.y - 19;
                SelectObject(hdc, penDrag);
                HBRUSH brGhost = CreateSolidBrush(RGB(30, 58, 100));
                SelectObject(hdc, brGhost);
                RoundRect(hdc, gx, gy, gx + 64, gy + 38, 6, 6);
                char gbuf[32];
                snprintf(gbuf, sizeof(gbuf), "%d", g_dsValues[g_dsDragIdx]);
                SelectObject(hdc, hFontUI);
                SetTextColor(hdc, RGB(255, 255, 255));
                RECT gtr = { gx, gy, gx + 64, gy + 38 };
                DrawTextA(hdc, gbuf, -1, &gtr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DeleteObject(brGhost);
            }
        }

        DeleteObject(penNode);
        DeleteObject(penDrag);
        DeleteObject(penArrow);
        DeleteObject(brNode);

        BitBlt(hdcReal, 0, 0, rc.right, rc.bottom, hdc, 0, 0, SRCCOPY);
        SelectObject(hdc, oldBmp);
        DeleteObject(bmp);
        DeleteDC(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

void DrawPaletteItem(LPDRAWITEMSTRUCT dis) {
    if ((int)dis->itemID < 0 || (int)dis->itemID >= g_paletteCount) return;
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    int selected = (dis->itemState & ODS_SELECTED) != 0;
    BlockType bt = (BlockType)g_paletteMap[dis->itemID];

    HBRUSH brBg = CreateSolidBrush(COL_BG_EDITOR);
    FillRect(hdc, &rc, brBg);
    DeleteObject(brBg);

    RECT card = { rc.left + 4, rc.top + 2, rc.right - 4, rc.bottom - 2 };
    HBRUSH brCard = CreateSolidBrush(selected ? RGB(52, 60, 74) : RGB(42, 44, 50));
    HPEN penCard = CreatePen(PS_SOLID, 1, selected ? COL_ACCENT_BLUE : COL_BORDER);
    SelectObject(hdc, brCard);
    SelectObject(hdc, penCard);
    RoundRect(hdc, card.left, card.top, card.right, card.bottom, 5, 5);

    RECT strip = { card.left + 1, card.top + 1, card.left + 7, card.bottom - 1 };
    HBRUSH brStrip = CreateSolidBrush(BLOCK_DEFS[bt].color);
    FillRect(hdc, &strip, brStrip);
    DeleteObject(brStrip);

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, hFontSmall);
    SetTextColor(hdc, COL_TEXT_MUTED);
    TextOutA(hdc, card.left + 11, card.top + 8, "::", 2);

    SelectObject(hdc, hFontUI);
    SetTextColor(hdc, COL_TEXT);
    RECT tr = { card.left + 26, card.top, card.right - 6, card.bottom };
    DrawTextA(hdc, BLOCK_DEFS[bt].label, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    DeleteObject(brCard);
    DeleteObject(penCard);
}

void DrawFlatButton(LPDRAWITEMSTRUCT dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    int id = (int)dis->CtlID;
    int pressed = (dis->itemState & ODS_SELECTED) != 0;

    COLORREF bgCol = COL_BTN_IDLE;
    int isActiveTab = 0;

    if (id == ID_TAB_CLASSIC) { isActiveTab = (g_uiTab == TAB_CLASSIC); bgCol = isActiveTab ? COL_BG_APP : COL_BG_HEADER; }
    else if (id == ID_TAB_VISUAL) { isActiveTab = (g_uiTab == TAB_VISUAL); bgCol = isActiveTab ? COL_BG_APP : COL_BG_HEADER; }
    else if (id == ID_BTN_MODE_PURE) { bgCol = (g_mode == MODE_PURE) ? COL_ACCENT_BLUE : COL_BTN_IDLE; }
    else if (id == ID_BTN_MODE_DS) { bgCol = (g_mode == MODE_DS) ? RGB(124, 58, 237) : COL_BTN_IDLE; }
    else if (id == ID_BTN_COMPILE || id == ID_BTN_BLK_ADD || id == ID_BTN_BLK_APPLY || id == ID_BTN_DS_INS) { bgCol = COL_ACCENT_BLUE; }
    else if (id == ID_BTN_RUN) { bgCol = COL_ACCENT_GREEN; }
    else if (id == ID_BTN_BLK_DEL || id == ID_BTN_DS_REM) { bgCol = COL_ACCENT_RED; }

    if (pressed) bgCol = COL_BTN_PRESSED;

    HBRUSH br = CreateSolidBrush(bgCol);
    FillRect(hdc, &rc, br);
    DeleteObject(br);

    if (isActiveTab) {
        RECT bar = { rc.left, rc.bottom - 3, rc.right, rc.bottom };
        HBRUSH brBar = CreateSolidBrush(COL_ACCENT_BLUE);
        FillRect(hdc, &bar, brBar);
        DeleteObject(brBar);
    }

    char text[64];
    GetWindowTextA(dis->hwndItem, text, sizeof(text));
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, COL_TEXT);
    SelectObject(hdc, hFontUI);
    DrawTextA(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        hMainWnd  = hwnd;
        hBrApp    = CreateSolidBrush(COL_BG_APP);
        hBrEditor = CreateSolidBrush(COL_BG_EDITOR);
        hBrPanel  = CreateSolidBrush(COL_BG_PANEL);

        hFontMono  = CreateFontA(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 FIXED_PITCH | FF_MODERN, "Consolas");
        hFontUI    = CreateFontA(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        hFontTitle = CreateFontA(17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        hFontSmall = CreateFontA(12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        hTabClassic = CreateWindowA("BUTTON", "Modo Classico", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 12, 10, 122, 32, hwnd, (HMENU)ID_TAB_CLASSIC, NULL, NULL);
        hTabVisual  = CreateWindowA("BUTTON", "Modo Visual",   WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 136, 10, 118, 32, hwnd, (HMENU)ID_TAB_VISUAL, NULL, NULL);

        hBtnPure    = CreateWindowA("BUTTON", "Linguagem C Pura",   WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 272, 10, 138, 32, hwnd, (HMENU)ID_BTN_MODE_PURE, NULL, NULL);
        hBtnDS      = CreateWindowA("BUTTON", "Estrutura de Dados", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 414, 10, 148, 32, hwnd, (HMENU)ID_BTN_MODE_DS, NULL, NULL);

        hBtnOpen    = CreateWindowA("BUTTON", "Abrir .c",            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 580, 10, 76, 32, hwnd, (HMENU)ID_BTN_OPEN, NULL, NULL);
        hBtnSave    = CreateWindowA("BUTTON", "Salvar .c",           WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 660, 10, 80, 32, hwnd, (HMENU)ID_BTN_SAVE, NULL, NULL);
        hBtnCompile = CreateWindowA("BUTTON", "Compilar (.exe)",     WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 748, 10, 120, 32, hwnd, (HMENU)ID_BTN_COMPILE, NULL, NULL);
        hBtnRun     = CreateWindowA("BUTTON", "Compilar e Executar", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 872, 10, 156, 32, hwnd, (HMENU)ID_BTN_RUN, NULL, NULL);

        hEditCode = CreateWindowExA(0, "EDIT", DEFAULT_PURE_CODE,
                                    WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
                                    0, 0, 0, 0, hwnd, (HMENU)ID_EDIT_CODE, NULL, NULL);

        hListPalette  = CreateWindowExA(0, "LISTBOX", "", WS_CHILD | WS_VSCROLL | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS, 0, 0, 0, 0, hwnd, (HMENU)ID_LIST_PALETTE, NULL, NULL);
        g_origPaletteProc = (WNDPROC)SetWindowLongPtrA(hListPalette, GWLP_WNDPROC, (LONG_PTR)PaletteSubclassProc);

        hBtnBlkAdd    = CreateWindowA("BUTTON", "+ Adicionar Bloco", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_BLK_ADD, NULL, NULL);
        hLabelType    = CreateWindowA("STATIC", "Tipo:", WS_CHILD, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
        hComboBlkType = CreateWindowA("COMBOBOX", "", WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 0, 140, hwnd, (HMENU)ID_COMBO_BLK_TYPE, NULL, NULL);
        hLabelP1      = CreateWindowA("STATIC", "Param 1:", WS_CHILD, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
        hEditBlkP1    = CreateWindowExA(0, "EDIT", "", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)ID_EDIT_BLK_P1, NULL, NULL);
        hLabelP2      = CreateWindowA("STATIC", "Param 2:", WS_CHILD, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
        hEditBlkP2    = CreateWindowExA(0, "EDIT", "", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)ID_EDIT_BLK_P2, NULL, NULL);
        hBtnBlkApply  = CreateWindowA("BUTTON", "Aplicar", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_BLK_APPLY, NULL, NULL);
        hBtnBlkUp     = CreateWindowA("BUTTON", "^",       WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_BLK_UP, NULL, NULL);
        hBtnBlkDown   = CreateWindowA("BUTTON", "v",       WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_BLK_DOWN, NULL, NULL);
        hBtnBlkDel    = CreateWindowA("BUTTON", "Remover", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_BLK_DEL, NULL, NULL);
        hBtnBlkClr    = CreateWindowA("BUTTON", "Limpar",  WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_BLK_CLR, NULL, NULL);

        WNDCLASSA wcb = {0};
        wcb.lpfnWndProc = BlockCanvasProc;
        wcb.hInstance = GetModuleHandle(NULL);
        wcb.lpszClassName = "BlockCanvasClass";
        wcb.hCursor = LoadCursor(NULL, IDC_HAND);
        RegisterClassA(&wcb);
        hBlkCanvas = CreateWindowExA(0, "BlockCanvasClass", "", WS_CHILD, 0, 0, 0, 0, hwnd, (HMENU)ID_BLK_CANVAS, NULL, NULL);

        hLabelOut = CreateWindowA("STATIC", "Console de Saida / Compilador:", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
        hEditOutput = CreateWindowExA(0, "EDIT", "Pronto. Alterne entre Modo Classico e Modo Visual na barra superior.",
                                      WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
                                      0, 0, 0, 0, hwnd, (HMENU)ID_EDIT_OUTPUT, NULL, NULL);

        hLabelStdin = CreateWindowA("STATIC", "Entrada (stdin):", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd, NULL, NULL, NULL);
        hEditStdin = CreateWindowExA(0, "EDIT", "",
                                     WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE,
                                     0, 0, 0, 0, hwnd, (HMENU)ID_EDIT_STDIN, NULL, NULL);

        hComboDS = CreateWindowA("COMBOBOX", "", WS_CHILD | CBS_DROPDOWNLIST, 0, 0, 0, 140, hwnd, (HMENU)ID_COMBO_DS, NULL, NULL);
        SendMessageA(hComboDS, CB_ADDSTRING, 0, (LPARAM)"Lista Encadeada");
        SendMessageA(hComboDS, CB_ADDSTRING, 0, (LPARAM)"Pilha (Stack)");
        SendMessageA(hComboDS, CB_ADDSTRING, 0, (LPARAM)"Fila (Queue)");
        SendMessageA(hComboDS, CB_ADDSTRING, 0, (LPARAM)"Arvore Binaria");
        SendMessageA(hComboDS, CB_SETCURSEL, 0, 0);

        hEditDsVal = CreateWindowExA(0, "EDIT", "99", WS_CHILD, 0, 0, 0, 0, hwnd, (HMENU)ID_EDIT_DS_VAL, NULL, NULL);
        hBtnDsIns  = CreateWindowA("BUTTON", "Inserir", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_DS_INS, NULL, NULL);
        hBtnDsRem  = CreateWindowA("BUTTON", "Remover", WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_DS_REM, NULL, NULL);
        hBtnDsClr  = CreateWindowA("BUTTON", "Limpar",  WS_CHILD | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_DS_CLR, NULL, NULL);

        WNDCLASSA wc = {0};
        wc.lpfnWndProc = DsCanvasProc;
        wc.hInstance = GetModuleHandle(NULL);
        wc.lpszClassName = "DsCanvasClass";
        wc.hCursor = LoadCursor(NULL, IDC_HAND);
        RegisterClassA(&wc);
        hDsCanvas = CreateWindowExA(0, "DsCanvasClass", "", WS_CHILD, 0, 0, 0, 0, hwnd, (HMENU)ID_DS_CANVAS, NULL, NULL);

        g_dsValues[0] = 10; g_dsValues[1] = 25; g_dsValues[2] = 42;
        PopulatePalette();

        HWND uiCtrls[] = { hLabelOut, hLabelStdin, hListPalette, hLabelType, hComboBlkType, hLabelP1, hLabelP2, hComboDS };
        for (int i = 0; i < (int)(sizeof(uiCtrls)/sizeof(uiCtrls[0])); i++) {
            SendMessageA(uiCtrls[i], WM_SETFONT, (WPARAM)hFontUI, TRUE);
        }
        SendMessageA(hEditCode, WM_SETFONT, (WPARAM)hFontMono, TRUE);
        SendMessageA(hEditOutput, WM_SETFONT, (WPARAM)hFontMono, TRUE);
        SendMessageA(hEditStdin, WM_SETFONT, (WPARAM)hFontMono, TRUE);
        SendMessageA(hEditBlkP1, WM_SETFONT, (WPARAM)hFontMono, TRUE);
        SendMessageA(hEditBlkP2, WM_SETFONT, (WPARAM)hFontMono, TRUE);
        SendMessageA(hEditDsVal, WM_SETFONT, (WPARAM)hFontMono, TRUE);

        LayoutControls(hwnd);
        break;
    }
    case WM_MEASUREITEM: {
        LPMEASUREITEMSTRUCT mis = (LPMEASUREITEMSTRUCT)lParam;
        if (mis->CtlID == ID_LIST_PALETTE) {
            mis->itemHeight = 36;
            return TRUE;
        }
        break;
    }
    case WM_DRAWITEM: {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
        if (dis->CtlID == ID_LIST_PALETTE) {
            DrawPaletteItem(dis);
            return TRUE;
        }
        DrawFlatButton(dis);
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, COL_TEXT_MUTED);
        SetBkColor(hdc, COL_BG_APP);
        return (LRESULT)hBrApp;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, COL_TEXT);
        SetBkColor(hdc, COL_BG_EDITOR);
        return (LRESULT)hBrEditor;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        FillRect(hdc, &rc, hBrApp);

        RECT hdr = { 0, 0, rc.right, 52 };
        FillRect(hdc, &hdr, hBrPanel);

        RECT st = { 0, rc.bottom - 26, rc.right, rc.bottom };
        HBRUSH brSt = CreateSolidBrush(COL_ACCENT_BLUE);
        FillRect(hdc, &st, brSt);
        DeleteObject(brSt);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, COL_TEXT);
        SelectObject(hdc, hFontUI);
        RECT stText = { 12, rc.bottom - 26, rc.right - 12, rc.bottom };
        DrawTextA(hdc, g_statusText, -1, &stText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SIZE:
        LayoutControls(hwnd);
        InvalidateRect(hwnd, NULL, TRUE);
        break;
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_TAB_CLASSIC) {
            SetUITab(hwnd, TAB_CLASSIC);
        } else if (id == ID_TAB_VISUAL) {
            SetUITab(hwnd, TAB_VISUAL);
        } else if (id == ID_BTN_MODE_PURE) {
            SetMode(hwnd, MODE_PURE);
        } else if (id == ID_BTN_MODE_DS) {
            SetMode(hwnd, MODE_DS);
            if (g_uiTab == TAB_CLASSIC &&
                MessageBoxA(hwnd, "Carregar template de Estrutura de Dados no editor?", "Modo Estrutura de Dados", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                SetWindowTextA(hEditCode, DEFAULT_DS_CODE);
            }
        } else if ((id == ID_BTN_BLK_ADD || (id == ID_LIST_PALETTE && HIWORD(wParam) == LBN_DBLCLK)) && g_blockCount < MAX_BLOCKS) {
            int sel = (int)SendMessageA(hListPalette, LB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < g_paletteCount) {
                InsertBlockAt((BlockType)g_paletteMap[sel], g_blockCount);
            }
        } else if (id == ID_BTN_BLK_APPLY && g_selectedBlock >= 0 && g_selectedBlock < g_blockCount) {
            GetWindowTextA(hEditBlkP1, g_blocks[g_selectedBlock].p1, 64);
            GetWindowTextA(hEditBlkP2, g_blocks[g_selectedBlock].p2, 64);
            if (g_blocks[g_selectedBlock].type == BLK_VAR || g_blocks[g_selectedBlock].type == BLK_DS_INIT) {
                int csel = (int)SendMessageA(hComboBlkType, CB_GETCURSEL, 0, 0);
                if (csel >= 0) SendMessageA(hComboBlkType, CB_GETLBTEXT, csel, (LPARAM)g_blocks[g_selectedBlock].p3);
            }
            GenerateCodeFromBlocks();
            InvalidateRect(hBlkCanvas, NULL, FALSE);
        } else if (id == ID_COMBO_BLK_TYPE && HIWORD(wParam) == CBN_SELCHANGE &&
                   g_selectedBlock >= 0 && g_selectedBlock < g_blockCount) {
            int csel = (int)SendMessageA(hComboBlkType, CB_GETCURSEL, 0, 0);
            if (csel >= 0) {
                SendMessageA(hComboBlkType, CB_GETLBTEXT, csel, (LPARAM)g_blocks[g_selectedBlock].p3);
                GenerateCodeFromBlocks();
                InvalidateRect(hBlkCanvas, NULL, FALSE);
            }
        } else if (id == ID_BTN_BLK_UP && g_selectedBlock > 0) {
            MoveBlockTo(g_selectedBlock, g_selectedBlock - 1);
        } else if (id == ID_BTN_BLK_DOWN && g_selectedBlock >= 0 && g_selectedBlock < g_blockCount - 1) {
            MoveBlockTo(g_selectedBlock, g_selectedBlock + 2);
        } else if (id == ID_BTN_BLK_DEL && g_selectedBlock >= 0 && g_selectedBlock < g_blockCount) {
            for (int i = g_selectedBlock; i < g_blockCount - 1; i++) g_blocks[i] = g_blocks[i + 1];
            g_blockCount--;
            SelectBlock(g_selectedBlock < g_blockCount ? g_selectedBlock : g_blockCount - 1);
            GenerateCodeFromBlocks();
        } else if (id == ID_BTN_BLK_CLR) {
            g_blockCount = 0;
            SelectBlock(-1);
            GenerateCodeFromBlocks();
        } else if (id == ID_BTN_COMPILE) {
            CompileAndRun(hwnd, 0);
        } else if (id == ID_BTN_RUN) {
            CompileAndRun(hwnd, 1);
        } else if (id == ID_COMBO_DS && HIWORD(wParam) == CBN_SELCHANGE) {
            g_dsType = (int)SendMessageA(hComboDS, CB_GETCURSEL, 0, 0);
            if (g_uiTab == TAB_VISUAL) GenerateCodeFromBlocks();
            InvalidateRect(hDsCanvas, NULL, FALSE);
        } else if (id == ID_BTN_DS_INS && g_dsCount < MAX_NODES) {
            char buf[32];
            GetWindowTextA(hEditDsVal, buf, sizeof(buf));
            g_dsValues[g_dsCount++] = atoi(buf);
            InvalidateRect(hDsCanvas, NULL, FALSE);
        } else if (id == ID_BTN_DS_REM && g_dsCount > 0) {
            if (g_dsType == DS_QUEUE) {
                for (int i = 0; i < g_dsCount - 1; i++) g_dsValues[i] = g_dsValues[i + 1];
            }
            g_dsCount--;
            InvalidateRect(hDsCanvas, NULL, FALSE);
        } else if (id == ID_BTN_DS_CLR) {
            g_dsCount = 0;
            InvalidateRect(hDsCanvas, NULL, FALSE);
        } else if (id == ID_BTN_SAVE) {
            OPENFILENAMEA ofn = {0};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = "Arquivos C (*.c)\0*.c\0Todos (*.*)\0*.*\0";
            ofn.lpstrFile = g_currentFile;
            ofn.nMaxFile = MAX_PATH;
            ofn.Flags = OFN_OVERWRITEPROMPT;
            if (GetSaveFileNameA(&ofn)) {
                int len = GetWindowTextLengthA(hEditCode);
                char *buf = (char *)malloc(len + 1);
                GetWindowTextA(hEditCode, buf, len + 1);
                FILE *f = fopen(g_currentFile, "wb");
                if (f) { fwrite(buf, 1, len, f); fclose(f); }
                free(buf);
                UpdateStatus(hwnd, "Arquivo .c salvo.");
            }
        } else if (id == ID_BTN_OPEN) {
            OPENFILENAMEA ofn = {0};
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFilter = "Arquivos C (*.c)\0*.c\0Todos (*.*)\0*.*\0";
            ofn.lpstrFile = g_currentFile;
            ofn.nMaxFile = MAX_PATH;
            ofn.Flags = OFN_FILEMUSTEXIST;
            if (GetOpenFileNameA(&ofn)) {
                FILE *f = fopen(g_currentFile, "rb");
                if (f) {
                    fseek(f, 0, SEEK_END);
                    long sz = ftell(f);
                    fseek(f, 0, SEEK_SET);
                    char *buf = (char *)malloc(sz + 1);
                    fread(buf, 1, sz, f);
                    buf[sz] = '\0';
                    fclose(f);
                    SetWindowTextA(hEditCode, buf);
                    free(buf);
                    UpdateStatus(hwnd, "Arquivo .c carregado.");
                }
            }
        }
        break;
    }
    case WM_DESTROY:
        DeleteObject(hBrApp);
        DeleteObject(hBrEditor);
        DeleteObject(hBrPanel);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    (void)hPrev; (void)lpCmd;
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = NULL;
    wc.lpszClassName = "VisualCIDEClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("VisualCIDEClass", "Visual C IDE — Estilo Metro 2010s (Drag & Drop)",
                              WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1260, 770,
                              NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
