# Visual C IDE

IDE visual nativa para Windows desenvolvida em **C puro (Win32 API + GDI)** com compilação e execução local via **GCC (MinGW-W64)**.

Projetada para unir programação tradicional em C e aprendizado visual por blocos, com foco em usabilidade (*Drag & Drop*, feedback imediato e validação estrita de tipos).

## Funcionalidades Principais

- **Modo Clássico & Modo Visual (Abas Superiores)**:
  - **Modo Clássico**: Editor de código C completo com compilação (`.exe`), entrada padrão (`stdin`) e console de saída/erros do GCC.
  - **Modo Visual (Blocos)**: Programação por blocos com **Drag & Drop** (arraste blocos da paleta em cartões Metro, reordene com prévia fantasma e indicador *"Soltar aqui"*) e geração automática de código C válido.
- **Dois Modos de Programação**:
  - **Linguagem C Pura**: Blocos tipados (`int`, `float`, `double`, `char`) e suporte à criação de `struct` ao longo do código.
  - **Estrutura de Dados em C**: Visualizador gráfico interativo para **Lista Encadeada**, **Pilha (Stack)**, **Fila (Queue)** e **Árvore Binária (BST)**, com validação estrita dos tipos de estrutura, indentação visual de blocos e *Drag & Drop* de nós.
- **Integração com Código C Real**: Biblioteca leve [`projects/visual_ds.h`](projects/visual_ds.h) para emitir eventos de visualização diretamente do executável C compilado.

## Como Compilar e Executar Localmente (Windows)

Pré-requisitos: `gcc` (MinGW-W64) disponível no `PATH`.

```powershell
gcc visual_c_ide.c -o VisualC_IDE.exe -mwindows -lcomdlg32 -lgdi32 -Wall -Wextra
.\VisualC_IDE.exe
```

## Estrutura do Projeto

- `visual_c_ide.c` — Aplicação desktop nativa Win32/GDI.
- `projects/visual_ds.h` — Header para integração do visualizador com programas C.
- `projects/ola_mundo.c` — Exemplo inicial em C.
- `server.js` e `public/` — Protótipo web alternativo com Node.js.
