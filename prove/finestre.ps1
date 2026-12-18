# [z]f — le finestre di prova aperte: PID, posizione e misura, DPI, titolo, riga di comando.
# Uso (da Bash):  powershell -NoProfile -File prove/finestre.ps1
# Solo z-f-dev.exe: le finestre di Zyruel (z-f.exe) non c'entrano con le prove. Oltre alla finestra
# principale (classe z-f-dev) anche quelle di servizio, che di solito non hanno titolo: il menu a
# comparsa (-popup, in un processo suo con --menu=), l'avviso (-popup-avviso) e quella nascosta dell'icona
# (-icona, con --icona): prima risultavano "(senza finestra)". Il DPI di ogni finestra, per le prove a 175%.
# Perché: nella 1.0.0-beta.11 il PID e la riga di comando delle finestre di prova si cercavano con
# PowerShell in linea (25 volte in 5 sessioni, Get-CimInstance scritto ogni volta); posizione e
# misura servono a sposta.ps1 e a cattura.ps1. Pixel veri dello schermo.
# Tutte le finestre di ogni processo (un processo ne tiene più d'una), per classe (principale, menu,
# avviso, icona) e in ogni classe dall'alto in basso come le vede Windows, con "primo piano" su quella attiva e il posto da non ingrandita (quello che salva un
# profilo): nel prompt 037 l'ordine e il posto si guardavano con due script scritti al momento.
Add-Type @"
using System; using System.Runtime.InteropServices; using System.Text;
public static class ZfFin {
    [StructLayout(LayoutKind.Sequential)] public struct R { public int l, t, r, b; }
    [StructLayout(LayoutKind.Sequential)] public struct WP { public int len, flags, show; public int a, b, c, d; public R n; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
    [DllImport("user32.dll")] public static extern bool GetWindowPlacement(IntPtr h, ref WP p);
    [DllImport("user32.dll")] public static extern bool IsZoomed(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(IntPtr c);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern IntPtr FindWindowExW(IntPtr p, IntPtr a, [MarshalAs(UnmanagedType.LPWStr)] string c, IntPtr t);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
}
"@
[void][ZfFin]::SetProcessDpiAwarenessContext([IntPtr]-4) # per monitor, come finestra-prova.py: pixel veri anche con due DPI
$procs = Get-CimInstance Win32_Process -Filter "Name='z-f-dev.exe'"
if (-not $procs) { "nessuna finestra di z-f-dev"; exit 0 }
$fg = [ZfFin]::GetForegroundWindow()
foreach ($c in $procs) {
    "PID $($c.ProcessId)  | $($c.CommandLine)"
    $n = 0
    # Le classi sono ZF_ID ("z-f-dev") e i suoi suffissi: FindWindowEx dà l'ordine dall'alto
    foreach ($classe in "z-f-dev", "z-f-dev-popup", "z-f-dev-popup-avviso", "z-f-dev-icona") {
    $h = [IntPtr]::Zero
    while (($h = [ZfFin]::FindWindowExW([IntPtr]::Zero, $h, $classe, [IntPtr]::Zero)) -ne [IntPtr]::Zero) {
        $p = 0; [void][ZfFin]::GetWindowThreadProcessId($h, [ref]$p)
        if ($p -ne $c.ProcessId) { continue }
        $n++
        $r = New-Object ZfFin+R
        [void][ZfFin]::GetWindowRect($h, [ref]$r)
        $wp = New-Object ZfFin+WP; $wp.len = 44; [void][ZfFin]::GetWindowPlacement($h, [ref]$wp)
        $sb = New-Object System.Text.StringBuilder 512; [void][ZfFin]::GetWindowTextW($h, $sb, 512)
        $riga = "  $n. $classe ($($r.l), $($r.t)) $($r.r - $r.l) x $($r.b - $r.t) dpi $([ZfFin]::GetDpiForWindow($h))"
        if ([ZfFin]::IsZoomed($h)) { $riga += " ingrandita" }
        if ([ZfFin]::IsIconic($h)) { $riga += " ridotta" }
        if (-not [ZfFin]::IsWindowVisible($h)) { $riga += " nascosta" }
        if ($h -eq $fg) { $riga += " primo piano" }
        $riga += "  posto $($wp.n.l),$($wp.n.t),$($wp.n.r),$($wp.n.b)  `"$sb`""
        $riga
    }
    }
    if ($n -eq 0) { "  (senza finestra)" }
}
