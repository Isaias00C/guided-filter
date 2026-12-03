# Melhorias: análise temporal do Guided Filter em C

## 1. O que mudou

Alterações feitas em [mainTest.c](mainTest.c):

- Adição da medição do tempo de execução do filtro (`guidedFilterSelf`).
- Execução repetida do filtro, com cálculo do tempo médio, mínimo e máximo.
- Remoção do `fclose(fp)` após `ReadPGM`, que já fecha o arquivo (o fechamento duplo é comportamento indefinido).

## 2. Parâmetros do teste

| Parâmetro | Valor | Descrição |
|---|---|---|
| `radius` | `2` | Raio da janela (janela de 5×5 pixels) |
| `eps` | `0.04` | Regularização, no domínio normalizado [0,1] |
| `REPETICOES` | `200` | Número de execuções cronometradas |
| Imagem | `images/imagem01_ascii.pgm` | 45×45 pixels, tons de cinza |
| Compilador | GCC 14.2.0 (MSYS2) | Windows 11 |
| Otimização | `-O0` e `-O2` | Ver seção 5 |

## 3. Contagem de tempo no código

A medição usa o `QueryPerformanceCounter`, o cronômetro de alta resolução do Windows (`windows.h`).

Somente a chamada de `guidedFilterSelf` é cronometrada. A leitura do PGM, a gravação do resultado e os `printf` ficam **fora** da medição.

### Número de repetições (linha 25)

```c
#define REPETICOES 200 /* quantas vezes o filtro é executado na medição de tempo */
```

### Preparação (linhas 107–110)

```c
LARGE_INTEGER freq, inicio, fim;
double total = 0.0, menor = 1e30, maior = 0.0;

QueryPerformanceFrequency(&freq);   /* contagens do cronômetro por segundo */
```

### Início e fim da contagem (linhas 113–115)

```c
QueryPerformanceCounter(&inicio);                                         /* INÍCIO da contagem */
int status = guidedFilterSelf(input, output, radius, eps, rows, cols);    /* trecho medido      */
QueryPerformanceCounter(&fim);                                            /* FIM da contagem    */
```

### Conversão para milissegundos e acumulação (linhas 123–126)

```c
double ms = (fim.QuadPart - inicio.QuadPart) * 1000.0 / freq.QuadPart;
total += ms;
if (ms < menor) menor = ms;
if (ms > maior) maior = ms;
```

### Exibição do resultado (linhas 129–131)

```c
printf("Tempo do filtro (%d repeticoes):\n", REPETICOES);
printf("Media: %.3f ms | Min: %.3f ms | Max: %.3f ms\n",
       total / REPETICOES, menor, maior);
```

## 4. Resultados

| Otimização | Média | Mínimo | Máximo |
|---|---|---|---|
| `-O0` | 4,445 ms | 3,832 ms | 5,283 ms |
| `-O2` | 1,761 ms | 1,706 ms | 2,361 ms |

Com `-O2`, o tempo médio foi cerca de **2,5 vezes menor**. Os valores dos pixels de saída foram os mesmos nas duas versões e iguais aos de `images_pgm_c_filtradas/resultado01.pgm`.

Os tempos variam de uma execução para outra e de um computador para outro.

## 5. Observação sobre o compilador: `-O0` e `-O2`

São opções do GCC que definem o quanto o compilador otimiza o código de máquina gerado. O código C é o mesmo; muda a forma como o processador executa o cálculo.

- **`-O0`** (padrão): não otimiza. A tradução é quase literal, com variáveis lidas e gravadas na memória com frequência. É indicada para depuração.
- **`-O2`**: aplica várias otimizações sem aumentar muito o tamanho do programa. É indicada para uso normal e medição de desempenho.

Exemplos de otimizações que o `-O2` pode aplicar a este algoritmo:

- manter variáveis como `sum`, `sum_sq` e `dx` em registradores do processador;
- calcular uma única vez valores que não mudam dentro do laço, como `iy * cols`;
- inserir o corpo de `reflectIndex` no próprio laço (*inlining*), evitando o custo da chamada de função.

Ao apresentar um tempo de execução, informe sempre a opção de otimização usada.

## 6. Como reproduzir

```powershell
gcc -std=c11 -O0 -Wall mainTest.c filter.c inout.c -o filtro_O0.exe
gcc -std=c11 -O2 -Wall mainTest.c filter.c inout.c -o filtro_O2.exe

.\filtro_O0.exe images\imagem01_ascii.pgm resultado01.pgm
.\filtro_O2.exe images\imagem01_ascii.pgm resultado01.pgm
```

O arquivo de saída é gravado na mesma pasta do executável.

## 7. Complexidade do algoritmo

Em [filter.c](filter.c), cada pixel percorre `(2r+1)²` janelas, e cada janela soma `(2r+1)²` pixels. O custo é **O(linhas × colunas × (2r+1)⁴)**.

Para uma imagem 45×45 com `r = 2`: 2025 × 25 × 25 = **1.265.625 leituras de pixel**.

## 8. Pendências e próximos passos

- Corrigir o protótipo em [main.c](main.c), que declara `float eps` enquanto [filter.c](filter.c) recebe `double eps`.
- Medir o tempo com `radius` igual a 1, 2, 3 e 4 e comparar o crescimento com `(2r+1)⁴`.
- Para um alvo embarcado, repetir a medição na própria placa, com um timer ou contador de ciclos.
