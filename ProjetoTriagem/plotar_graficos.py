"""
Plota os graficos do experimento Selection Sort x Heap Sort (triagem de pronto-socorro).

Le resultados/resultados.csv (gerado pelo programa em C) e salva em resultados/graficos/:
  1_comparativo_linear.png   - os dois algoritmos, escala linear
  2_comparativo_log.png      - os dois algoritmos, eixo de tempo em escala logaritmica
  3_selection_sort.png       - Selection Sort com barras de desvio padrao
  4_heap_sort.png            - Heap Sort com barras de desvio padrao

Requisito: pip install matplotlib
Uso: python plotar_graficos.py   (executado automaticamente ao final do programa em C)
"""
import csv
import os
import sys

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.ticker import FuncFormatter
except ImportError:
    print("matplotlib nao encontrado. Instale com: pip install matplotlib")
    sys.exit(1)

PASTA = os.path.dirname(os.path.abspath(__file__))
ARQ_CSV = os.path.join(PASTA, "resultados", "resultados.csv")
PASTA_GRAF = os.path.join(PASTA, "resultados", "graficos")

COR = {"Selection Sort": "#257de0", "Heap Sort": "#f47230"}
TEXTO = "#191919"
TEXTO_2 = "#666666"
GRADE = "#e6e6e6"


def ler_resultados():
    dados = {}
    with open(ARQ_CSV, newline="", encoding="utf-8") as f:
        for linha in csv.DictReader(f):
            alg = linha["algoritmo"]
            d = dados.setdefault(alg, {"n": [], "t": [], "dp": []})
            d["n"].append(int(linha["quantidade"]))
            d["t"].append(float(linha["tempo_medio_s"]))
            d["dp"].append(float(linha["desvio_padrao_s"]))
    return dados


def estilo(ax, titulo, subtitulo):
    ax.set_title(titulo, loc="left", fontsize=14, color=TEXTO, fontweight="bold", pad=22)
    ax.text(0, 1.02, subtitulo, transform=ax.transAxes, fontsize=10, color=TEXTO_2)
    ax.set_xlabel("Quantidade de pacientes na fila", color=TEXTO_2)
    ax.set_ylabel("Tempo (s)", color=TEXTO_2)
    ax.grid(True, color=GRADE, linewidth=0.8)
    ax.set_axisbelow(True)
    for lado in ("top", "right"):
        ax.spines[lado].set_visible(False)
    for lado in ("left", "bottom"):
        ax.spines[lado].set_color("#bbbbbb")
    ax.tick_params(colors=TEXTO_2)
    ax.xaxis.set_major_formatter(FuncFormatter(lambda x, _: f"{x / 1000:.0f}k" if x < 1e6 else "1M"))


def linha(ax, alg, d, rotulo_final=True):
    ax.errorbar(d["n"], d["t"], yerr=d["dp"], color=COR[alg], linewidth=2, marker="o",
                markersize=7, markeredgecolor="white", markeredgewidth=1.5,
                capsize=4, elinewidth=1.2, label=alg)
    if rotulo_final:
        ax.annotate(f"{d['t'][-1]:.4g} s", (d["n"][-1], d["t"][-1]), xytext=(8, 0),
                    textcoords="offset points", va="center", fontsize=9, color=TEXTO)


def salvar(fig, nome):
    caminho = os.path.join(PASTA_GRAF, nome)
    fig.tight_layout()
    fig.savefig(caminho, dpi=150)
    plt.close(fig)
    print("  grafico salvo:", os.path.relpath(caminho, PASTA))


def main():
    if not os.path.exists(ARQ_CSV):
        print("Arquivo nao encontrado:", ARQ_CSV)
        sys.exit(1)
    os.makedirs(PASTA_GRAF, exist_ok=True)
    dados = ler_resultados()
    ordem = [a for a in ("Selection Sort", "Heap Sort") if a in dados]

    # 1) comparativo linear
    fig, ax = plt.subplots(figsize=(10, 6))
    for alg in ordem:
        linha(ax, alg, dados[alg])
    estilo(ax, "Selection Sort x Heap Sort - tempo para montar a fila de atendimento",
           "Media das repeticoes, barras = desvio padrao. Escala linear: o Heap Sort fica colado no zero.")
    ax.legend(frameon=False, loc="upper left")
    ax.margins(x=0.08)
    salvar(fig, "1_comparativo_linear.png")

    # 2) comparativo log
    fig, ax = plt.subplots(figsize=(10, 6))
    for alg in ordem:
        linha(ax, alg, dados[alg])
    ax.set_yscale("log")
    estilo(ax, "Selection Sort x Heap Sort - escala logaritmica",
           "Eixo de tempo em log para mostrar as duas curvas: O(n^2) contra O(n log n).")
    ax.set_ylabel("Tempo (s) - escala log", color=TEXTO_2)
    ax.legend(frameon=False, loc="center right")
    ax.margins(x=0.08)
    salvar(fig, "2_comparativo_log.png")

    # 3 e 4) individuais
    for i, alg in enumerate(ordem, start=3):
        fig, ax = plt.subplots(figsize=(10, 6))
        linha(ax, alg, dados[alg])
        complexidade = "O(n^2)" if alg.startswith("Selection") else "O(n log n)"
        estilo(ax, f"{alg} - {complexidade}", "Tempo medio por tamanho de entrada, barras = desvio padrao.")
        ax.set_ylim(bottom=0)
        ax.margins(x=0.08)
        salvar(fig, f"{i}_{alg.lower().replace(' ', '_')}.png")


if __name__ == "__main__":
    main()
