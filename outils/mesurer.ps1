# Mesure du cout de la stereo et de l'optimisation (jalon 4). Script ecrit avec l'aide de Claude (declare dans CREDITS.md).
# A lancer DEPUIS LA RACINE DU DEPOT, apres "jenga build" dans NKCode :
#     powershell -ExecutionPolicy Bypass -File .\outils\mesurer.ps1
#     powershell -ExecutionPolicy Bypass -File .\outils\mesurer.ps1 -Images 3000 -Passes 2 -Charge 4
# Fermer OBS et les autres applications ; brancher le portable sur secteur.
param(
    [int]$Images = 6000,
    [int]$Passes = 3,
    [int]$Charge = 1,
    [string]$Exe = ".\Build\Bin\Debug-Windows\VR33\VR33.exe",
    [string]$Pose = "0,0,0,1.7,0",   # lacet,tangage,x,y,z : 180 en lacet = on tourne le dos aux objets
    [string]$Suffixe = ""            # ajoute au nom des fichiers CSV, par exemple -dos ou -release
)

if (-not (Test-Path $Exe)) {
    Write-Host "Introuvable : $Exe (construire d'abord dans NKCode : jenga build)"
    exit 1
}

$env:NK_XR_SIM_POSE = $Pose      # tete figee : la scene est la meme a chaque lancement
Remove-Item Env:NK_XR_SIM_IPD -ErrorAction SilentlyContinue
$env:NK_LOG_CONSOLE = "1"

$conditions = @(
    @{ nom = "mono-avant";    args = @("--mono", "--optim", "0") },
    @{ nom = "stereo-avant";  args = @("--optim", "0") },
    @{ nom = "stereo-etape1"; args = @("--optim", "1") },
    @{ nom = "stereo-apres";  args = @("--optim", "2") },
    @{ nom = "mono-apres";    args = @("--mono", "--optim", "2") }
)

$culture = [System.Globalization.CultureInfo]::InvariantCulture
function Nombre($v) { return [double]::Parse([string]$v, $culture) }

$resultats = @()
for ($p = 1; $p -le $Passes; $p++) {
    foreach ($c in $conditions) {
        Write-Host ("Passe {0}/{1} : {2}" -f $p, $Passes, $c.nom)
        $argsExe = @("--mesure", "--images", "$Images", "--charge", "$Charge") + $c.args
        $sortie = & $Exe @argsExe 2>&1 | Out-String -Stream
        $ligne = $sortie | Where-Object { $_ -match "RESULTAT;" } | Select-Object -Last 1
        if (-not $ligne) {
            Write-Host "  aucun RESULTAT (voir logs\app.log)"
            continue
        }
        $texte = ($ligne -replace "^.*RESULTAT;", "")
        $o = [ordered]@{ passe = $p; condition = $c.nom }
        foreach ($champ in ($texte -split ";")) {
            $kv = $champ -split "=", 2
            if ($kv.Count -eq 2) { $o[$kv[0]] = $kv[1] }
        }
        $resultats += [pscustomobject]$o
    }
}

if ($resultats.Count -eq 0) {
    Write-Host "Aucun resultat : verifier que le programme a ete reconstruit avec main_v4.cpp"
    exit 1
}

$resume = foreach ($g in ($resultats | Group-Object condition)) {
    $d = @($g.Group | ForEach-Object { Nombre $_.dessin_moy })
    $s = @($g.Group | ForEach-Object { Nombre $_.scene })
    $i = @($g.Group | ForEach-Object { Nombre $_.image_moy })
    $l = @($g.Group | ForEach-Object { Nombre $_.lignes_par_image })
    $md = $d | Measure-Object -Average -Minimum -Maximum
    $ms = $s | Measure-Object -Average -Minimum -Maximum
    $mi = $i | Measure-Object -Average
    $ml = $l | Measure-Object -Average
    [pscustomobject]@{
        condition  = $g.Name
        passes     = $g.Count
        dessin_ms  = [math]::Round($md.Average, 4)
        dessin_min = [math]::Round($md.Minimum, 4)
        dessin_max = [math]::Round($md.Maximum, 4)
        scene_ms   = [math]::Round($ms.Average, 4)
        scene_min  = [math]::Round($ms.Minimum, 4)
        scene_max  = [math]::Round($ms.Maximum, 4)
        image_ms   = [math]::Round($mi.Average, 3)
        lignes     = [math]::Round($ml.Average, 1)
    }
}

$resume | Format-Table -AutoSize

New-Item -ItemType Directory -Force docs | Out-Null
$resultats | Export-Csv -Path ("docs\mesures-jalon4" + $Suffixe + ".csv") -NoTypeInformation -Delimiter ";" -Encoding UTF8
$resume | Export-Csv -Path ("docs\mesures-jalon4" + $Suffixe + "-resume.csv") -NoTypeInformation -Delimiter ";" -Encoding UTF8
Write-Host ("Fichiers ecrits : docs\mesures-jalon4" + $Suffixe + ".csv et docs\mesures-jalon4" + $Suffixe + "-resume.csv")

$monoAvant = $resume | Where-Object { $_.condition -eq "mono-avant" }
$stereoAvant = $resume | Where-Object { $_.condition -eq "stereo-avant" }
$stereoApres = $resume | Where-Object { $_.condition -eq "stereo-apres" }
foreach ($champ in @("scene_ms", "dessin_ms")) {
    if ($monoAvant -and $stereoAvant -and $monoAvant.$champ -gt 0) {
        $diff = [math]::Round($stereoAvant.$champ - $monoAvant.$champ, 4)
        $rapport = [math]::Round($stereoAvant.$champ / $monoAvant.$champ, 2)
        Write-Host ("Cout de la stereo (code d'origine) [{0}] : {1} ms en stereo, {2} ms en mono : +{3} ms, rapport x{4}" -f $champ, $stereoAvant.$champ, $monoAvant.$champ, $diff, $rapport)
    }
    if ($stereoAvant -and $stereoApres -and $stereoAvant.$champ -gt 0) {
        $gain = [math]::Round(100 * ($stereoAvant.$champ - $stereoApres.$champ) / $stereoAvant.$champ, 1)
        Write-Host ("Optimisation [{0}] : {1} ms avant, {2} ms apres : gain de {3} %" -f $champ, $stereoAvant.$champ, $stereoApres.$champ, $gain)
    }
}
if ($stereoAvant -and $stereoApres) {
    Write-Host ("Lignes tracees par image : {0} avant, {1} apres (doit etre identique : meme image)" -f $stereoAvant.lignes, $stereoApres.lignes)
}
$stereoEtape1 = $resume | Where-Object { $_.condition -eq "stereo-etape1" }
if ($stereoEtape1 -and $stereoApres -and $stereoEtape1.scene_ms -gt 0) {
    $gainElag = [math]::Round(100 * ($stereoEtape1.scene_ms - $stereoApres.scene_ms) / $stereoEtape1.scene_ms, 1)
    Write-Host ("Elagage (niveau 2 contre niveau 1) [scene_ms] : {0} ms (niveau 1), {1} ms (niveau 2) : gain de {2} %" -f $stereoEtape1.scene_ms, $stereoApres.scene_ms, $gainElag)
}
Write-Host ("Pose de la tete : {0} ; images par lancement : {1} ; charge : {2} ; passes : {3}" -f $Pose, $Images, $Charge, $Passes)
