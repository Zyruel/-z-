# [z]f — rotellina mandata a una finestra di prova e catture di una zona dello schermo subito dopo,
# a intervalli: per vedere cosa succede durante lo scorrimento morbido (l'hover che segue la riga
# sotto il puntatore, per esempio). Lo screenshot dello strumento dello schermo arriva dopo la fine
# dell'animazione, quindi non la vede (1/12).
# Uso (da Bash, parametri per nome: un "-3" da solo PowerShell lo prende per il nome di un parametro):
#   powershell -NoProfile -File prove/rotella-cattura.ps1 -procId <pid> -scatti " -3" \
#     -x <x> -y <y> -w <larghezza> -h <altezza> -pre "<cartella>\c" [-n 6] [-ms 30]
# scatti: negativi verso il basso, 0 solo le catture (per esempio subito dopo un file creato da
# fuori). La rotellina arriva nel punto dove sta il mouse (portarlo prima con lo strumento).
# x, y, larghezza e altezza come in cattura.ps1 (coordinate dello screenshot, 1456 di larghezza);
# scrive <pre>-0.png … <pre>-<n-1>.png con i ms dall'invio. Le righe si leggono con Read, o
# confrontando il rosso di una colonna di pixel riga per riga.
param([int]$procId, [int]$scatti, [int]$x, [int]$y, [int]$w, [int]$h, [string]$pre, [int]$n = 6, [int]$ms = 30, [int]$shotW = 1456)
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @"
using System; using System.Runtime.InteropServices; using System.Text;
public static class ZfRot {
  public delegate bool EP(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EP f, IntPtr l);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
  public struct POINT { public int X, Y; }
  // La finestra principale di z-f-dev di quel processo (non la vista figlia), come rotella.py
  public static IntPtr Find(uint pid) {
    IntPtr r = IntPtr.Zero;
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); var s = new StringBuilder(16); GetClassNameW(h, s, 16);
      if (p == pid && (s.ToString() == "z-f-dev" || s.ToString() == "z-f")) { r = h; return false; } return true; }, IntPtr.Zero);
    return r;
  }
}
"@
$hw = [ZfRot]::Find($procId)
if ($hw -eq [IntPtr]::Zero) { "nessuna finestra di [z]f con PID $procId"; exit 1 }
$f = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds.Width / $shotW
$p = New-Object ZfRot+POINT
[ZfRot]::GetCursorPos([ref]$p) | Out-Null
$delta = if ($scatti -gt 0) { 120 } else { -120 }
$wp = [IntPtr](($delta -band 0xFFFF) -shl 16)
$lp = [IntPtr]((($p.Y -band 0xFFFF) -shl 16) -bor ($p.X -band 0xFFFF))
for ($i = 0; $i -lt [Math]::Abs($scatti); $i++) { [ZfRot]::PostMessageW($hw, 0x020A, $wp, $lp) | Out-Null }
# Prima tutte le catture, poi i salvataggi: salvare un PNG costa più dell'intervallo
$prese = @()
$sw = [Diagnostics.Stopwatch]::StartNew()
for ($k = 0; $k -lt $n; $k++) {
  $b = New-Object System.Drawing.Bitmap ([int]($w * $f)), ([int]($h * $f))
  [System.Drawing.Graphics]::FromImage($b).CopyFromScreen([int]($x * $f), [int]($y * $f), 0, 0, $b.Size)
  $prese += ,@($b, $sw.ElapsedMilliseconds)
  Start-Sleep -Milliseconds $ms
}
$k = 0
foreach ($e in $prese) { $o = "$pre-$k.png"; $e[0].Save($o); "$o  $($e[1]) ms"; $k++ }
