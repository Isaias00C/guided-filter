/*
 * filter_melhorado.c
 *
 * Versão do self-guided filter do filter.c que gasta mais memória para
 * executar em menos tempo:
 *
 *   1. a e b de cada janela são calculados uma única vez e guardados em
 *      mapas do tamanho da imagem.
 *   2. As somas das janelas são deslizantes: cada janela reaproveita a soma
 *      da anterior (entra uma linha/coluna, sai outra), então o tempo não
 *      cresce com o raio.
 *   3. Os índices refletidos das bordas são calculados uma vez por chamada
 *      e guardados em tabelas.
 *   4. A divisão pelo número de pixels da janela vira multiplicação por 1/N.
 */

#include <stdint.h>
#include "common.h"

/* ------------------------------------------------------------------ */
/* Memória extra usada para ganhar tempo (estática, sem malloc)        */
/* ------------------------------------------------------------------ */

/* Coeficientes a e b de cada janela, calculados uma única vez */
static float map_a[MAX_PIXELS];
static float map_b[MAX_PIXELS];

/* Soma vertical de cada coluna: de I e I² (passada 1) e de a e b (passada 2).
   Em a e b o acumulador é double para o arredondamento não se acumular
   com as somas e subtrações sucessivas. */
static uint32_t col_sum[MAX_COLS];
static uint32_t col_sum_sq[MAX_COLS];
static double col_a[MAX_COLS];
static double col_b[MAX_COLS];

/* Tabelas de reflexão, para índices de -(radius+1) até length-1+radius.
   Como radius < length, 3 * MAX posições são suficientes. */
static int table_y[3 * MAX_ROWS];
static int table_x[3 * MAX_COLS];


static int reflectIndex(int index, int length)
{
    if (length <= 1)
        return 0;

    while (index < 0 || index >= length) {
        if (index < 0)
            index = -index - 1;
        else
            index = 2 * length - index - 1;
    }

    return index;
}


/* Mesmos parâmetros e códigos de erro do guidedFilterSelf (filter.c) */
int guidedFilterSelfMelhorado(const uint8_t *src,
                              uint8_t *dest,
                              int radius,
                              float eps,
                              int rows,
                              int cols)
{
    int y, x, i;

    if (rows <= 0 || cols <= 0)
        return -1;

    if (rows > MAX_ROWS || cols > MAX_COLS)
        return -2;

    if (radius < 0)
        return -3;

    if (radius >= rows || radius >= cols)
        return -4;

    /* epsilon convertido da escala [0,1] para pixels [0,255] */
    float eps8 = eps * 255.0f * 255.0f;

    int side = 2 * radius + 1;
    float inv_n = 1.0f / (float)(side * side);

    /* ry[i] e rx[i] aceitam i negativo, até -(radius+1) */
    int *ry = table_y + radius + 1;
    int *rx = table_x + radius + 1;

    for (i = -radius - 1; i < rows + radius; i++)
        ry[i] = reflectIndex(i, rows);

    for (i = -radius - 1; i < cols + radius; i++)
        rx[i] = reflectIndex(i, cols);


    /* ---------- Passada 1: a e b de cada janela ---------- */

    /* Somas das colunas para a primeira linha (y = 0) */
    for (x = 0; x < cols; x++) {
        uint32_t s = 0, sq = 0;

        for (i = -radius; i <= radius; i++) {
            uint32_t p = src[ry[i] * cols + x];
            s += p;
            sq += p * p;
        }

        col_sum[x] = s;
        col_sum_sq[x] = sq;
    }

    for (y = 0; y < rows; y++) {

        /* Desce uma linha: entra a de baixo e sai a de cima */
        if (y > 0) {
            const uint8_t *row_in = src + ry[y + radius] * cols;
            const uint8_t *row_out = src + ry[y - radius - 1] * cols;

            for (x = 0; x < cols; x++) {
                uint32_t pi = row_in[x];
                uint32_t po = row_out[x];

                col_sum[x] += pi - po;
                col_sum_sq[x] += pi * pi - po * po;
            }
        }

        uint32_t sum = 0, sum_sq = 0;

        for (i = -radius; i <= radius; i++) {
            sum += col_sum[rx[i]];
            sum_sq += col_sum_sq[rx[i]];
        }

        for (x = 0; x < cols; x++) {

            /* Anda uma coluna: entra a da direita e sai a da esquerda */
            if (x > 0) {
                int in = rx[x + radius];
                int out = rx[x - radius - 1];

                sum += col_sum[in] - col_sum[out];
                sum_sq += col_sum_sq[in] - col_sum_sq[out];
            }

            float mean = (float)sum * inv_n;
            float variance = (float)sum_sq * inv_n - mean * mean;

            if (variance < 0.0f)
                variance = 0.0f;

            float a = variance / (variance + eps8);

            map_a[y * cols + x] = a;
            map_b[y * cols + x] = mean * (1.0f - a);
        }
    }


    /* ---------- Passada 2: média de a e b e pixel de saída ---------- */

    for (x = 0; x < cols; x++) {
        double sa = 0.0, sb = 0.0;

        for (i = -radius; i <= radius; i++) {
            sa += map_a[ry[i] * cols + x];
            sb += map_b[ry[i] * cols + x];
        }

        col_a[x] = sa;
        col_b[x] = sb;
    }

    for (y = 0; y < rows; y++) {

        if (y > 0) {
            int row_in = ry[y + radius] * cols;
            int row_out = ry[y - radius - 1] * cols;

            for (x = 0; x < cols; x++) {
                col_a[x] += (double)map_a[row_in + x] - (double)map_a[row_out + x];
                col_b[x] += (double)map_b[row_in + x] - (double)map_b[row_out + x];
            }
        }

        double sum_a = 0.0, sum_b = 0.0;

        for (i = -radius; i <= radius; i++) {
            sum_a += col_a[rx[i]];
            sum_b += col_b[rx[i]];
        }

        for (x = 0; x < cols; x++) {

            if (x > 0) {
                int in = rx[x + radius];
                int out = rx[x - radius - 1];

                sum_a += col_a[in] - col_a[out];
                sum_b += col_b[in] - col_b[out];
            }

            float mean_a = (float)sum_a * inv_n;
            float mean_b = (float)sum_b * inv_n;

            float result = mean_a * (float)src[y * cols + x] + mean_b;

            if (result < 0.0f)
                result = 0.0f;

            if (result > 255.0f)
                result = 255.0f;

            /* Truncamento, como no filter.c */
            dest[y * cols + x] = (uint8_t)result;
        }
    }

    return 0;
}
