# [z]f — da quanti secondi il PC non riceve mouse né tastiera (GetLastInputInfo).
# Uso: powershell -NoProfile -File prove/libero.ps1      (stampa i secondi, interi)
# Perché: le prove che portano finestre in primo piano (avvio.bat, avvio-confronto.sh, tema-avvio)
# vanno fatte "solo a PC libero"; questo lo dice senza screenshot e senza chiedere.
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class ZfIdle {
    [StructLayout(LayoutKind.Sequential)] struct LastInput { public uint cb; public uint time; }
    [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref LastInput l);
    public static uint Seconds() {
        LastInput l = new LastInput();
        l.cb = 8;
        if (!GetLastInputInfo(ref l)) return 0;
        return unchecked((uint)Environment.TickCount - l.time) / 1000;
    }
}
'@
[ZfIdle]::Seconds()
