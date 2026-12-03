# Executa o programa varias vezes e resume o tempo e o pico de RAM impressos.
param(
    [string]$exe = ".\guided_filter_pgm.exe",
    [string]$imgEntrada = "images\imagem01_ascii.pgm",
    [string]$imgSaida = "resultado_benchmark.pgm",
    [int]$iteracoes = 100
)

$tempos = @()
$picosRam = @()

Write-Host "Iniciando benchmark de $iteracoes execucoes..." -ForegroundColor Cyan

for ($i = 1; $i -le $iteracoes; $i++) {
    # Executa o programa e captura a saída de texto
    $saida = & $exe $imgEntrada $imgSaida

    # Extrai o tempo (procura por numeros antes de 'ms' ou 'us') e a RAM do texto impresso
    foreach ($linha in $saida) {
        if ($linha -match "Tempo medio.*?:\s*([0-9.,]+)\s*ms") {
            $tempos += [double]($matches[1] -replace ',', '.')
        }
        if ($linha -match "Pico de RAM.*?:\s*([0-9.,]+)\s*KB") {
            $picosRam += [double]($matches[1] -replace ',', '.')
        }
    }
}

if ($tempos.Count -gt 0) {
    $statsTempo = $tempos | Measure-Object -Average -Minimum -Maximum
    Write-Host "`n--- RESULTADOS DE TEMPO ($($tempos.Count) amostras) ---" -ForegroundColor Green
    Write-Host ("Media:  {0:N4} ms ({1:N2} us)" -f $statsTempo.Average, ($statsTempo.Average * 1000))
    Write-Host ("Minimo: {0:N4} ms" -f $statsTempo.Minimum)
    Write-Host ("Maximo: {0:N4} ms" -f $statsTempo.Maximum)
}

if ($picosRam.Count -gt 0) {
    $statsRam = $picosRam | Measure-Object -Average -Maximum
    Write-Host "`n--- RESULTADOS DE RAM DO PROCESSO ---" -ForegroundColor Yellow
    Write-Host ("Media:  {0:N2} KB" -f $statsRam.Average)
    Write-Host ("Maximo: {0:N2} KB" -f $statsRam.Maximum)
}
