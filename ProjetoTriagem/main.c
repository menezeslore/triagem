/*
 * PROJETO DE ESTRUTURA DE DADOS - Selection Sort x Heap Sort
 * Problema: triagem de pronto-socorro.
 *
 * Cada paciente tem nivel de gravidade (Manchester 1..5) e hora de chegada
 * aleatorios. Os dois algoritmos montam a ordem de atendimento (mais grave
 * primeiro; em empate, quem chegou antes) e o programa mede, em segundos,
 * quanto tempo cada um leva para cada tamanho de entrada.
 *
 * Tudo roda de uma vez:
 *   1) cria as pastas dados/ e resultados/;
 *   2) gera os arquivos de entrada que ainda nao existirem;
 *   3) para cada arquivo, ordena com os dois algoritmos REPETICOES vezes;
 *   4) grava tempo medio e desvio padrao em resultados/;
 *   5) chama o script Python que plota os graficos.
 *
 * Uso: ProjetoTriagem [repeticoes] [continuar]
 *   repeticoes : quantas vezes cada medicao e repetida (padrao: REPETICOES_PADRAO)
 *   continuar  : reaproveita o que ja esta em resultados/resultados.csv e mede
 *                apenas os tamanhos que faltam (util se a execucao foi interrompida)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define CRIAR_PASTA(p) _mkdir(p)
#else
#define CRIAR_PASTA(p) mkdir(p, 0755)
#endif

#include "paciente.h"
#include "selection_sort.h"
#include "heap_sort.h"
#include "gerador.h"

#define REPETICOES_PADRAO 3
#define MAX_REPETICOES    50
#define PASTA_DADOS       "dados"
#define PASTA_RESULTADOS  "resultados"
#define PASTA_ORDEM       "resultados/ordem_atendimento"
#define PASTA_GRAFICOS    "resultados/graficos"
#define PACIENTES_LISTADOS 100

static const int TAMANHOS[] = {100000, 200000, 400000, 600000, 800000, 900000, 1000000};
#define QTD_TAMANHOS ((int) (sizeof(TAMANHOS) / sizeof(TAMANHOS[0])))

typedef void (*FuncaoOrdenacao)(Paciente *, int);

typedef struct {
    const char *nome;
    const char *arquivo;    /* resultados/<arquivo>.txt */
    FuncaoOrdenacao ordenar;
} Algoritmo;

static const Algoritmo ALGORITMOS[] = {
    {"Selection Sort", "selection_sort", selection_sort},
    {"Heap Sort",      "heap_sort",      heap_sort}
};
#define QTD_ALGORITMOS 2

static int arquivo_existe(const char *caminho)
{
    struct stat st;
    return stat(caminho, &st) == 0;
}

static void media_desvio(const double *t, int r, double *media, double *desvio)
{
    double soma = 0.0;
    for (int i = 0; i < r; i++) soma += t[i];
    *media = soma / r;

    double acc = 0.0;
    for (int i = 0; i < r; i++) acc += (t[i] - *media) * (t[i] - *media);
    *desvio = (r > 1) ? sqrt(acc / (r - 1)) : 0.0;   /* desvio padrao amostral */
}

static void caminho_dados(char *buf, int n)
{
    sprintf(buf, "%s/pacientes_%d.txt", PASTA_DADOS, n);
}

/* Le resultados.csv de uma execucao anterior e marca os tamanhos ja medidos. */
static int carregar_anteriores(double media[][QTD_TAMANHOS], double desvio[][QTD_TAMANHOS],
                               int feito[][QTD_TAMANHOS])
{
    FILE *f = fopen(PASTA_RESULTADOS "/resultados.csv", "r");
    if (!f) return 0;

    char linha[256], nome[64];
    int n, reps, lidos = 0;
    double m, d;
    if (!fgets(linha, sizeof linha, f)) { fclose(f); return 0; }   /* cabecalho */

    while (fgets(linha, sizeof linha, f)) {
        if (sscanf(linha, "%63[^,],%d,%lf,%lf,%d", nome, &n, &m, &d, &reps) != 5) continue;
        for (int a = 0; a < QTD_ALGORITMOS; a++) {
            if (strcmp(nome, ALGORITMOS[a].nome) != 0) continue;
            for (int k = 0; k < QTD_TAMANHOS; k++) {
                if (TAMANHOS[k] == n) {
                    media[a][k] = m;
                    desvio[a][k] = d;
                    feito[a][k] = 1;
                    lidos++;
                }
            }
        }
    }
    fclose(f);
    return lidos;
}

static void chamar_plotagem(void)
{
    printf("\nGerando graficos (plotar_graficos.py)...\n");
#ifdef _WIN32
    if (system("python plotar_graficos.py") != 0 && system("py plotar_graficos.py") != 0)
#else
    if (system("python3 plotar_graficos.py") != 0 && system("python plotar_graficos.py") != 0)
#endif
        printf("AVISO: nao consegui rodar o Python. Os dados estao em resultados/ e voce\n"
               "pode gerar os graficos depois com: python plotar_graficos.py\n");
}

int main(int argc, char *argv[])
{
    int repeticoes = REPETICOES_PADRAO;
    int continuar = (argc > 2 && strcmp(argv[2], "continuar") == 0);
    if (argc > 1) {
        repeticoes = atoi(argv[1]);
        if (repeticoes < 1) repeticoes = 1;
        if (repeticoes > MAX_REPETICOES) repeticoes = MAX_REPETICOES;
    }

    printf("==============================================================\n");
    printf(" TRIAGEM DE PRONTO-SOCORRO - Selection Sort x Heap Sort\n");
    printf(" Repeticoes por medicao: %d | Clock: segundos (clock()/CLOCKS_PER_SEC)\n", repeticoes);
    printf("==============================================================\n\n");

    CRIAR_PASTA(PASTA_DADOS);
    CRIAR_PASTA(PASTA_RESULTADOS);
    CRIAR_PASTA(PASTA_ORDEM);
    CRIAR_PASTA(PASTA_GRAFICOS);

    /* ---------- 1) dados de entrada ---------- */
    char caminho[256];
    for (int k = 0; k < QTD_TAMANHOS; k++) {
        caminho_dados(caminho, TAMANHOS[k]);
        if (arquivo_existe(caminho)) {
            printf("[dados] %-32s ja existe\n", caminho);
        } else {
            printf("[dados] gerando %-24s ... ", caminho);
            fflush(stdout);
            unsigned int semente = (unsigned int) time(NULL) ^ (unsigned int) (TAMANHOS[k] * 2654435761u);
            if (!gerar_arquivo_pacientes(caminho, TAMANHOS[k], semente)) return 1;
            printf("ok\n");
        }
    }

    /* ---------- 2) arquivos de resultado ---------- */
    double tabela_media[QTD_ALGORITMOS][QTD_TAMANHOS] = {{0}};
    double tabela_desvio[QTD_ALGORITMOS][QTD_TAMANHOS] = {{0}};
    int feito[QTD_ALGORITMOS][QTD_TAMANHOS] = {{0}};

    if (continuar) {
        int lidos = carregar_anteriores(tabela_media, tabela_desvio, feito);
        if (lidos == 0) continuar = 0;   /* nada para continuar: comeca do zero */
        else printf("\nModo continuar: %d medicoes anteriores reaproveitadas.\n", lidos);
    }

    const char *modo = continuar ? "a" : "w";
    FILE *csv = fopen(PASTA_RESULTADOS "/resultados.csv", modo);
    FILE *det = fopen(PASTA_RESULTADOS "/tempos_detalhados.csv", modo);
    FILE *txt[QTD_ALGORITMOS];
    if (!csv || !det) { printf("ERRO: nao foi possivel criar arquivos em resultados/\n"); return 1; }

    if (!continuar) {
        fprintf(csv, "algoritmo,quantidade,tempo_medio_s,desvio_padrao_s,repeticoes\n");
        fprintf(det, "algoritmo,quantidade,repeticao,tempo_s\n");
    }
    for (int a = 0; a < QTD_ALGORITMOS; a++) {
        sprintf(caminho, "%s/%s.txt", PASTA_RESULTADOS, ALGORITMOS[a].arquivo);
        txt[a] = fopen(caminho, modo);
        if (!txt[a]) { printf("ERRO: nao foi possivel criar %s\n", caminho); return 1; }
        if (!continuar)
            fprintf(txt[a], "# %s - quantidade  tempo_medio(s)  desvio_padrao(s)\n", ALGORITMOS[a].nome);
    }

    time_t inicio_geral = time(NULL);

    /* ---------- 3) benchmark ---------- */
    for (int k = 0; k < QTD_TAMANHOS; k++) {
        if (feito[0][k] && feito[1][k]) {
            printf("\n--- %d pacientes: ja medido, pulando ---\n", TAMANHOS[k]);
            continue;
        }

        int n = 0;
        caminho_dados(caminho, TAMANHOS[k]);
        Paciente *original = carregar_pacientes(caminho, &n);
        if (!original) return 1;

        Paciente *trabalho  = (Paciente *) malloc((size_t) n * sizeof(Paciente));
        Paciente *resultado[QTD_ALGORITMOS];
        for (int a = 0; a < QTD_ALGORITMOS; a++)
            resultado[a] = (Paciente *) malloc((size_t) n * sizeof(Paciente));
        if (!trabalho || !resultado[0] || !resultado[1]) { printf("ERRO: memoria insuficiente\n"); return 1; }

        printf("\n--- %d pacientes ---\n", n);

        for (int a = 0; a < QTD_ALGORITMOS; a++) {
            double tempos[MAX_REPETICOES];

            for (int r = 0; r < repeticoes; r++) {
                memcpy(trabalho, original, (size_t) n * sizeof(Paciente));

                clock_t ini = clock();
                ALGORITMOS[a].ordenar(trabalho, n);
                clock_t fim = clock();

                tempos[r] = (double) (fim - ini) / CLOCKS_PER_SEC;
                fprintf(det, "%s,%d,%d,%.6f\n", ALGORITMOS[a].nome, n, r + 1, tempos[r]);
                fflush(det);
                printf("  %-15s rep %d/%d: %12.6f s\n", ALGORITMOS[a].nome, r + 1, repeticoes, tempos[r]);

                if (r == 0) {
                    if (!verificar_ordenacao(trabalho, n)) {
                        printf("ERRO: %s nao ordenou corretamente!\n", ALGORITMOS[a].nome);
                        return 1;
                    }
                    memcpy(resultado[a], trabalho, (size_t) n * sizeof(Paciente));
                }
            }

            double media, desvio;
            media_desvio(tempos, repeticoes, &media, &desvio);
            tabela_media[a][k] = media;
            tabela_desvio[a][k] = desvio;

            fprintf(csv, "%s,%d,%.6f,%.6f,%d\n", ALGORITMOS[a].nome, n, media, desvio, repeticoes);
            fprintf(txt[a], "%d %.6f %.6f\n", n, media, desvio);
            fflush(csv);
            fflush(txt[a]);
            printf("  %-15s media = %.6f s | desvio = %.6f s\n", ALGORITMOS[a].nome, media, desvio);
        }

        /* os dois algoritmos devem gerar exatamente a mesma fila */
        if (!filas_iguais(resultado[0], resultado[1], n)) {
            printf("ERRO: as filas do Selection Sort e do Heap Sort sao diferentes!\n");
            return 1;
        }
        printf("  Filas conferidas: os dois algoritmos geraram a mesma ordem de atendimento.\n");

        sprintf(caminho, "%s/ordem_atendimento_%d.txt", PASTA_ORDEM, n);
        salvar_ordem_atendimento(caminho, resultado[1], n, PACIENTES_LISTADOS);

        free(original);
        free(trabalho);
        for (int a = 0; a < QTD_ALGORITMOS; a++) free(resultado[a]);
    }

    fclose(csv);
    fclose(det);
    for (int a = 0; a < QTD_ALGORITMOS; a++) fclose(txt[a]);

    /* ---------- 4) resumo ---------- */
    FILE *res = fopen(PASTA_RESULTADOS "/resumo.txt", "w");
    printf("\n==============================================================\n");
    printf("%-10s | %-24s | %-24s | %s\n", "Pacientes", "Selection Sort (s)", "Heap Sort (s)", "Razao");
    printf("--------------------------------------------------------------\n");
    if (res) {
        fprintf(res, "RESUMO - Selection Sort x Heap Sort (triagem de pronto-socorro)\n");
        fprintf(res, "Tempo medio e desvio padrao de %d repeticoes, em segundos\n\n", repeticoes);
        fprintf(res, "%-10s | %-24s | %-24s | %s\n", "Pacientes", "Selection Sort (s)", "Heap Sort (s)", "Razao");
    }
    for (int k = 0; k < QTD_TAMANHOS; k++) {
        char s[64], h[64];
        sprintf(s, "%.4f +- %.4f", tabela_media[0][k], tabela_desvio[0][k]);
        sprintf(h, "%.4f +- %.4f", tabela_media[1][k], tabela_desvio[1][k]);
        double razao = tabela_media[1][k] > 0 ? tabela_media[0][k] / tabela_media[1][k] : 0.0;
        printf("%-10d | %-24s | %-24s | %.0fx\n", TAMANHOS[k], s, h, razao);
        if (res) fprintf(res, "%-10d | %-24s | %-24s | %.0fx\n", TAMANHOS[k], s, h, razao);
    }
    long total = (long) difftime(time(NULL), inicio_geral);
    printf("\nTempo total do experimento: %ldh %02ldmin %02lds\n", total / 3600, (total / 60) % 60, total % 60);
    if (res) {
        fprintf(res, "\nTempo total do experimento: %ldh %02ldmin %02lds\n", total / 3600, (total / 60) % 60, total % 60);
        fclose(res);
    }

    /* ---------- 5) graficos ---------- */
    chamar_plotagem();

    printf("\nConcluido. Veja a pasta resultados/.\n");
    return 0;
}
