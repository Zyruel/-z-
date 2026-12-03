# [z]f — le finestre di prova aperte: PID, posizione e misura, titolo, riga di comando.
# Uso (da Bash):  powershell -NoProfile -File prove/finestre.ps1
# Solo z-f-dev.exe: le finestre di Zyruel (z-f.exe) non c'entrano con le prove.
# Perché: nella 1.0.0-beta.11 il PID e la riga di comando delle finestre di prova si cercavano con
# PowerShell in linea (25 volte in 5 sessioni, Get-CimInstance scritto ogni volta); posizione e
# misura servono a sposta.ps1 e a cattura.ps1. Pixel veri dello schermo.
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class ZfFin {
    [StructLayout(LayoutKind.Sequential)] public struct R { public int l, t, r, b; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
    [DllImport("user32.dll")] public static extern bool IsZoomed(IntPtr h);
}
"@
$procs = Get-CimInstance Win32_Process -Filter "Name='z-f-dev.exe'"
if (-not $procs) { "nessuna finestra di z-f-dev"; exit 0 }
foreach ($c in $procs) {
    $p = Get-Process -Id $c.ProcessId -ErrorAction SilentlyContinue
    $riga = "PID $($c.ProcessId)"
    if ($p -and $p.MainWindowHandle -ne [IntPtr]::Zero) {
        $r = New-Object ZfFin+R
        [ZfFin]::GetWindowRect($p.MainWindowHandle, [ref]$r) | Out-Null
        $riga += "  ($($r.l), $($r.t)) $($r.r - $r.l) x $($r.b - $r.t)"
        if ([ZfFin]::IsZoomed($p.MainWindowHandle)) { $riga += " ingrandita" }
        $riga += "  `"$($p.MainWindowTitle)`""
    } else {
        $riga += "  (senza finestra)"
    }
    $riga += "  | $($c.CommandLine)"
    $riga
}
