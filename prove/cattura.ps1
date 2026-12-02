# [z]f — cattura di una zona dello schermo con i pixel veri, in un PNG da guardare.
# Lo screenshot dello strumento dello schermo schiarisce i colori quasi bianchi: nel tema chiaro
# bordi (#DCDCDC), righe alterne (#EEEEEE) e selezione (#CCE4F7) spariscono e il testo nero sembra
# grigio (1/12, tabelle del Markdown "senza bordi" che invece c'erano).
# Uso (da Bash):  powershell -NoProfile -File prove/cattura.ps1 <x> <y> <larghezza> <altezza> <file.png> [larghezza screenshot]
# x, y, larghezza e altezza nelle coordinate dello screenshot dello strumento (1456 di larghezza,
# o l'ultimo argomento); il PNG ha i pixel veri. Non vede attraverso la barra dello strumento in
# alto a destra, che copre la finestra.
param([int]$x, [int]$y, [int]$w, [int]$h, [string]$out, [int]$shotW = 1456)
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
$f = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds.Width / $shotW
$b = New-Object System.Drawing.Bitmap ([int]($w * $f)), ([int]($h * $f))
$g = [System.Drawing.Graphics]::FromImage($b)
$g.CopyFromScreen([int]($x * $f), [int]($y * $f), 0, 0, $b.Size)
$b.Save($out)
$out
