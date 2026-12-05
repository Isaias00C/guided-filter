# Executa o programa varias vezes e resume o tempo e o pico de RAM impressos.
param(
    [string]$exe = ".\guided_filter_O0.exe",
    [ValidateSet("original", "melhorado")]
    [string]$filtro = "original",
    [string]$imgEntrada = "images\imagem01_ascii.pgm",
    [string]$imgSaida = "resultado_benchmark.pgm",
    [int]$iteracoes = 100,
    [switch]$boxplot    # abre uma janela com o boxplot dos tempos (nao salva nada)
)

$tempos = @()
$picosRam = @()

Write-Host "Iniciando benchmark de 1 + $iteracoes execucoes (a primeira e descartada)..." -ForegroundColor Cyan

# A execucao 0 e a descartada; as medidas sao as de 1 ate $iteracoes
for ($i = 0; $i -le $iteracoes; $i++) {
    # Executa o programa e captura a saída de texto
    $saida = & $exe $imgEntrada $imgSaida $filtro

    # Extrai o tempo (procura por numeros antes de 'ms' ou 'us') e a RAM do texto impresso
    foreach ($linha in $saida) {
        if ($linha -match "Tempo medio.*?:\s*([0-9.,]+)\s*ms") {
            $tempo = [double]($matches[1] -replace ',', '.')
            if ($i -eq 0) { $tempoDescartado = $tempo } else { $tempos += $tempo }
        }
        if ($linha -match "Pico de RAM.*?:\s*([0-9.,]+)\s*KB") {
            if ($i -gt 0) { $picosRam += [double]($matches[1] -replace ',', '.') }
        }
    }
}

if ($tempos.Count -gt 0) {
    $statsTempo = $tempos | Measure-Object -Average -Minimum -Maximum
    Write-Host "`n--- RESULTADOS DE TEMPO ($($tempos.Count) amostras) ---" -ForegroundColor Green
    Write-Host ("Media:  {0:N4} ms ({1:N2} us)" -f $statsTempo.Average, ($statsTempo.Average * 1000))
    Write-Host ("Minimo: {0:N4} ms" -f $statsTempo.Minimum)
    $posMaximo = [array]::IndexOf($tempos, $statsTempo.Maximum) + 1
    Write-Host ("Maximo: {0:N4} ms (execucao {1})" -f $statsTempo.Maximum, $posMaximo)
    if ($null -ne $tempoDescartado) {
        Write-Host ("Primeira execucao (descartada): {0:N4} ms" -f $tempoDescartado)
    }

    # Variancia amostral (divide por n-1) e desvio padrao.
    # Calculados a mao porque o Windows PowerShell 5.1 nao tem essa opcao no Measure-Object
    if ($tempos.Count -gt 1) {
        $somaQuadrados = 0.0
        foreach ($t in $tempos) {
            $somaQuadrados += [math]::Pow($t - $statsTempo.Average, 2)
        }
        $variancia = $somaQuadrados / ($tempos.Count - 1)
        $desvio = [math]::Sqrt($variancia)

        Write-Host ("Variancia:     {0:N8} ms^2" -f $variancia)
        Write-Host ("Desvio padrao: {0:N4} ms ({1:N2} us)" -f $desvio, ($desvio * 1000))
    }
}

if ($picosRam.Count -gt 0) {
    $statsRam = $picosRam | Measure-Object -Average -Maximum
    Write-Host "`n--- RESULTADOS DE RAM DO PROCESSO ---" -ForegroundColor Yellow
    Write-Host ("Media:  {0:N2} KB" -f $statsRam.Average)
    Write-Host ("Maximo: {0:N2} KB" -f $statsRam.Maximum)
}

if ($boxplot -and $tempos.Count -gt 0) {
    # Passa os tempos como argumentos, com ponto decimal, sem arquivo intermediario
    $valores = $tempos | ForEach-Object { $_.ToString([cultureinfo]::InvariantCulture) }
    $titulo = "Tempo do Guided Filter - $(Split-Path $exe -Leaf) ($filtro)"
    Write-Host "`nFeche a janela do boxplot para encerrar." -ForegroundColor Cyan
    & python (Join-Path $PSScriptRoot "boxplot.py") --titulo $titulo $valores
}
