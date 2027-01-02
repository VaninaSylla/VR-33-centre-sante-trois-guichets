# Une seance de passation (docs/ETUDE.md). Usage, depuis la racine du depot :
#   powershell -ExecutionPolicy Bypass -File .\outils\passation.ps1 -Personne P1 -Mode A
param(
    [Parameter(Mandatory = $true)][ValidatePattern('^P[1-5]$')][string]$Personne,
    [Parameter(Mandatory = $true)][ValidateSet('A', 'B')][string]$Mode,
    [string]$Exe = ".\Build\Bin\Debug-Windows\VR33\VR33.exe"
)
New-Item -ItemType Directory -Force docs\passation | Out-Null
$sortie = "docs\passation\$Personne-$Mode.txt"
if (Test-Path $sortie) { Write-Host "$sortie existe deja : seance non relancee."; exit 1 }
$env:NK_LOG_CONSOLE = "1"
if ($Mode -eq 'B') { Write-Host "MODE B : appuyer sur la virgule (,) des l'ouverture de la fenetre." }
Write-Host "Fermer la fenetre a la fin du parcours."

$lignes = & $Exe 2>&1 | ForEach-Object { "$_" } |
    Select-String -Pattern "mode [AB] :|ticket pris|ETAPE |renvoie|PARCOURS|MESURE finale" |
    ForEach-Object { $_.Line }
if (-not ($lignes -match "PARCOURS termine")) { Write-Host "Attention : parcours non termine." }

$inconfort = Read-Host "Inconfort de 0 a 10"
$prefere = Read-Host "Mode prefere (A, B, ou ? apres le premier passage)"
$remarque = Read-Host "Remarque de la personne (sans son nom)"
$entete = "Personne $Personne ; mode $Mode ; date $(Get-Date -Format 'dd/MM/yyyy HH:mm') ; machine $env:COMPUTERNAME ; simulateur NKXR"
$pied = "inconfort=$inconfort ; prefere=$prefere ; remarque=$remarque"
Set-Content -Encoding utf8 $sortie (@($entete) + @($lignes) + @($pied))
Get-Content $sortie
