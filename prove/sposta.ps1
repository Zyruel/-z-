# [z]f — sposta e ridimensiona la finestra di prova di un PID, senza attivarla.
# Uso (da Bash):  powershell -NoProfile -File prove/sposta.ps1 <pid> <x> <y> <larghezza> <altezza>
# x, y, larghezza e altezza in pixel veri dello schermo (non nelle coordinate dello screenshot:
# a 175% si moltiplicano per circa 1,76). Una finestra ingrandita torna prima normale.
# Perché: lo strumento dello schermo non trascina il bordo fuori dalla finestra (sul desktop il
# movimento è rifiutato) e non manda niente col tasto del mouse premuto; da qui la finestra si porta
# fuori dalla zona coperta dello screenshot, si allarga o si stringe a una misura precisa, e si
# ridimensiona anche durante un trascinamento (prompt 016: rettangolo e finestra ridimensionata).
# Con SWP_NOACTIVATE non prende il primo piano: sposta anche una seconda finestra di prova senza
# cambiare quale è attiva (tooltip dopo Alt+Tab, 2/12).
param([int]$procId, [int]$x, [int]$y, [int]$w, [int]$h)
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class ZfWin {
    [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int cx, int cy, uint f);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
}
"@
$p = Get-Process -Id $procId -ErrorAction Stop
if ($p.MainWindowHandle -eq [IntPtr]::Zero) { Write-Error "nessuna finestra per il PID $procId"; exit 1 }
[ZfWin]::ShowWindow($p.MainWindowHandle, 9) | Out-Null   # SW_RESTORE: da ingrandita torna normale
[ZfWin]::SetWindowPos($p.MainWindowHandle, [IntPtr]::Zero, $x, $y, $w, $h, 0x0014) | Out-Null   # SWP_NOZORDER | SWP_NOACTIVATE
"finestra del PID $procId a ($x, $y), $w x $h"
