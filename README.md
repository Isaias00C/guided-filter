# Guided Filter em C e Python

Projeto acadêmico com uma implementação do *Guided Image Filter* para imagens em tons de cinza, em duas versões em C: a **original** e a **melhorada**. Scripts e notebooks Python servem de referência visual e de comparação.

O filtro segue a formulação de He, Sun e Tang (ECCV 2010). Aqui, a própria imagem é usada como guia e como entrada (*self-guided filter*).

**O que você quer fazer?**

| Objetivo | Onde ir |
|---|---|
| Entender a diferença entre os dois filtros | [Os dois filtros](#os-dois-filtros-original-e-melhorado) |
| Compilar e rodar | [Como compilar e executar](#como-compilar-e-executar) |
| Medir tempo e RAM | [Como usar o benchmark](#como-usar-o-benchmark) |
| Conferir a saída contra o OpenCV | [Comparação com Python](#comparação-com-python) |

## Os dois filtros: original e melhorado

Os dois fazem a mesma conta e recebem os mesmos parâmetros. A diferença está em **quantas vezes cada conta é repetida** e em **quanta memória é usada para evitar a repetição**.

| | Original | Melhorado |
|---|---|---|
| Arquivo | `filter.c` | `filter_melhorado.c` |
| Função | `guidedFilterSelf` | `guidedFilterSelfMelhorado` |
| Estratégia | Recalcula tudo para cada pixel, com vários laços aninhados | Calcula uma vez, guarda na memória e reaproveita |
| Laços | 6 níveis aninhados | Duas passadas pela imagem; as somas são atualizadas, não refeitas |
| O tempo cresce com o raio? | Sim, com `(2r+1)⁴` | Praticamente não |
| Memória estática extra | Nenhuma | 55.040 bytes (imagem de até 80×80) |
| Nome no `mainTest.c` | `original` | `melhorado` |

### Como o filtro funciona

1. Para cada **janela** de lado `2r+1`, calcula a média e a variância dos pixels e, a partir delas, dois coeficientes: `a = var / (var + eps)` e `b = média × (1 − a)`.
2. Para cada **pixel de saída**, faz a média dos `a` e `b` das `(2r+1)²` janelas ao redor e calcula `saída = média(a) × pixel + média(b)`.

### O problema do original

O `filter.c` percorre três níveis de posições, cada um em duas dimensões:

```
para cada pixel de saída (y, x)                      2 laços
    para cada janela ao redor dele (wy, wx)          2 laços
        para cada pixel dentro da janela (dy, dx)    2 laços
            soma I e I²
        calcula a e b dessa janela
    faz a média de a e b e gera o pixel
```

O problema é que `a` e `b` dependem **só da posição da janela**. Pixels vizinhos usam quase as mesmas janelas, mas o código calcula todas de novo:

```
janelas usadas pelo pixel P1:   [ 1 2 3 4 5 ]
janelas usadas pelo pixel P2:     [ 2 3 4 5 6 ]
                                    ^^^^^^^
                                    já tinham sido calculadas para P1
```

Em uma imagem 80×80 com `r = 2`:

- são feitos 160.000 cálculos de `(a, b)`, quando 6.400 bastariam (96% são repetidos);
- são feitas 4.000.000 de leituras de pixel (6.400 pixels × 25 janelas × 25 pixels).

### Por que o melhorado é melhor

Ele troca contas repetidas por memória:

1. **Guarda `a` e `b`.** Na primeira passada, cada janela é calculada uma única vez e salva em dois mapas (`map_a` e `map_b`). Na segunda, o filtro só lê esses valores.
2. **Usa somas deslizantes.** Para passar à janela vizinha, não soma tudo outra vez: acrescenta o que entrou e retira o que saiu.

   ```
   soma_nova = soma_antiga + coluna_que_entra − coluna_que_sai
   ```

   Cada coluna também guarda a própria soma (`col_sum`, `col_sum_sq`, `col_a`, `col_b`). Por isso o trabalho por pixel é quase o mesmo com raio 2 ou raio 4.
3. **Calcula os índices das bordas uma vez.** A reflexão nas bordas fica em tabelas (`table_y`, `table_x`), em vez de ser refeita a cada leitura.
4. **Multiplica em vez de dividir.** `1/N` é calculado uma vez por chamada.

Ainda há laços no melhorado, mas eles não ficam mais todos um dentro do outro. É isso que reduz o tempo.

### Resultados medidos

Imagem `images/imagem01_ascii.pgm` (80×80), `r = 2`, `eps = 0.04`, compilação `-O0`, 100 execuções de 200 chamadas, em um Intel Core i7-13650HX com Windows 11 e GCC 14.2.0:

| Filtro | Tempo médio por chamada | Mínimo | Máximo | Pico de RAM do processo (média) |
|---|---|---|---|---|
| Original | 13,9652 ms | 13,7896 ms | 14,5967 ms | 4.448,20 KB |
| Melhorado | 0,0876 ms | 0,0841 ms | 0,1329 ms | 4.497,24 KB |

- **Tempo:** o melhorado foi cerca de **159 vezes mais rápido**. O valor exato muda de computador para computador.
- **Memória:** o filtro passa a usar 55.040 bytes a mais (51.200 dos mapas, 1.920 das somas de colunas e 1.920 das tabelas). No PC isso é pouco; em um microcontrolador, precisa caber na RAM disponível.
- **Saída:** nas 12 imagens 80×80, 8 de 76.800 pixels diferiram em 1 nível de cinza, por arredondamento em `float` seguido de truncamento.

Mais detalhes, outras medições e próximos passos estão em [MELHORIAS.md](MELHORIAS.md).

## Como compilar e executar

Todos os comandos abaixo são para **PowerShell**, executados **na raiz do repositório**.

### Requisitos

- Windows com GCC (MinGW/MSYS2). Os testes usam APIs do Windows para medir tempo e RAM. Confira com `gcc --version`.
- Python, apenas para o gráfico do benchmark e para a comparação com o OpenCV (veja [Preparar o Python](#preparar-o-python)).

### Há dois programas de teste

| Programa | O que testa | Filtros |
|---|---|---|
| `mainTest.c` | Lê uma imagem PGM 80×80 e grava a imagem filtrada | Original **e** melhorado. **Use este para compará-los.** |
| `main.c` | Filtra a Lena 512×512 embutida no código, em blocos de 35×35, simulando um sistema embarcado | Apenas o original |

### Programa 1: `mainTest.c` (compara os dois filtros)

Compile:

```powershell
gcc -std=c11 -O0 -Wall mainTest.c filter.c filter_melhorado.c inout.c -o guided_filter_O0.exe -lpsapi
```

Execute:

```powershell
.\guided_filter_O0.exe images\imagem01_ascii.pgm resultado01.pgm original
.\guided_filter_O0.exe images\imagem01_ascii.pgm resultado01_melhorado.pgm melhorado
```

Os argumentos são, nesta ordem:

1. imagem de entrada, em PGM de **exatamente 80×80**;
2. nome do arquivo de saída, que é gravado **na pasta do executável** (não use caminho completo);
3. filtro: `original` (padrão, se omitido) ou `melhorado`.

O programa mostra o tempo do filtro (média, mínimo e máximo de 200 chamadas, após uma chamada de aquecimento) e o pico de RAM do processo. Os parâmetros são fixos: `radius = 2` e `eps = 0.04`.

Para testar com otimização do compilador, troque `-O0` por `-O2` e mude o nome do executável:

```powershell
gcc -std=c11 -O2 -Wall mainTest.c filter.c filter_melhorado.c inout.c -o guided_filter_O2.exe -lpsapi
```

Compare sempre os dois filtros com a **mesma** opção de compilação.

### Programa 2: `main.c` (imagem grande em blocos)

```powershell
gcc -std=c11 -O2 -Wall main.c filter.c image_flash.c inout.c -o blocos_O2.exe -lpsapi
.\blocos_O2.exe
```

Não recebe argumentos. Ele processa a matriz `image_flash` (a imagem `images/lena.pgm`) com `radius = 2` e `eps = 0.01`, mostra o tempo por bloco e grava `resultado_lena_blocos.pgm`. Cada bloco leva uma margem de `2 * radius` pixels, e só o miolo é copiado para a saída, para não aparecerem emendas.

O projeto Visual Studio `testing.vcxproj` lista `main.c`, `filter.c` e `inout.c`, mas não `image_flash.c`. Para usá-lo, inclua esse arquivo no projeto.

## Como usar o benchmark

Uma execução isolada varia bastante. O `benchmark.ps1` executa o programa várias vezes e resume os resultados. **Compile antes** (seção anterior).

### Comparar os dois filtros

```powershell
.\benchmark.ps1 -filtro original
.\benchmark.ps1 -filtro melhorado
```

Por padrão, são usados `guided_filter_O0.exe`, `images\imagem01_ascii.pgm` e 100 execuções, mais uma inicial que é descartada. Com `-O0`, o filtro original leva alguns minutos; para um teste rápido, acrescente `-iteracoes 10`.

Se o PowerShell bloquear o script, libere a execução apenas na janela atual:

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
```

### Opções

| Opção | Padrão | Função |
|---|---|---|
| `-exe` | `.\guided_filter_O0.exe` | Executável a medir |
| `-filtro` | `original` | `original` ou `melhorado` |
| `-iteracoes` | `100` | Número de execuções medidas |
| `-imgEntrada` | `images\imagem01_ascii.pgm` | Imagem de entrada |
| `-imgSaida` | `resultado_benchmark.pgm` | Nome do arquivo de saída |
| `-boxplot` | desligado | Abre uma janela com o boxplot dos tempos |

Outros exemplos:

```powershell
.\benchmark.ps1 -exe .\guided_filter_O2.exe -filtro melhorado
.\benchmark.ps1 -filtro melhorado -imgEntrada images\imagem03_ascii.pgm
.\benchmark.ps1 -exe .\blocos_O2.exe
```

No último exemplo (`main.c`), o programa ignora o filtro e as imagens: ele sempre usa o original e a Lena embutida.

### Como ler o resultado

- **Média, mínimo e máximo:** cada amostra é o tempo médio por chamada informado por uma execução (no `main.c`, o tempo médio por bloco).
- **Variância e desvio padrão:** quanto menores, mais estáveis foram as medidas.
- **RAM do processo:** pico do programa inteiro (código, pilha, buffers e bibliotecas), e não só do filtro.
- **Ganho:** divida a média do original pela média do melhorado.

Para medidas mais confiáveis, feche outros programas e, em notebook, mantenha o carregador conectado.

### Gráfico (boxplot)

Depois de [preparar o Python](#preparar-o-python):

```powershell
.\benchmark.ps1 -filtro melhorado -boxplot
```

O gráfico abre em uma janela e nada é salvo em disco. Feche a janela para encerrar o script.

## Comparação com Python

### Preparar o Python

```powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install -r requirements.txt
```

### Gerar e comparar as saídas

1. Gere as entradas 80×80 a partir das imagens originais (necessário só se quiser recriá-las):

   ```powershell
   python conversao.py
   ```

2. Gere a referência com o OpenCV (feche as janelas de gráficos que aparecerem):

   ```powershell
   python visualizador.py
   ```

3. Gere as saídas em C das 12 imagens (troque `melhorado` por `original` para testar o outro filtro):

   ```powershell
   foreach ($i in 1..12) {
       $n = "{0:D2}" -f $i
       .\guided_filter_O0.exe "images\imagem${n}_ascii.pgm" "images_pgm_c_filtradas\resultado$n.pgm" melhorado
   }
   ```

4. Compare pixel a pixel:

   ```powershell
   python comparador.py
   ```

Os resultados guardados em `images_pgm_c_filtradas/` e `images_pgm_py_filtradas/` ainda são de uma versão 45×45. Os passos 2 e 3 os substituem pelos de 80×80.

Os notebooks (`comparador.ipynb`, `teste.ipynb` e `visualizador.ipynb`) permitem explorar parâmetros no Jupyter ou no VS Code.

## Estrutura do repositório

| Caminho | Função |
|---|---|
| `filter.c` | Filtro original (`guidedFilterSelf`), com entrada e saída em pixels de 8 bits |
| `filter_melhorado.c` | Filtro melhorado (`guidedFilterSelfMelhorado`): menos tempo, mais memória |
| `mainTest.c` | Teste com arquivos PGM; escolhe o filtro por argumento |
| `main.c` | Teste com a imagem embutida, processada em blocos |
| `common.h` | Limites de imagem (80×80) e tamanho do bloco (35) |
| `image_flash.c`, `image_flash.h` | Imagem embutida, que representa a memória Flash |
| `inout.c` | Leitura e gravação de PGM nos formatos P2 (ASCII) e P5 (binário) |
| `benchmark.ps1` | Executa um teste várias vezes e resume tempo e RAM |
| `boxplot.py` | Desenha o boxplot dos tempos do benchmark |
| `conversao.py` | Cria as versões 80×80 em ASCII (sufixo `_ascii`) das 12 imagens |
| `visualizador.py` | Aplica o Guided Filter do OpenCV e mostra comparações com bordas Canny |
| `comparador.py` | Compara pixel a pixel as saídas em C e em Python |
| `images/` | Imagens de entrada |
| `images_pgm_c_filtradas/` | Resultados em C usados pelo comparador |
| `images_pgm_py_filtradas/` | Resultados da referência em Python |
| `MELHORIAS.md` | Histórico das medições e análise das melhorias |
| `requirements.txt` | Dependências Python |

## Parâmetros e limites

- `radius`: raio da janela local. Valores maiores ampliam a vizinhança; no filtro original, aumentam muito o tempo. Deve ser menor que a altura e a largura da imagem.
- `eps`: regularização, informada na escala de 0 a 1 e convertida para pixels de 8 bits por `eps × 255²`.
- Nas bordas, os pixels são refletidos, repetindo o pixel da borda (equivalente ao `BORDER_REFLECT` do OpenCV).
- Os filtros em C recebem uma única imagem como guia e entrada; não há o caso de guia diferente.
- O tamanho máximo é definido por `MAX_ROWS` e `MAX_COLS` em `common.h`. Aumentá-los aumenta a memória estática do filtro melhorado. O `mainTest.c` também confere o tamanho 80×80 no próprio código.

## Referência

Kaiming He, Jian Sun e Xiaoou Tang, “Guided Image Filtering”, ECCV 2010.
