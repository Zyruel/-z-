# [z]f — una rete di prova sul PC stesso: una condivisione SMB sul loopback e l'unità Z: (DRIVE_REMOTE).
# Uso (PowerShell, nella cartella del progetto):
#   powershell -NoProfile -File prove\rete.ps1 su       cartella di prova, condivisione "prova" e Z: -> \\127.0.0.1\prova
#   powershell -NoProfile -File prove\rete.ps1 cade     toglie la condivisione e lascia Z: (la rete che cade)
#   powershell -NoProfile -File prove\rete.ps1 torna    rimette la condivisione (la rete che torna)
#   powershell -NoProfile -File prove\rete.ps1 giu      toglie Z:, la condivisione e la cartella: il PC com'era
#   powershell -NoProfile -File prove\rete.ps1 mostra   dice cosa c'è (net use, condivisione, cartella)
# Amministratore: solo creare e togliere la condivisione (New-SmbShare, Remove-SmbShare); ogni volta
# compare una finestra di UAC che accetta Zyruel (Claude non può). L'unità Z: si collega e si scollega
# dal processo normale: un'unità collegata da un processo amministratore non si vede dagli altri
# (e non serve: net use \\127.0.0.1\... non chiede privilegi). Niente attività pianificata con
# privilegi alti, che lascerebbe un modo permanente di eseguire comandi da amministratore.
# La cartella è %LOCALAPPDATA%\Temp\z-f-prova\condivisa (la radice delle prove di prove\cartella.sh),
# condivisa col solo utente di adesso e solo mentre la prova dura: SMB è in ascolto anche per la rete
# di casa, quindi `giu` appena finita.
# Senza condivisione `net use Z: \\127.0.0.1\C$` (condivisione amministrativa, senza UAC) dà lo stesso
# DRIVE_REMOTE, ma `cade` e `torna` hanno bisogno di una condivisione che si può togliere.
# Perché: le voci (lavoro) di prove\solo-zyruel.md che chiedono solo «un'unità di rete vera»
# (nome dell'unità, Disconnetti, rinomina, Ctrl+Z, giunzione, rete che cade) si provano da Claude.
param(
    [Parameter(Position = 0)][string]$Azione = '',
    [string]$Interno = '',   # uso interno: l'azione che il processo amministratore fa da solo
    [string]$Utente = ''     # uso interno: chi ha il pieno accesso alla condivisione
)

$ErrorActionPreference = 'Stop'
$Condivisione = 'prova'
$Unita = 'Z:'
$Server = '127.0.0.1'
$Radice = Join-Path $env:LOCALAPPDATA 'Temp\z-f-prova'
$Cartella = Join-Path $Radice 'condivisa'
$Esito = Join-Path $env:TEMP 'z-f-rete-admin.txt'

function Sono-Admin {
    $p = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
    return $p.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Condivisione-Presente {
    return $null -ne (Get-SmbShare -Name $Condivisione -ErrorAction SilentlyContinue)
}

# Il lavoro del processo amministratore: scrive l'esito in un file, perché la sua finestra è nascosta
if ($Interno -ne '') {
    try {
        if ($Interno -eq 'crea') {
            New-SmbShare -Name $Condivisione -Path $Cartella -FullAccess $Utente -Description 'prova di z-f' | Out-Null
        } elseif ($Interno -eq 'togli') {
            Remove-SmbShare -Name $Condivisione -Force
        } else {
            throw "azione interna sconosciuta: $Interno"
        }
        'ok' | Set-Content -Encoding UTF8 $Esito
    } catch {
        ('errore: ' + $_.Exception.Message) | Set-Content -Encoding UTF8 $Esito
        exit 1
    }
    exit 0
}

# Chiede a Windows l'amministratore (UAC) per una sola cosa: creare o togliere la condivisione
function Come-Admin([string]$cosa) {
    Remove-Item -Force $Esito -ErrorAction SilentlyContinue
    $utente = [Security.Principal.WindowsIdentity]::GetCurrent().Name
    if (Sono-Admin) {
        & $PSCommandPath -Interno $cosa -Utente $utente
    } else {
        Write-Host "Serve l'amministratore per $cosa la condivisione: accetta la finestra di UAC."
        try {
            Start-Process powershell -Verb RunAs -Wait -WindowStyle Hidden -ArgumentList @(
                '-NoProfile', '-File', "`"$PSCommandPath`"", '-Interno', $cosa, '-Utente', "`"$utente`"")
        } catch {
            throw "UAC non accettata o non partito: $($_.Exception.Message)"
        }
    }
    $r = if (Test-Path $Esito) { (Get-Content $Esito -Raw).Trim() } else { 'nessun esito' }
    if ($r -ne 'ok') { throw "il processo amministratore: $r" }
}

function Unita-Collegata {
    # net use scrive nella lingua di Windows: si guarda l'unità con .NET, non il testo
    $d = [System.IO.DriveInfo]::GetDrives() | Where-Object { $_.Name -eq "$Unita\" }
    return $null -ne $d -and $d.DriveType -eq 'Network'
}

function Unita-Collega {
    if (Unita-Collegata) { return }
    if (Test-Path "$Unita\") { throw "$Unita c'è già e non è di rete: scegli un'altra lettera" }
    & net use $Unita "\\$Server\$Condivisione" /persistent:no | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "net use $Unita non è riuscito (codice $LASTEXITCODE)" }
}

function Unita-Scollega {
    if (Unita-Collegata) {
        & net use $Unita /delete /y | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "net use $Unita /delete non è riuscito (codice $LASTEXITCODE)" }
    }
}

function Cartella-Crea {
    if (-not (Test-Path $Cartella)) {
        New-Item -ItemType Directory -Force (Join-Path $Cartella 'sotto') | Out-Null
        'nota di prova' | Set-Content -Encoding UTF8 (Join-Path $Cartella 'nota.txt')
        'dentro' | Set-Content -Encoding UTF8 (Join-Path $Cartella 'sotto\dentro.txt')
    }
}

function Mostra {
    $d = [System.IO.DriveInfo]::GetDrives() | Where-Object { $_.Name -eq "$Unita\" }
    if ($d) { Write-Host "$Unita presente, tipo $($d.DriveType)" } else { Write-Host "$Unita non c'è" }
    $s = Get-SmbShare -Name $Condivisione -ErrorAction SilentlyContinue
    if ($s) { Write-Host "condivisione $Condivisione -> $($s.Path)" } else { Write-Host "condivisione $Condivisione non c'è" }
    Write-Host ("cartella " + $(if (Test-Path $Cartella) { "c'è: $Cartella" } else { "non c'è" }))
}

switch ($Azione) {
    'su' {
        Cartella-Crea
        if (-not (Condivisione-Presente)) { Come-Admin 'crea' }
        Unita-Collega
        Mostra
    }
    'cade' {
        if (-not (Condivisione-Presente)) { throw "la condivisione $Condivisione non c'è già" }
        Come-Admin 'togli'
        Mostra
    }
    'torna' {
        Cartella-Crea
        if (Condivisione-Presente) { throw "la condivisione $Condivisione c'è già" }
        Come-Admin 'crea'
        Mostra
    }
    'giu' {
        Unita-Scollega
        if (Condivisione-Presente) { Come-Admin 'togli' }
        # Si cancella solo la cartella di prova, e solo se il suo percorso è quello atteso
        if ((Test-Path $Cartella) -and ($Cartella -like '*\Temp\z-f-prova\condivisa')) {
            Remove-Item -Recurse -Force $Cartella
        }
        Remove-Item -Force $Esito -ErrorAction SilentlyContinue
        Mostra
    }
    'mostra' { Mostra }
    default {
        Write-Host 'uso: powershell -NoProfile -File prove\rete.ps1 su|cade|torna|giu|mostra'
        exit 1
    }
}
