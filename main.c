
/* Guided Image Filtering by by Kaiming He, Jian Sun, and Xiaoou Tang, in ECCV 2010 (Oral)

%   GUIDEDFILTER   O(1) time implementation of guided filter
%
%   - guidance image: I (should be a gray-scale/single channel image)
%   - filtering input image: p (should be a gray-scale/single channel image)
%   - local window radius: r
%   - regularization parameter: eps

*/
#include <stdint.h>
#include "common.h"
#include "image_flash.h"

#ifdef _WIN32
#include <stdio.h>
#include <windows.h>    /* QueryPerformanceCounter */
#include <psapi.h>      /* GetProcessMemoryInfo (compilar com -lpsapi) */
/* Implementada em inout.c; usada só no teste no PC */
void WritePGM(int rows, int cols,
              unsigned char *input,
              unsigned char *output,
              FILE *fp);
#endif

int guidedFilterSelf(const uint8_t *src,
                     uint8_t *dest,
                     int radius,
                     float eps,
                     int rows,
                     int cols);

#define RADIUS 2
#define EPS    0.01f    /* no domínio normalizado [0,1] */

/*
 * Cada pixel de saída depende de vizinhos a até 2*RADIUS de distância
 * (RADIUS para escolher as janelas e mais RADIUS dentro de cada janela).
 * Por isso cada bloco leva uma margem desse tamanho, e só o miolo
 * (CORE x CORE) é aproveitado. Sem a margem apareceriam emendas.
 */
#define MARGIN (2 * RADIUS)
#define CORE   (BLOCK_SIZE - 2 * MARGIN)

#if BLOCK_SIZE > MAX_ROWS || BLOCK_SIZE > MAX_COLS
#error "BLOCK_SIZE maior que o limite aceito pelo filtro (common.h)"
#endif
#if BLOCK_SIZE <= 4 * RADIUS
#error "BLOCK_SIZE pequeno demais para o RADIUS escolhido"
#endif
#if IMG_ROWS < BLOCK_SIZE || IMG_COLS < BLOCK_SIZE
#error "A imagem deve ser pelo menos do tamanho de um bloco"
#endif

/* Buffers de um bloco: é só isto que o filtro enxerga */
static uint8_t block_in[BLOCK_SIZE * BLOCK_SIZE];
static uint8_t block_out[BLOCK_SIZE * BLOCK_SIZE];

/* Imagem filtrada completa (IMG_PIXELS bytes de RAM) */
uint8_t output[IMG_ROWS][IMG_COLS];


#ifdef _WIN32
/* Tempos do guidedFilterSelf por bloco, em milissegundos */
static double time_total = 0.0, time_min = 1e30, time_max = 0.0;
static int time_blocks = 0;

static void registerBlockTime(LARGE_INTEGER start, LARGE_INTEGER end)
{
    LARGE_INTEGER freq;
    double ms;

    QueryPerformanceFrequency(&freq);
    ms = (end.QuadPart - start.QuadPart) * 1000.0 / freq.QuadPart;

    time_total += ms;
    if (ms < time_min) time_min = ms;
    if (ms > time_max) time_max = ms;
    time_blocks++;
}
#endif


/*
 * Posição inicial do bloco em uma dimensão: recua MARGIN a partir do
 * miolo e, nas bordas da imagem, desloca o bloco para dentro. Assim todo
 * bloco tem exatamente BLOCK_SIZE pixels de lado.
 */
static int blockStart(int core_start, int length)
{
    int start = core_start - MARGIN;

    if (start < 0)
        start = 0;

    if (start > length - BLOCK_SIZE)
        start = length - BLOCK_SIZE;

    return start;
}


static int filterImageInBlocks(void)
{
    int y0, x0;     /* canto do miolo, em coordenadas da imagem */
    int y, x;

    for (y0 = 0; y0 < IMG_ROWS; y0 += CORE) {

        for (x0 = 0; x0 < IMG_COLS; x0 += CORE) {

            int by = blockStart(y0, IMG_ROWS);
            int bx = blockStart(x0, IMG_COLS);

            /* 1. Copia o bloco da Flash para a RAM */
            for (y = 0; y < BLOCK_SIZE; y++) {
                for (x = 0; x < BLOCK_SIZE; x++) {
                    block_in[y * BLOCK_SIZE + x] =
                        image_flash[(by + y) * IMG_COLS + (bx + x)];
                }
            }

            /* 2. Filtra somente o bloco. No PC, cronometra apenas esta
                  chamada: as cópias dos passos 1 e 3 ficam de fora. */
#ifdef _WIN32
            /* Aquecimento: antes da primeira medição, filtra o primeiro
               bloco uma vez sem cronometrar */
            if (time_blocks == 0 &&
                guidedFilterSelf(block_in, block_out, RADIUS, EPS,
                                 BLOCK_SIZE, BLOCK_SIZE) != 0)
                return -1;

            LARGE_INTEGER start, end;
            QueryPerformanceCounter(&start);    /* INÍCIO da contagem */
#endif
            int status = guidedFilterSelf(
                             block_in,
                             block_out,
                             RADIUS,
                             EPS,
                             BLOCK_SIZE,
                             BLOCK_SIZE);
#ifdef _WIN32
            QueryPerformanceCounter(&end);      /* FIM da contagem */
            registerBlockTime(start, end);
#endif
            if (status != 0)
                return -1;

            /* 3. Copia apenas o miolo para a imagem de saída */
            for (y = y0; y < y0 + CORE && y < IMG_ROWS; y++) {
                for (x = x0; x < x0 + CORE && x < IMG_COLS; x++) {
                    output[y][x] =
                        block_out[(y - by) * BLOCK_SIZE + (x - bx)];
                }
            }
        }
    }

    return 0;
}


int main(void)
{
    if (filterImageInBlocks() != 0)
        return 1;

#ifdef _WIN32
    printf("guidedFilterSelf em um bloco %dx%d (%d blocos medidos):\n",
           BLOCK_SIZE, BLOCK_SIZE, time_blocks);
    /* O texto "Tempo medio" é lido pelo benchmark.ps1 */
    printf("Tempo medio por bloco: %.4f ms\n", time_total / time_blocks);
    printf("Min: %.4f ms | Max: %.4f ms\n", time_min, time_max);
    printf("Soma de todos os blocos: %.3f ms\n", time_total);

    /* Teste no PC: grava o resultado para conferência visual */
    {
        FILE *fp = fopen("resultado_lena_blocos.pgm", "wb");

        if (fp == NULL) {
            printf("Erro ao criar arquivo de saida.\n");
            return 1;
        }

        WritePGM(IMG_ROWS, IMG_COLS, &output[0][0], &output[0][0], fp);
        fclose(fp);
        printf("Resultado salvo em resultado_lena_blocos.pgm\n");
    }

    /* Pico de RAM do processo inteiro, não apenas do filtro */
    {
        PROCESS_MEMORY_COUNTERS pmc;

        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            printf("Pico de RAM do processo (Windows): %.2f KB (%zu bytes)\n",
                   pmc.PeakWorkingSetSize / 1024.0,
                   (size_t)pmc.PeakWorkingSetSize);
        }
    }
#endif

    /*
     * Em um embarcado real, o resultado
     * pode ser enviado por UART, SPI,
     * armazenado externamente etc.
     */

    return 0;
}
