#ifndef VISUAL_DS_H
#define VISUAL_DS_H

#include <stdio.h>

/*
 * Biblioteca leve para rastreamento visual na IDE Visual C.
 * Emite eventos JSON em uma linha prefixada por [VDS] para que
 * o visualizador de Estrutura de Dados renderize seu código C real!
 */

#define VDS_BEGIN(tipo, titulo) \
    printf("[VDS]{\"event\":\"begin\",\"type\":\"%s\",\"title\":\"%s\"}\n", (tipo), (titulo))

#define VDS_NODE(id, valor, next_id) \
    printf("[VDS]{\"event\":\"node\",\"id\":%d,\"value\":%d,\"next\":%d}\n", (int)(id), (int)(valor), (int)(next_id))

#define VDS_TREE_NODE(id, valor, left_id, right_id) \
    printf("[VDS]{\"event\":\"tree_node\",\"id\":%d,\"value\":%d,\"left\":%d,\"right\":%d}\n", (int)(id), (int)(valor), (int)(left_id), (int)(right_id))

#define VDS_HIGHLIGHT(id, msg) \
    printf("[VDS]{\"event\":\"highlight\",\"id\":%d,\"msg\":\"%s\"}\n", (int)(id), (msg))

#define VDS_END() \
    printf("[VDS]{\"event\":\"end\"}\n")

#endif
