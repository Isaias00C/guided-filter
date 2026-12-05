# Melhorias: análise de tempo e RAM do Guided Filter em C

## 1. O que mudou

- [filter_melhorado.c](filter_melhorado.c): filtro com as melhorias da seção 8, escolhido por parâmetro no [mainTest.c](mainTest.c). Resultados na seção 8.7.
- [filter.c](filter.c): os cálculos passaram de `double` para `float`. Os protótipos em [main.c](main.c) e [mainTest.c](mainTest.c) foram ajustados junto.
- [mainTest.c](mainTest.c) e [main.c](main.c): execução de aquecimento antes da medição e exibição do pico de RAM do processo.
- [benchmark.ps1](benchmark.ps1): executa um programa de teste várias vezes e resume tempo e RAM.
- Antes disso: medição de tempo com `QueryPerformanceCounter` e remoção do `fclose(fp)` após `ReadPGM`, que já fecha o arquivo.

## 2. Parâmetros dos testes

| Parâmetro                     | `mainTest.c`                       | `main.c`                        |
| ----------------------------- | ---------------------------------- | ------------------------------- |
| Imagem                        | `images/imagem01_ascii.pgm`, 45×45 | Lena 512×512 em `image_flash.c` |
| Unidade medida                | uma chamada na imagem 45×45        | uma chamada em um bloco 35×35   |
| `radius`                      | 2                                  | 2                               |
| `eps`                         | 0.04                               | 0.01                            |
| Chamadas medidas por execução | 200                                | 361 (uma por bloco)             |

## 3. Como o tempo e a RAM são medidos

- Somente a chamada de `guidedFilterSelf` é cronometrada. Leitura, cópia dos blocos, gravação e `printf` ficam fora.
- O aquecimento é uma chamada sem cronômetro, para carregar código e dados no cache.
- A RAM é o `PeakWorkingSetSize` do Windows (`psapi.h`): vale para o processo inteiro, incluindo código, pilha, buffers e bibliotecas, e não apenas para o filtro.
- O `benchmark.ps1` roda o programa 100 vezes e lê as linhas `Tempo medio` e `Pico de RAM`. Mínimo e máximo do benchmark são das médias de cada execução.

## 4. Resultados do benchmark (100 execuções)

### Imagem 45×45 (`mainTest.c`), tempo por chamada

| Compilação | Tipo     | Média     | Mínimo    | Máximo    | RAM média   |
| ---------- | -------- | --------- | --------- | --------- | ----------- |
| `-O0`      | `double` | 4,4269 ms | 4,3598 ms | 4,6601 ms | 3.944,64 KB |
| `-O0`      | `float`  | 4,3805 ms | 4,3226 ms | 4,9155 ms | 3.944,04 KB |
| `-O2`      | `double` | 1,7335 ms | 1,7252 ms | 1,7738 ms | 3.943,48 KB |
| `-O2`      | `float`  | 1,7164 ms | 1,7018 ms | 1,7832 ms | 3.943,48 KB |

### Lena em blocos (`main.c`), tempo por bloco 35×35

| Compilação | Tipo     | Média     | Mínimo    | Máximo    | RAM média   |
| ---------- | -------- | --------- | --------- | --------- | ----------- |
| `-O0`      | `double` | 2,7008 ms | 2,6467 ms | 2,8219 ms | 4.404,76 KB |
| `-O0`      | `float`  | 2,6296 ms | 2,6082 ms | 2,6650 ms | 4.405,04 KB |
| `-O2`      | `double` | 1,0575 ms | 1,0443 ms | 1,1714 ms | 4.405,16 KB |
| `-O2`      | `float`  | 1,0435 ms | 1,0295 ms | 1,0890 ms | 4.405,04 KB |

Em uma execução isolada, a soma dos 361 blocos com `float` foi de 954,7 ms em `-O0` e 372,9 ms em `-O2`.

### Leitura dos resultados

- `-O2` foi cerca de **2,5 vezes mais rápido** que `-O0`.
- `float` ficou de 1% a 3% abaixo de `double` neste PC. É uma diferença pequena, medida em uma única sessão; não indica o ganho em um alvo embarcado.
- O pico de RAM do processo praticamente não mudou entre `float` e `double`.

## 5. Efeito de `float` na imagem de saída

| Imagem             | Pixels diferentes entre `double` e `float` | Maior diferença  |
| ------------------ | ------------------------------------------ | ---------------- |
| 45×45 (`imagem01`) | 0 de 2.025                                 | 0                |
| Lena 512×512       | 4 de 262.144                               | 1 nível de cinza |

`-O0` e `-O2` geraram saídas iguais. A saída 45×45 também é igual a `images_pgm_c_filtradas/resultado01.pgm`.

## 6. Como reproduzir

```powershell
gcc -std=c11 -O0 -Wall mainTest.c filter.c filter_melhorado.c inout.c -o guided_filter_O0.exe -lpsapi
gcc -std=c11 -O2 -Wall mainTest.c filter.c filter_melhorado.c inout.c -o guided_filter_O2.exe -lpsapi
gcc -std=c11 -O0 -Wall main.c filter.c image_flash.c inout.c -o blocos_O0.exe -lpsapi
gcc -std=c11 -O2 -Wall main.c filter.c image_flash.c inout.c -o blocos_O2.exe -lpsapi

.\benchmark.ps1 -exe .\guided_filter_O0.exe -filtro original
.\benchmark.ps1 -exe .\guided_filter_O0.exe -filtro melhorado
.\benchmark.ps1 -exe .\blocos_O0.exe
.\benchmark.ps1 -exe .\blocos_O2.exe
```

Para os resultados em `double`, foi usada uma cópia do código com o `filter.c` anterior e os mesmos programas de teste.

O código atual usa imagens 80×80 no `mainTest.c`. Os resultados de 45×45 deste documento foram medidos antes dessa mudança.

### 6.1. Boxplot dos tempos

O [boxplot.py](boxplot.py) abre uma janela com o boxplot dos tempos, com mediana, média, mínimo, máximo, desvio padrão e número de outliers. Nada é salvo em disco. Ele precisa do `matplotlib` (versão 3.10 ou mais nova).

A forma mais simples é pelo [benchmark.ps1](benchmark.ps1), com a opção `-boxplot`:

```powershell
.\benchmark.ps1 -exe .\guided_filter_O0.exe -filtro melhorado -boxplot
.\benchmark.ps1 -exe .\blocos_O2.exe -iteracoes 200 -boxplot
```

O script executa o programa, mostra o resumo no terminal e abre o gráfico. Para encerrar, feche a janela.

Também dá para rodar o `boxplot.py` direto, passando os tempos em ms, com ponto decimal e separados por espaço:

```powershell
python boxplot.py --titulo "Teste O2" 1.73 1.74 1.72 1.78 1.71
```

## 7. Complexidade do algoritmo

Em [filter.c](filter.c), cada pixel percorre `(2r+1)²` janelas, e cada janela soma `(2r+1)²` pixels. O custo é **O(linhas × colunas × (2r+1)⁴)**.

Para uma imagem 45×45 com `r = 2`: 2025 × 25 × 25 = **1.265.625 leituras de pixel**.

## 8. Melhorias de código

Estas melhorias mudam o algoritmo, não as opções de compilação. O [filter.c](filter.c) continua sem elas; foram aplicadas em [filter_melhorado.c](filter_melhorado.c) (seção 8.7).

### 8.1. Como o algoritmo atual funciona

1. Para cada janela de lado `2r+1`, calcula a média e a variância e, a partir delas, `a = var / (var + eps8)` e `b = mean × (1 − a)`.
2. Para cada pixel de saída, faz a média dos `a` e `b` das `(2r+1)²` janelas ao redor e calcula `q = média(a) × I + média(b)`.

Cada pixel filtrado depende de uma região maior que o kernel, de lado `4r+1`. Com `r = 2`, o kernel é 5×5, mas são usados pixels de uma região **9×9** (81 pixels). Por isso o [main.c](main.c) usa margem de `2 * RADIUS` nos blocos.

### 8.2. Problema principal: `a` e `b` são recalculados sem necessidade

> **Os valores de `a` e `b` de uma janela dependem apenas da posição do centro dela, mas o código atual os calcula de novo para cada pixel de saída que usa essa janela. Com `r = 2`, o mesmo par `(a, b)` é calculado cerca de 25 vezes.**

Os pixels vizinhos `P1` e `P2` compartilham 20 das 25 janelas:

```
centros das janelas usadas por P1:   [ 1 2 3 4 5 ]
centros das janelas usadas por P2:     [ 2 3 4 5 6 ]
                                         ^^^^^^^
                                         calculadas de novo para P2
```

Cada recálculo repete 25 leituras de pixel, 25 multiplicações para `I²` e 3 divisões em `float`.

| Imagem (`r = 2`) | Cálculos de `(a, b)` hoje | Necessários | Desnecessários  |
| ---------------- | ------------------------- | ----------- | --------------- |
| 45×45            | 50.625                    | 2.025       | 48.600 (96%)    |
| Bloco 35×35      | 30.625                    | 1.225       | 29.400 (96%)    |
| 512×512          | 6.553.600                 | 262.144     | 6.291.456 (96%) |

### 8.3. Melhoria 1: calcular `a` e `b` uma única vez e guardar

Usar memória para não repetir contas, separando o filtro em duas passadas:

```c
static float map_a[MAX_PIXELS];
static float map_b[MAX_PIXELS];

/* Passada 1: cada janela é calculada uma única vez */
for (y = 0; y < rows; y++)
    for (x = 0; x < cols; x++) {
        /* soma I e I² na janela centrada em (y, x) */
        /* calcula mean, variance, a e b            */
        map_a[y * cols + x] = a;
        map_b[y * cols + x] = b;
    }

/* Passada 2: apenas lê os valores já prontos */
for (y = 0; y < rows; y++)
    for (x = 0; x < cols; x++) {
        /* soma map_a e map_b nas posições ao redor, com reflectIndex */
        /* q = mean_a * I + mean_b                                    */
    }
```

- Centros fora da imagem são refletidos para dentro dela, então mapas de `rows × cols` são suficientes.
- O custo por pixel cai de `(2r+1)⁴` para cerca de `2 × (2r+1)²`.
- Memória extra: `2 × linhas × colunas × 4` bytes, ou seja, cerca de 16 KB para 45×45, 10 KB para um bloco 35×35 e 2 MB para 512×512.

### 8.4. Melhoria 2: somas deslizantes

Janelas vizinhas compartilham quase todos os pixels. Em vez de somar tudo de novo, atualiza-se a soma anterior:

```
soma_nova = soma_antiga + coluna_que_entra − coluna_que_sai
```

Cada coluna também mantém sua soma, atualizada com um pixel que entra e um que sai. Aplica-se a `I`, `I²`, `a` e `b`, e o custo passa a não depender do raio.

Para economizar memória, basta guardar `2r+1` linhas de `a` e `b` (5 linhas com `r = 2`), em vez dos mapas completos: cerca de 2,5 KB para 45 colunas e 28 KB para 512 colunas. Isso também permitiria processar a imagem linha a linha, sem blocos. Essa variante com buffer de linhas ainda não foi implementada nem medida.

### 8.5. Ajustes menores

- Pré-calcular `1/N` e trocar divisões por multiplicações.
- Usar uma tabela de índices refletidos, ou tratar as bordas em laços separados do miolo.
- Nos blocos do [main.c](main.c), calcular `a` e `b` só no miolo mais `r` (31×31) e a saída só no miolo (27×27). Hoje são filtrados 361 × 35² = 442.225 pixels para uma imagem de 262.144 (1,69 vez o necessário).

Esses ajustes não foram medidos separadamente. Mudar a ordem das contas em `float` pode alterar alguns pixels em 1 nível de cinza.

### 8.6. Resultados com protótipos

Protótipos feitos fora do repositório, compilados com `-O2`, `eps = 0.01`. Os valores são o melhor tempo entre as repetições, por isso não se comparam diretamente com as médias da seção 4. A imagem 45×45 é um recorte da Lena, e a 512×512 foi filtrada inteira, sem blocos.

| Imagem e raio    | Atual    | Melhoria 1 (guardar `a` e `b`) | Melhoria 2 (somas deslizantes, mapas completos) |
| ---------------- | -------- | ------------------------------ | ----------------------------------------------- |
| 45×45, `r = 2`   | 2,07 ms  | 0,098 ms (21×)                 | 0,013 ms (cerca de 150×)                        |
| 512×512, `r = 1` | 40,7 ms  | 5,2 ms (8×)                    | 1,57 ms (26×)                                   |
| 512×512, `r = 2` | 289 ms   | 12,4 ms (23×)                  | 1,54 ms (cerca de 190×)                         |
| 512×512, `r = 4` | 3.560 ms | 53 ms (67×)                    | 1,45 ms (cerca de 2.400×)                       |

- **Melhoria 1:** saída idêntica à atual em todos os casos testados.
- **Melhoria 2:** saída idêntica em 45×45. Em 512×512, entre 7 e 27 pixels diferiram em 1 nível de cinza, provavelmente pelo erro acumulado nas somas em `float` combinado com o truncamento final.

### 8.7. Resultados do `filter_melhorado.c`

Aplica as melhorias 1 e 2 (com mapas completos de `a` e `b`), tabelas de índices refletidos e multiplicação por `1/N`. Imagem `images/imagem01_ascii.pgm` (80×80), `r = 2`, `eps = 0.04`, `-O0`, 100 execuções de 200 chamadas.

| Filtro      | Média      | Mínimo     | Máximo     | RAM média do processo |
| ----------- | ---------- | ---------- | ---------- | --------------------- |
| `original`  | 13,9652 ms | 13,7896 ms | 14,5967 ms | 4.448,20 KB           |
| `melhorado` | 0,0876 ms  | 0,0841 ms  | 0,1329 ms  | 4.497,24 KB           |

- Cerca de **159 vezes mais rápido**.
- Memória estática extra do filtro: 55.040 bytes (51.200 dos mapas de `a` e `b`, 1.920 das somas de colunas e 1.920 das tabelas de reflexão). O pico de RAM do processo subiu cerca de 49 KB.
- Saída: nas 12 imagens 80×80, 8 de 76.800 pixels diferiram em 1 nível de cinza (6 na `imagem03` e 2 na `imagem01`), por arredondamento em `float` combinado com o truncamento final.

## 9. Próximos passos

- Trocar os mapas completos do [filter_melhorado.c](filter_melhorado.c) por um buffer de linhas e testar ponto fixo para `a` e `b`.
- Medir o tempo com `radius` igual a 1, 2, 3 e 4 e comparar o crescimento com `(2r+1)⁴`.
- Repetir a medição na placa de destino, com um timer ou contador de ciclos, e medir ali a RAM do filtro.
