# Melhorias: análise de tempo e RAM do Guided Filter em C

## 1. O que mudou

- [filter.c](filter.c): os cálculos passaram de `double` para `float`. Os protótipos em [main.c](main.c) e [mainTest.c](mainTest.c) foram ajustados junto.
- [mainTest.c](mainTest.c) e [main.c](main.c): execução de aquecimento antes da medição e exibição do pico de RAM do processo.
- [benchmark.ps1](benchmark.ps1): executa um programa de teste várias vezes e resume tempo e RAM.
- Antes disso: medição de tempo com `QueryPerformanceCounter` e remoção do `fclose(fp)` após `ReadPGM`, que já fecha o arquivo.

## 2. Parâmetros dos testes

| Parâmetro | `mainTest.c` | `main.c` |
|---|---|---|
| Imagem | `images/imagem01_ascii.pgm`, 45×45 | Lena 512×512 em `image_flash.c` |
| Unidade medida | uma chamada na imagem 45×45 | uma chamada em um bloco 35×35 |
| `radius` | 2 | 2 |
| `eps` | 0.04 | 0.01 |
| Chamadas medidas por execução | 200 | 361 (uma por bloco) |

Ambiente: Intel Core i7-13650HX, Windows 11, GCC 14.2.0 (MSYS2).

## 3. Como o tempo e a RAM são medidos

- Somente a chamada de `guidedFilterSelf` é cronometrada. Leitura, cópia dos blocos, gravação e `printf` ficam fora.
- O aquecimento é uma chamada sem cronômetro, para carregar código e dados no cache.
- A RAM é o `PeakWorkingSetSize` do Windows (`psapi.h`): vale para o processo inteiro, incluindo código, pilha, buffers e bibliotecas, e não apenas para o filtro.
- O `benchmark.ps1` roda o programa 100 vezes e lê as linhas `Tempo medio` e `Pico de RAM`. Mínimo e máximo do benchmark são das médias de cada execução.

## 4. Resultados do benchmark (100 execuções)

### Imagem 45×45 (`mainTest.c`), tempo por chamada

| Compilação | Tipo | Média | Mínimo | Máximo | RAM média |
|---|---|---|---|---|---|
| `-O0` | `double` | 4,4269 ms | 4,3598 ms | 4,6601 ms | 3.944,64 KB |
| `-O0` | `float` | 4,3805 ms | 4,3226 ms | 4,9155 ms | 3.944,04 KB |
| `-O2` | `double` | 1,7335 ms | 1,7252 ms | 1,7738 ms | 3.943,48 KB |
| `-O2` | `float` | 1,7164 ms | 1,7018 ms | 1,7832 ms | 3.943,48 KB |

### Lena em blocos (`main.c`), tempo por bloco 35×35

| Compilação | Tipo | Média | Mínimo | Máximo | RAM média |
|---|---|---|---|---|---|
| `-O0` | `double` | 2,7008 ms | 2,6467 ms | 2,8219 ms | 4.404,76 KB |
| `-O0` | `float` | 2,6296 ms | 2,6082 ms | 2,6650 ms | 4.405,04 KB |
| `-O2` | `double` | 1,0575 ms | 1,0443 ms | 1,1714 ms | 4.405,16 KB |
| `-O2` | `float` | 1,0435 ms | 1,0295 ms | 1,0890 ms | 4.405,04 KB |

Em uma execução isolada, a soma dos 361 blocos com `float` foi de 954,7 ms em `-O0` e 372,9 ms em `-O2`.

### Leitura dos resultados

- `-O2` foi cerca de **2,5 vezes mais rápido** que `-O0`.
- `float` ficou de 1% a 3% abaixo de `double` neste PC. É uma diferença pequena, medida em uma única sessão; não indica o ganho em um alvo embarcado.
- O pico de RAM do processo praticamente não mudou entre `float` e `double`.

## 5. Efeito de `float` na imagem de saída

| Imagem | Pixels diferentes entre `double` e `float` | Maior diferença |
|---|---|---|
| 45×45 (`imagem01`) | 0 de 2.025 | 0 |
| Lena 512×512 | 4 de 262.144 | 1 nível de cinza |

`-O0` e `-O2` geraram saídas iguais. A saída 45×45 também é igual a `images_pgm_c_filtradas/resultado01.pgm`.

## 6. Como reproduzir

```powershell
gcc -std=c11 -O0 -Wall mainTest.c filter.c inout.c -o filtro_O0.exe -lpsapi
gcc -std=c11 -O2 -Wall mainTest.c filter.c inout.c -o filtro_O2.exe -lpsapi
gcc -std=c11 -O0 -Wall main.c filter.c image_flash.c inout.c -o blocos_O0.exe -lpsapi
gcc -std=c11 -O2 -Wall main.c filter.c image_flash.c inout.c -o blocos_O2.exe -lpsapi

.\benchmark.ps1 -exe .\filtro_O0.exe
.\benchmark.ps1 -exe .\filtro_O2.exe
.\benchmark.ps1 -exe .\blocos_O0.exe
.\benchmark.ps1 -exe .\blocos_O2.exe
```

Para os resultados em `double`, foi usada uma cópia do código com o `filter.c` anterior e os mesmos programas de teste.

## 7. Complexidade do algoritmo

Em [filter.c](filter.c), cada pixel percorre `(2r+1)²` janelas, e cada janela soma `(2r+1)²` pixels. O custo é **O(linhas × colunas × (2r+1)⁴)**.

Para uma imagem 45×45 com `r = 2`: 2025 × 25 × 25 = **1.265.625 leituras de pixel**.

## 8. Próximos passos

- Medir o tempo com `radius` igual a 1, 2, 3 e 4 e comparar o crescimento com `(2r+1)⁴`.
- Repetir a medição na placa de destino, com um timer ou contador de ciclos, e medir ali a RAM do filtro.
