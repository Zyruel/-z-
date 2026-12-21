# [z]f — premette un pulsante di una finestra della shell (la conferma «eliminare definitivamente?» dentro la finestra di
# avanzamento, che non ha pulsanti di Windows ma di UI Automation), senza mouse né tastiera veri.
# Uso:  powershell -NoProfile -File prove\premi-shell.ps1 <hwnd decimale> elenco       testi e pulsanti della finestra
#       powershell -NoProfile -File prove\premi-shell.ps1 <hwnd decimale> premi Sì|No  preme il pulsante con quel nome
param([long]$hwnd, [string]$cmd = "elenco", [string]$nome = "")
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
$root = [System.Windows.Automation.AutomationElement]::FromHandle([IntPtr]$hwnd)
$all = $root.FindAll([System.Windows.Automation.TreeScope]::Descendants, [System.Windows.Automation.Condition]::TrueCondition)
if ($cmd -eq "elenco") {
    "ROOT: " + $root.Current.Name + " / " + $root.Current.ClassName
    foreach ($e in $all) { "{0} | {1}" -f $e.Current.ControlType.ProgrammaticName, ($e.Current.Name -replace "\r?\n", " / ") }
} elseif ($cmd -eq "premi") {
    foreach ($e in $all) {
        if ($e.Current.ControlType -eq [System.Windows.Automation.ControlType]::Button -and $e.Current.Name -eq $nome) {
            $e.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke()
            "premuto: " + $nome
            exit 0
        }
    }
    "nessun pulsante: " + $nome
    exit 1
}
