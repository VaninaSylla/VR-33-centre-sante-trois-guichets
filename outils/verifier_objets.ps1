# Controle le tableau des objets de src/piece/objets.txt
# Format attendu, une ligne par objet : nom ; hauteur_m ; largeur_m ; profondeur_m ; statut
param([string]$Fichier = "src/piece/objets.txt")

$culture = [System.Globalization.CultureInfo]::InvariantCulture
$hauteurPiece = 3.0
$objets = @()
$erreurs = 0

foreach ($ligne in (Get-Content -Encoding utf8 $Fichier)) {
    $champs = @($ligne.Split(";") | ForEach-Object { $_.Trim() })
    # On ignore les lignes de texte, l'en-tete et les lignes vides
    if ($champs.Count -lt 5 -or $champs[0] -eq "nom") { continue }

    $valeurs = @()
    foreach ($i in 1..3) {
        $v = 0.0
        if ([double]::TryParse($champs[$i], [System.Globalization.NumberStyles]::Float, $culture, [ref]$v) -and $v -gt 0) {
            $valeurs += $v
        }
    }
    if ($valeurs.Count -ne 3) {
        Write-Host "ERREUR (dimension invalide) : $ligne"
        $erreurs++
        continue
    }
    if ($valeurs[0] -gt $hauteurPiece) {
        Write-Host "ATTENTION (plus haut que la piece) : $($champs[0])"
    }
    $objets += [pscustomobject]@{ Nom = $champs[0]; H = $valeurs[0]; L = $valeurs[1]; P = $valeurs[2]; Statut = $champs[4] }
}

$objets | Format-Table -AutoSize
$fictifs = @($objets | Where-Object { $_.Statut -eq "fictif" }).Count
Write-Host "Objets valides : $($objets.Count) (dont $fictifs fictifs), erreurs : $erreurs"
if ($objets.Count -ge 5) { Write-Host "Objectif jalon 2 (au moins 5 objets) : atteint" } else { Write-Host "Objectif jalon 2 (au moins 5 objets) : NON atteint" }