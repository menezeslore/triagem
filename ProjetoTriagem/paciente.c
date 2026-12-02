#include <stdio.h>
#include <stdlib.h>
#include "paciente.h"

const char *nome_gravidade(int gravidade)
{
    switch (gravidade) {
        case 1: return "Vermelho (emergencia)";
        case 2: return "Laranja (muito urgente)";
        case 3: return "Amarelo (urgente)";
        case 4: return "Verde (pouco urgente)";
        case 5: return "Azul (nao urgente)";
        default: return "Desconhecido";
    }
}

void formata_hora(int segundos, char *saida)
{
    sprintf(saida, "%02d:%02d:%02d", segundos / 3600, (segundos / 60) % 60, segundos % 60);
}

/*
 * Formato do arquivo de entrada:
 *   primeira linha: quantidade de pacientes
 *   demais linhas : id;gravidade;HH:MM:SS
 */
Paciente *carregar_pacientes(const char *caminho, int *quantidade)
{
    FILE *f = fopen(caminho, "r");
    if (!f) {
        printf("ERRO: nao foi possivel abrir %s\n", caminho);
        return NULL;
    }

    int n;
    if (fscanf(f, "%d", &n) != 1 || n <= 0) {
        printf("ERRO: cabecalho invalido em %s\n", caminho);
        fclose(f);
        return NULL;
    }

    Paciente *v = (Paciente *) malloc((size_t) n * sizeof(Paciente));
    if (!v) {
        printf("ERRO: memoria insuficiente para %d pacientes\n", n);
        fclose(f);
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        int hh, mm, ss;
        if (fscanf(f, "%d;%d;%d:%d:%d", &v[i].id, &v[i].gravidade, &hh, &mm, &ss) != 5) {
            printf("ERRO: linha %d invalida em %s\n", i + 2, caminho);
            free(v);
            fclose(f);
            return NULL;
        }
        v[i].hora_chegada = hh * 3600 + mm * 60 + ss;
        v[i].chave = monta_chave(v[i].gravidade, v[i].hora_chegada, v[i].id);
    }

    fclose(f);
    *quantidade = n;
    return v;
}

int verificar_ordenacao(const Paciente *v, int n)
{
    for (int i = 1; i < n; i++)
        if (compara_prioridade(&v[i - 1], &v[i]) > 0)
            return 0;
    return 1;
}

int filas_iguais(const Paciente *a, const Paciente *b, int n)
{
    for (int i = 0; i < n; i++)
        if (a[i].id != b[i].id)
            return 0;
    return 1;
}

/* Grava os 'limite' primeiros pacientes da ordem de atendimento. */
int salvar_ordem_atendimento(const char *caminho, const Paciente *v, int n, int limite)
{
    FILE *f = fopen(caminho, "w");
    if (!f) return 0;

    if (limite > n) limite = n;
    fprintf(f, "ORDEM DE ATENDIMENTO - %d pacientes na fila (mostrando os %d primeiros)\n", n, limite);
    fprintf(f, "Criterio: gravidade (Manchester 1..5) e, em empate, hora de chegada\n\n");
    fprintf(f, "%-8s %-10s %-10s %-9s %s\n", "Posicao", "ID", "Gravidade", "Chegada", "Classificacao");

    char hora[16];
    for (int i = 0; i < limite; i++) {
        formata_hora(v[i].hora_chegada, hora);
        fprintf(f, "%-8d %-10d %-10d %-9s %s\n", i + 1, v[i].id, v[i].gravidade, hora,
                nome_gravidade(v[i].gravidade));
    }

    fclose(f);
    return 1;
}
