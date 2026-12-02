#include "selection_sort.h"

/*
 * SELECTION SORT
 *
 * A cada passo i, procura no trecho ainda nao ordenado [i..n-1] o paciente
 * de MAIOR prioridade (o mais grave; em empate, o que chegou primeiro) e o
 * coloca na posicao i da fila de atendimento.
 *
 * Comparacoes: n(n-1)/2 sempre, independente da entrada -> O(n^2).
 * Trocas: no maximo n-1.
 */
void selection_sort(Paciente *v, int n)
{
    for (int i = 0; i < n - 1; i++) {
        int menor = i;
        long long chave_menor = v[i].chave;   /* chave do mais prioritario ate agora */

        for (int j = i + 1; j < n; j++) {
            if (v[j].chave < chave_menor) {    /* mesmo criterio de compara_prioridade */
                chave_menor = v[j].chave;
                menor = j;
            }
        }

        if (menor != i) {
            Paciente tmp = v[i];
            v[i] = v[menor];
            v[menor] = tmp;
        }
    }
}
