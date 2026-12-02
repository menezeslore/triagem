#include <stdio.h>
#include <stdint.h>
#include "gerador.h"

/*
 * Gerador pseudoaleatorio xorshift32. Usado no lugar de rand() porque no
 * Windows (MinGW) RAND_MAX vale apenas 32767, o que nao cobre os 86400
 * segundos do dia.
 */
static uint32_t estado;

static uint32_t aleatorio(void)
{
    estado ^= estado << 13;
    estado ^= estado >> 17;
    estado ^= estado << 5;
    return estado;
}

int gerar_arquivo_pacientes(const char *caminho, int n, unsigned int semente)
{
    FILE *f = fopen(caminho, "w");
    if (!f) {
        printf("ERRO: nao foi possivel criar %s\n", caminho);
        return 0;
    }

    estado = semente ? semente : 2463534242u;

    fprintf(f, "%d\n", n);
    for (int i = 1; i <= n; i++) {
        int gravidade = (int) (aleatorio() % 5) + 1;      /* 1 a 5 */
        int segundos  = (int) (aleatorio() % 86400);      /* 00:00:00 a 23:59:59 */
        fprintf(f, "%d;%d;%02d:%02d:%02d\n", i, gravidade,
                segundos / 3600, (segundos / 60) % 60, segundos % 60);
    }

    fclose(f);
    return 1;
}
