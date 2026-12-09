# [z]f — cattura di una zona dello schermo con i pixel veri, in un PNG da guardare.
# Lo screenshot dello strumento dello schermo schiarisce i colori quasi bianchi: nel tema chiaro
# bordi (#DCDCDC), righe alterne (#EEEEEE) e selezione (#CCE4F7) spariscono e il testo nero sembra
# grigio (1/12, tabelle del Markdown "senza bordi" che invece c'erano).
# Uso (da Bash):  powershell -NoProfile -File prove/cattura.ps1 <x> <y> <larghezza> <altezza> <file.png> [larghezza screenshot]
# x, y, larghezza e altezza nelle coordinate dello screenshot dello strumento (1456 di larghezza,
# o l'ultimo argomento); il PNG ha i pixel veri. Non vede attraverso la barra dello strumento in
# alto a destra, che copre la finestra.
# Con -colori stampa anche i colori della zona (#RRGGBB, quante volte, i più frequenti prima):
# per dire "il bordo c'è" o "il fondo è #EEEEEE" senza leggere il PNG con un altro script
# (2/12: 4 PowerShell e 1 Python in linea in una sessione per questo).
param([int]$x, [int]$y, [int]$w, [int]$h, [string]$out, [int]$shotW = 1456, [switch]$colori)
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
$f = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds.Width / $shotW
$b = New-Object System.Drawing.Bitmap ([int]($w * $f)), ([int]($h * $f))
$g = [System.Drawing.Graphics]::FromImage($b)
$g.CopyFromScreen([int]($x * $f), [int]($y * $f), 0, 0, $b.Size)
$b.Save($out)
$out
if ($colori) {
    $n = @{}
    for ($j = 0; $j -lt $b.Height; $j++) {
        for ($i = 0; $i -lt $b.Width; $i++) {
            $c = $b.GetPixel($i, $j)
            $k = '#{0:X2}{1:X2}{2:X2}' -f $c.R, $c.G, $c.B
            $n[$k] = 1 + [int]$n[$k]
        }
    }
    $n.GetEnumerator() | Sort-Object Value -Descending | Select-Object -First 12 |
        ForEach-Object { '{0} {1}' -f $_.Key, $_.Value }
}
