#include "heap_sort.h"

/*
 * HEAP SORT
 *
 * Monta um heap de maximo em que a "maior" chave e o paciente que deve ser
 * atendido POR ULTIMO (menos grave, chegou mais tarde). Depois retira a raiz
 * repetidamente para o fim do vetor; ao terminar, o vetor fica na ordem de
 * atendimento (o mais grave na posicao 0).
 *
 * Construcao do heap: O(n). Cada uma das n remocoes: O(log n).
 * Total: O(n log n) em qualquer caso.
 */
static void descer(Paciente *v, int n, int i)
{
    Paciente item = v[i];

    while (1) {
        int filho = 2 * i + 1;
        if (filho >= n) break;

        /* escolhe o filho que seria atendido mais tarde */
        if (filho + 1 < n && compara_prioridade(&v[filho + 1], &v[filho]) > 0)
            filho++;

        if (compara_prioridade(&v[filho], &item) <= 0) break;

        v[i] = v[filho];
        i = filho;
    }
    v[i] = item;
}

void heap_sort(Paciente *v, int n)
{
    /* 1) constroi o heap a partir do ultimo no interno */
    for (int i = n / 2 - 1; i >= 0; i--)
        descer(v, n, i);

    /* 2) move a raiz (ultimo a ser atendido) para o fim e reajusta o heap */
    for (int fim = n - 1; fim > 0; fim--) {
        Paciente tmp = v[0];
        v[0] = v[fim];
        v[fim] = tmp;
        descer(v, fim, 0);
    }
}
