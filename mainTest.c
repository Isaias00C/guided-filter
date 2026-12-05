/*
 * mainTest.c
 *
 * Programa de teste do self-guided filter (filtro guiado em que a imagem
 * de guia é a própria imagem de entrada, o que resulta em um filtro de
 * suavização que preserva bordas).
 *
 * Fluxo geral:
 *   1. Lê uma imagem PGM (80x80) passada pela linha de comando.
 *   2. Aplica o filtro escolhido com os parâmetros radius e eps,
 *      medindo o tempo de execução apenas do filtro (após um aquecimento).
 *   3. Grava a imagem filtrada em PGM (P2) na mesma pasta do executável.
 *   4. Mostra o pico de RAM do processo.
 *
 * Uso:
 *   programa.exe <imagem_entrada.pgm> <imagem_saida.pgm> [original|melhorado]
 *
 *   original  - guidedFilterSelf, de filter.c (padrão)
 *   melhorado - guidedFilterSelfMelhorado, de filter_melhorado.c
 *               (menos tempo, mais memória)
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>   /* GetModuleFileNameA e MAX_PATH (específicos do Windows) */
#include <psapi.h>     /* GetProcessMemoryInfo (compilar com -lpsapi) */

#include "common.h"    /* MAX_ROWS, MAX_COLS e MAX_PIXELS */

#define REPETICOES 200 /* quantas vezes o filtro é executado na medição de tempo */

/* Funções já existentes no seu projeto (implementadas em inout.c) */

/* Lê um PGM (P5 ou P2) de fp para o buffer image e devolve altura/largura */
void ReadPGM(FILE *fp, unsigned char *image, int *rows, int *cols);

/* Grava o buffer output como PGM ASCII (P2) em fp */
void WritePGM(int rows, int cols,
              unsigned char *input,
              unsigned char *output,
              FILE *fp);

/* Novo self-guided filter
 *   src    - imagem de entrada (também usada como guia)
 *   dest   - imagem filtrada (saída)
 *   radius - raio da janela do filtro (janela de lado 2*radius+1)
 *   eps    - fator de regularização: valores maiores suavizam mais,
 *            valores menores preservam mais as bordas
 *   rows, cols - dimensões da imagem
 * Retorna 0 em caso de sucesso e valor diferente de zero em caso de erro.
 */
int guidedFilterSelf(const uint8_t *src,
                     uint8_t *dest,
                     int radius,
                     float eps,
                     int rows,
                     int cols);

/* Mesmos parâmetros e retorno, implementado em filter_melhorado.c */
int guidedFilterSelfMelhorado(const uint8_t *src,
                              uint8_t *dest,
                              int radius,
                              float eps,
                              int rows,
                              int cols);

/* Ponteiro para qualquer um dos dois filtros */
typedef int (*Filtro)(const uint8_t *, uint8_t *, int, float, int, int);

int main(int argc, char *argv[])
{
    FILE *fp;
    int rows, cols;

    /* Parâmetros do filtro (fixos neste teste) */
    int radius = 2;        /* janela de 5x5 pixels */
    float eps = 0.04f;     /* regularização; imagem é normalizada internamente pelo filtro */

    /* Buffers estáticos (sem malloc), dimensionados pelos limites de common.h.
       Ficam em memória estática para não estourar a pilha. */
    static uint8_t input[MAX_PIXELS];
    static uint8_t output[MAX_PIXELS];

    char exePath[MAX_PATH];     /* caminho completo do executável (depois, só a pasta) */
    char outputPath[MAX_PATH];  /* caminho final do arquivo de saída */

    /* Uso:
       programa.exe "C:\caminho\imagem.pgm" saida.pgm melhorado
       Entrada e saída são obrigatórias; o filtro é opcional.
    */
    if (argc != 3 && argc != 4) {
        printf("Uso: %s <imagem_entrada.pgm> <imagem_saida.pgm> [original|melhorado]\n",
               argv[0]);
        return 1;
    }

    /* Escolhe o filtro pelo terceiro argumento */
    const char *nomeFiltro = (argc == 4) ? argv[3] : "original";
    Filtro filtro;

    if (strcmp(nomeFiltro, "original") == 0) {
        filtro = guidedFilterSelf;
    } else if (strcmp(nomeFiltro, "melhorado") == 0) {
        filtro = guidedFilterSelfMelhorado;
    } else {
        printf("Filtro desconhecido: %s (use original ou melhorado)\n", nomeFiltro);
        return 1;
    }

    /* Abre a imagem de entrada em modo binário ("rb"), necessário para PGM P5 */
    fp = fopen(argv[1], "rb");

    if (fp == NULL) {
        printf("Erro ao abrir: %s\n", argv[1]);
        return 1;
    }

    /* Lê o PGM para o buffer input e obtém as dimensões.
       Obs.: ReadPGM já fecha o arquivo internamente. */
    ReadPGM(fp, input, &rows, &cols);

    /* Verifica o tamanho: este teste só aceita imagens 80x80
       (compatível com MAX_ROWS/MAX_COLS definidos em common.h) */
    if (rows != 80 || cols != 80) {
        printf("Erro: imagem deve ser 80x80.\n");
        return 1;
    }

    /* Mostra os parâmetros utilizados na execução */
    printf("Filtro: %s\n", nomeFiltro);
    printf("Imagem: %dx%d\n", rows, cols);
    printf("Radius: %d\n", radius);
    printf("Eps: %.4f\n", eps);

    /* Aplica o filtro escolhido várias vezes e mede apenas o tempo do
       algoritmo: leitura, escrita de arquivo e printf ficam fora da medição.
       Cada repetição filtra a mesma input e sobrescreve output. */
    LARGE_INTEGER freq, inicio, fim;
    double total = 0.0, menor = 1e30, maior = 0.0;

    QueryPerformanceFrequency(&freq);   /* contagens do cronômetro por segundo */

    /* Aquecimento: uma execução fora da medição, para carregar código e
       dados no cache antes de cronometrar */
    if (filtro(input, output, radius, eps, rows, cols) != 0) {
        printf("Erro no Guided Filter.\n");
        return 1;
    }

    for (int i = 0; i < REPETICOES; i++) {
        QueryPerformanceCounter(&inicio);
        int status = filtro(input, output, radius, eps, rows, cols);
        QueryPerformanceCounter(&fim);

        /* Retorno diferente de zero indica falha (parâmetros inválidos, por exemplo). */
        if (status != 0) {
            printf("Erro no Guided Filter.\n");
            return 1;
        }

        double ms = (fim.QuadPart - inicio.QuadPart) * 1000.0 / freq.QuadPart;
        total += ms;
        if (ms < menor) menor = ms;
        if (ms > maior) maior = ms;
    }

    /* O texto "Tempo medio" é lido pelo benchmark.ps1 */
    printf("Tempo medio do filtro (%d repeticoes): %.4f ms\n",
           REPETICOES, total / REPETICOES);
    printf("Min: %.4f ms | Max: %.4f ms\n", menor, maior);

    /* Descobre a pasta do .exe: obtém o caminho completo do executável
       (independe do diretório de trabalho atual) */
    GetModuleFileNameA(NULL, exePath, MAX_PATH);

    {
        /* Corta o caminho logo após a última barra invertida, removendo
           o nome do executável e mantendo apenas a pasta (com a barra final) */
        char *lastSlash = strrchr(exePath, '\\');

        if (lastSlash != NULL)
            *(lastSlash + 1) = '\0';
        else
            exePath[0] = '\0';   /* sem barra: usa caminho relativo (pasta atual) */
    }

    /* Resultado será salvo ao lado do .exe: pasta + nome informado em argv[2] */
    snprintf(outputPath, MAX_PATH, "%s%s", exePath, argv[2]);

    /* Abre o arquivo de saída para escrita (o PGM P2 é texto, mas "wb"
       evita a conversão de quebras de linha no Windows) */
    fp = fopen(outputPath, "wb");

    if (fp == NULL) {
        printf("Erro ao criar arquivo de saida.\n");
        return 1;
    }

    /* Grava a imagem filtrada (output) em formato PGM P2.
       O parâmetro input é recebido pela função mas não é utilizado por ela. */
    WritePGM(rows, cols, input, output, fp);
    fclose(fp);

    printf("Resultado salvo em:\n%s\n", outputPath);

    /* Pico de RAM do processo inteiro (código, pilha, buffers e bibliotecas),
       não apenas do filtro. O texto "Pico de RAM" é lido pelo benchmark.ps1 */
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        printf("Pico de RAM do processo (Windows): %.2f KB (%zu bytes)\n",
               pmc.PeakWorkingSetSize / 1024.0,
               (size_t)pmc.PeakWorkingSetSize);
    }

    return 0;
}
