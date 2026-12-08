# Roda os experimentos do relatorio e grava cada execucao num CSV proprio
# (padrao: resultados/experimentos.csv; NAO usa resultados/execucoes.csv).
#
# Desenho (por instancia):
#   guloso       1 execucao (deterministico)
#   randomizado  cada alfa de -Alfas x cada semente de -Sementes, -IterRand iteracoes
#   reativo      cada semente de -Sementes, alfas = -Alfas, -IterReativo iteracoes, bloco -Bloco
#
# Uso (na raiz do repositorio, depois de compilar com make):
#   powershell -ExecutionPolicy Bypass -File scripts\rodar_experimentos.ps1
#   ... -Pasta instancias\Existing_Instances -Sementes 1 -Csv resultados\teste_exp.csv   (teste rapido)
#   ... -Fases reativo -Acrescentar                                                      (so uma fase)
# Depois, para gerar as tabelas (programa C++ em scripts/gerar_tabelas.cpp):
#   g++ -std=c++17 -O2 -Wall -Wextra scripts/gerar_tabelas.cpp -o obj/gerar_tabelas
#   .\obj\gerar_tabelas.exe --excel-br

param(
    [string]$Exe = '',
    [string]$Pasta = 'instancias',
    [string]$Csv = 'resultados\experimentos.csv',
    # Listas como texto separado por virgula: com "powershell -File" um
    # parametro [int[]] recebe "1,2" como o numero 12.
    [string]$Sementes = '1,2,3,4,5,6,7,8,9,10',
    [string]$Alfas = '0.1,0.3,0.5',
    [int]$IterRand = 30,
    [int]$IterReativo = 300,
    [int]$Bloco = 30,
    [string]$Fases = 'guloso,randomizado,reativo',
    [switch]$Acrescentar
)

$listaSementes = @($Sementes -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$listaAlfasV = @($Alfas -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$listaFases = @($Fases -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })

$raiz = Split-Path -Parent $PSScriptRoot
Push-Location $raiz

# O mlst.exe compilado no MSYS2 UCRT64 depende das DLLs de C:\msys64\ucrt64\bin.
# Outra libwinpthread-1.dll antes no PATH (ex.: a do Conda) faz o exe fechar sem
# mensagem; por isso a pasta do UCRT64 vai na frente, so neste processo.
$ucrt64 = 'C:\msys64\ucrt64\bin'
if (Test-Path $ucrt64) { $env:Path = "$ucrt64;$env:Path" }

function Stop-Experimento([string]$msg) {
    Write-Host "ERRO: $msg"
    Pop-Location
    exit 1
}

if (-not $Exe) {
    if (Test-Path '.\mlst.exe') { $Exe = '.\mlst.exe' }
    elseif (Test-Path '.\mlst') { $Exe = '.\mlst' }
    else { Stop-Experimento 'mlst.exe nao encontrado na raiz do repositorio. Compile antes (make).' }
}
if ((Split-Path -Leaf $Csv) -eq 'execucoes.csv') {
    Stop-Experimento 'use outro arquivo: resultados\execucoes.csv e dos colegas.'
}
if ((Test-Path $Csv) -and -not $Acrescentar) {
    Stop-Experimento "$Csv ja existe. Apague/renomeie o arquivo ou use -Acrescentar."
}
$pastaCsv = Split-Path -Parent $Csv
if ($pastaCsv) { New-Item -ItemType Directory -Force $pastaCsv | Out-Null }

$arquivos = @(Get-ChildItem -Path $Pasta -Recurse -Filter '*.txt' |
    Where-Object { $_.Name -ne 'Metadata.txt' } |
    Sort-Object FullName |
    ForEach-Object { Resolve-Path -Relative $_.FullName })
if ($arquivos.Count -eq 0) { Stop-Experimento "nenhuma instancia .txt em $Pasta" }

# Monta a lista de execucoes: cada item = (rotulo, argumentos do mlst)
$listaAlfas = $listaAlfasV -join ','
$execucoes = @()
foreach ($fase in $listaFases) {
    switch ($fase) {
        'guloso' {
            $execucoes += , @('guloso', @('--alg', 'guloso', '--seed', '1'))
        }
        'randomizado' {
            foreach ($a in $listaAlfasV) {
                foreach ($s in $listaSementes) {
                    $execucoes += , @("randomizado a=$a s=$s",
                        @('--alg', 'randomizado', '--alfa', $a, '--iter', "$IterRand", '--seed', "$s"))
                }
            }
        }
        'reativo' {
            foreach ($s in $listaSementes) {
                $execucoes += , @("reativo s=$s",
                    @('--alg', 'reativo', '--alfas', $listaAlfas, '--iter', "$IterReativo", '--bloco', "$Bloco", '--seed', "$s"))
            }
        }
        default { Stop-Experimento "fase desconhecida: $fase (use guloso, randomizado, reativo)" }
    }
}

$total = $arquivos.Count * $execucoes.Count
Write-Host "$($arquivos.Count) instancias x $($execucoes.Count) configuracoes = $total execucoes; registro em $Csv"
$feitas = 0
$falhas = @()
$inicioGeral = Get-Date

foreach ($e in $execucoes) {
    $rotulo = $e[0]
    $argsAlg = $e[1]
    $inicioCfg = Get-Date
    foreach ($arq in $arquivos) {
        $saida = & $Exe $arq @argsAlg --csv $Csv 2>&1 | Out-String
        $feitas++
        if ($LASTEXITCODE -ne 0) {
            $erro = ($saida -split "`r?`n" | Where-Object { $_ -match '^erro:' }) -join ' '
            $falhas += "$rotulo $arq (codigo $LASTEXITCODE) $erro"
            Write-Host "  FALHOU: $rotulo $arq $erro"
        }
    }
    $seg = ((Get-Date) - $inicioCfg).TotalSeconds
    Write-Host ('[{0,5}/{1}] {2,-28} {3,8:N1}s' -f $feitas, $total, $rotulo, $seg)
}

$min = ((Get-Date) - $inicioGeral).TotalMinutes
Write-Host ''
Write-Host ('concluido em {0:N1} min: {1} ok, {2} falhas' -f $min, ($total - $falhas.Count), $falhas.Count)
if ($falhas.Count -gt 0) { $falhas | ForEach-Object { Write-Host "  $_" } }
Pop-Location
if ($falhas.Count -gt 0) { exit 1 } else { exit 0 }
