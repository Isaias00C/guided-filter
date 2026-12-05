"""Mostra em uma janela o boxplot dos tempos medidos pelo benchmark.ps1.

Nada e salvo em disco: os tempos (em ms) chegam como argumentos.

Uso:
    python boxplot.py [--titulo TEXTO] 1.73 1.74 1.72 ...
"""

import argparse
import statistics

import matplotlib.pyplot as plt

AZUL = "#2a78d6"
AZUL_CLARO = "#cde2fb"
FUNDO = "#fcfcfb"
TEXTO = "#0b0b0b"
TEXTO_FRACO = "#52514e"
GRADE = "#e4e3df"


def br(valor, casas=4):
    """Numero com virgula decimal."""
    return f"{valor:.{casas}f}".replace(".", ",")


def montar_figura(tempos, titulo):
    fig, ax = plt.subplots(figsize=(7, 7), facecolor=FUNDO)
    ax.set_facecolor(FUNDO)

    caixa = ax.boxplot(
        tempos,
        orientation="vertical",
        positions=[1.0],
        widths=0.4,
        patch_artist=True,
        boxprops=dict(facecolor=AZUL_CLARO, edgecolor=AZUL, linewidth=1.5),
        medianprops=dict(color=TEXTO, linewidth=2),
        whiskerprops=dict(color=AZUL, linewidth=1.5),
        capprops=dict(color=AZUL, linewidth=1.5),
        flierprops=dict(marker="o", markersize=8, markerfacecolor=FUNDO,
                        markeredgecolor=AZUL, markeredgewidth=1.5),
    )

    mediana = statistics.median(tempos)
    ax.annotate(f"mediana {br(mediana)} ms", (1.2, mediana),
                xytext=(8, 0), textcoords="offset points",
                ha="left", va="center", color=TEXTO)

    maximo = max(tempos)
    ax.annotate(f"máximo {br(maximo)} ms\nexecução {tempos.index(maximo) + 1}",
                (1.0, maximo), xytext=(12, 0), textcoords="offset points",
                ha="left", va="center", color=TEXTO_FRACO, fontsize=9)

    resumo = (f"n = {len(tempos)}   média {br(statistics.mean(tempos))} ms   "
              f"mínimo {br(min(tempos))} ms")
    if len(tempos) > 1:
        resumo += f"\ndesvio padrão {br(statistics.stdev(tempos))} ms"
    resumo += f"   outliers: {len(caixa['fliers'][0].get_ydata())}"

    fig.suptitle(titulo, x=0.04, ha="left", color=TEXTO, fontsize=12,
                 fontweight="bold")
    ax.set_title(resumo, loc="left", color=TEXTO_FRACO, fontsize=9.5, pad=14)
    ax.set_ylabel("tempo médio por execução (ms)", color=TEXTO_FRACO)
    ax.set_xlim(0.4, 1.8)
    ax.set_xticks([])
    ax.margins(y=0.08)
    ax.tick_params(colors=TEXTO_FRACO, length=0)
    ax.yaxis.set_major_formatter(lambda v, _: br(v, 3))
    ax.grid(axis="y", color=GRADE, linewidth=0.8)
    ax.set_axisbelow(True)
    for lado in ("top", "right", "bottom"):
        ax.spines[lado].set_visible(False)
    ax.spines["left"].set_color(GRADE)

    fig.tight_layout()
    return fig


def main():
    parser = argparse.ArgumentParser(description="Boxplot dos tempos do benchmark")
    parser.add_argument("tempos", type=float, nargs="+", help="tempos em ms")
    parser.add_argument("--titulo", default="Tempo do Guided Filter")
    args = parser.parse_args()

    montar_figura(args.tempos, args.titulo)
    plt.show()


if __name__ == "__main__":
    main()
