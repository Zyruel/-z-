# Memoria di una o più finestre di [z]f (o di qualsiasi processo), per PID:
#   powershell -File prove\memoria.ps1 -Ids 1234,5678 [-Label testo]
# Working set, memoria privata (commit), memoria GPU dedicata e condivisa (contatori "GPU Process
# Memory", con i nomi inglesi anche su Windows in italiano), thread e handle. Il PID della finestra
# di prova si legge con tasklist prima e dopo prove\dev.bat (vedi /prova).
#
# Nel tempo (prompt 112), un campione ogni -Every secondi per -For secondi, in un CSV:
#   powershell -File prove\memoria.ps1 -Ids 1234 -Every 1 -For 600 -Csv C:\...\ciclo.csv
# Colonne: t_s, pid, ws_privato_mb (la colonna Memoria di [z]t), ws_mb, privata_mb, gpu_ded_mb,
# gpu_cond_mb, cpu_core_pct (100 = un core intero), cpu_tot_pct (come il Task Manager: diviso
# per i processori logici), thread, handle. Sola lettura: si può puntare anche a un [z]f aperto.
# Con -Soglia (MB di ws_privato) stampa una riga a ogni salita o discesa oltre quel salto fra due
# campioni, per vedere quando comincia un ciclo.
param([string[]]$Ids, [string]$Label = '', [int]$Every = 0, [int]$For = 0, [string]$Csv = '', [int]$Soglia = 20)
# Da Bash, con -File, "1234,5678" arriva come una stringa sola: i PID si separano qui
$pids = ($Ids -join ',') -split '[,\s]+' | Where-Object { $_ } | ForEach-Object { [int]$_ }

function Read-Gpu($id) {
    $ded = 0; $sh = 0
    try {
        $c = Get-Counter -Counter "\GPU Process Memory(pid_$($id)_*)\Dedicated Usage", "\GPU Process Memory(pid_$($id)_*)\Shared Usage" -ErrorAction Stop
        foreach ($s in $c.CounterSamples) {
            if ($s.Path -like '*dedicated usage') { $ded += $s.CookedValue } else { $sh += $s.CookedValue }
        }
    } catch {}
    return @($ded, $sh)
}

if ($Every -le 0) {
    foreach ($id in $pids) {
        $p = Get-Process -Id $id -ErrorAction SilentlyContinue
        if (-not $p) { "$id non trovato"; continue }
        $g = Read-Gpu $id
        "{0,-22} pid {1,6}  WS {2,7:N1} MB  privata {3,7:N1} MB  GPU ded {4,6:N1} MB  GPU cond {5,6:N1} MB  thread {6}  handle {7}" -f `
            $Label, $id, ($p.WorkingSet64 / 1MB), ($p.PrivateMemorySize64 / 1MB), ($g[0] / 1MB), ($g[1] / 1MB), $p.Threads.Count, $p.HandleCount
    }
    return
}

# Campionamento nel tempo. La memoria privata del working set (WorkingSetPrivate) viene da WMI
# (nomi di classe non localizzati, a differenza di "Process V2"): una query costa circa 0,8 s,
# quindi il periodo reale è la somma, e ogni riga porta il suo tempo.
$cores = [Environment]::ProcessorCount
$ci = [Globalization.CultureInfo]::InvariantCulture
$out = $null
if ($Csv) { $out = New-Object IO.StreamWriter($Csv, $false, (New-Object Text.UTF8Encoding($false))); $out.WriteLine('t_s,pid,ws_privato_mb,ws_mb,privata_mb,gpu_ded_mb,gpu_cond_mb,cpu_core_pct,cpu_tot_pct,thread,handle') }
$sw = [Diagnostics.Stopwatch]::StartNew()
$prev = @{}   # pid -> @(t, cpu secondi, ws privato)
try {
    while ($sw.Elapsed.TotalSeconds -lt $For) {
        $tick = $sw.Elapsed.TotalSeconds
        foreach ($id in $pids) {
            $p = Get-Process -Id $id -ErrorAction SilentlyContinue
            if (-not $p) { continue }
            $w = Get-CimInstance Win32_PerfFormattedData_PerfProc_Process -Filter "IDProcess=$id" -ErrorAction SilentlyContinue
            $wsp = if ($w) { [double]$w.WorkingSetPrivate } else { 0 }
            $g = Read-Gpu $id
            $t = $sw.Elapsed.TotalSeconds
            $cpu = $p.TotalProcessorTime.TotalSeconds
            $core = 0.0
            if ($prev.ContainsKey($id) -and ($t - $prev[$id][0]) -gt 0.05) { $core = 100.0 * ($cpu - $prev[$id][1]) / ($t - $prev[$id][0]) }
            if ($prev.ContainsKey($id) -and [math]::Abs($wsp - $prev[$id][2]) -ge ($Soglia * 1MB)) {
                "{0,7:N1} s  pid {1}  ws privato {2:N1} -> {3:N1} MB" -f $t, $id, ($prev[$id][2] / 1MB), ($wsp / 1MB)
            }
            $prev[$id] = @($t, $cpu, $wsp)
            if ($out) {
                $out.WriteLine(([string]::Format($ci, '{0:F1},{1},{2:F1},{3:F1},{4:F1},{5:F1},{6:F1},{7:F1},{8:F2},{9},{10}',
                    $t, $id, ($wsp / 1MB), ($p.WorkingSet64 / 1MB), ($p.PrivateMemorySize64 / 1MB), ($g[0] / 1MB), ($g[1] / 1MB),
                    $core, ($core / $cores), $p.Threads.Count, $p.HandleCount)))
                $out.Flush()
            }
        }
        $resto = $Every - ($sw.Elapsed.TotalSeconds - $tick)
        if ($resto -gt 0) { Start-Sleep -Milliseconds ([int]($resto * 1000)) }
        if (-not ($pids | Where-Object { Get-Process -Id $_ -ErrorAction SilentlyContinue })) { "processo finito a {0:N0} s" -f $sw.Elapsed.TotalSeconds; break }
    }
} finally { if ($out) { $out.Close() } }
