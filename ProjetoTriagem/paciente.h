#ifndef PACIENTE_H
#define PACIENTE_H

/*
 * Registro de um paciente na fila do pronto-socorro.
 *
 * gravidade segue o Protocolo de Manchester:
 *   1 = Vermelho (emergencia)      -> atendido primeiro
 *   2 = Laranja  (muito urgente)
 *   3 = Amarelo  (urgente)
 *   4 = Verde    (pouco urgente)
 *   5 = Azul     (nao urgente)     -> atendido por ultimo
 *
 * hora_chegada e guardada em segundos desde 00:00:00 (0 a 86399).
 */
typedef struct {
    long long chave;      /* prioridade compactada (ver monta_chave) */
    int id;
    int gravidade;
    int hora_chegada;
} Paciente;

/*
 * A prioridade e compactada em um unico inteiro de 64 bits:
 *   [gravidade | hora_chegada (17 bits) | id (21 bits)]
 * Comparar duas chaves equivale a comparar gravidade, depois hora de
 * chegada e depois id - mas com uma unica comparacao, o que deixa a
 * ordenacao bem mais rapida. Os dois algoritmos usam a mesma chave.
 */
static inline long long monta_chave(int gravidade, int hora_chegada, int id)
{
    return ((long long) gravidade << 38) | ((long long) hora_chegada << 21) | (long long) id;
}

/*
 * Criterio da ordem de atendimento (usado pelos DOIS algoritmos):
 *   1) menor nivel de gravidade primeiro (1 = mais grave);
 *   2) empate na gravidade: quem chegou antes;
 *   3) empate total: menor id (garante uma ordem unica, assim os dois
 *      algoritmos produzem exatamente a mesma fila e podem ser conferidos).
 * Retorna < 0 se 'a' deve ser atendido antes de 'b'.
 */
static inline int compara_prioridade(const Paciente *a, const Paciente *b)
{
    return (a->chave > b->chave) - (a->chave < b->chave);
}

const char *nome_gravidade(int gravidade);
void formata_hora(int segundos, char *saida);   /* saida com pelo menos 9 bytes */

Paciente *carregar_pacientes(const char *caminho, int *quantidade);
int verificar_ordenacao(const Paciente *v, int n);
int filas_iguais(const Paciente *a, const Paciente *b, int n);
int salvar_ordem_atendimento(const char *caminho, const Paciente *v, int n, int limite);

#endif
