# Lancia una prova su un desktop di Windows a parte, invisibile: le sue finestre non possono prendere il fuoco né
# coprire lo schermo di chi usa il PC. È il modo normale di lanciare ogni prova che apre finestre (/prova, sezione 3);
# .claude/hooks/regole.sh ferma quelle lanciate senza.
#
#   python -I -X utf8 prove/a-parte.py prove/zt-blocco-prova.py --caso gesto    uno script: con lo stesso Python
#   python -I -X utf8 prove/a-parte.py build/z-t-dev.exe                        un programma: aspetta che finisca
#   python -I -X utf8 prove/a-parte.py --lascia build/z-t-dev.exe               scrive il PID e torna subito; la finestra
#                                                                               resta: si chiude per PID
#
# I messaggi passano solo tra finestre dello stesso desktop: anche finestra-prova.py, per una finestra lasciata lì, si
# lancia da qui. Le foto funzionano. Non funziona ciò che usa il mouse e la tastiera veri (GetCursorPos dà errore): quei
# casi dicono «non provata», e si fanno solo quando Zyruel ha lasciato il PC. Ciò che apre la shell di Windows (Esplora
# file, le Impostazioni) compare sul desktop di chi usa il PC anche da qui.
#
# Esce con il codice della prova; con 3 se durante la prova un programma di build\ ha avuto il primo piano sullo schermo
# vero. Se viene fermato, Windows chiude anche ciò che ha avviato: lì nessuno vedrebbe una finestra rimasta aperta.
import ctypes as C, os, subprocess, sys, time
from ctypes import wintypes as W

NOME = "z-prove"
U, K = C.WinDLL("user32", use_last_error=True), C.WinDLL("kernel32", use_last_error=True)
U.CreateDesktopW.restype = W.HANDLE
U.CreateDesktopW.argtypes = [W.LPCWSTR, W.LPCWSTR, C.c_void_p, W.DWORD, W.DWORD, C.c_void_p]
U.GetForegroundWindow.restype = W.HWND
U.GetWindowThreadProcessId.argtypes = [W.HWND, C.POINTER(W.DWORD)]
K.GetStdHandle.restype = W.HANDLE
K.GetStdHandle.argtypes = [W.DWORD]
K.SetHandleInformation.argtypes = [W.HANDLE, W.DWORD, W.DWORD]
K.CreateJobObjectW.restype = W.HANDLE
K.SetInformationJobObject.argtypes = [W.HANDLE, C.c_int, C.c_void_p, W.DWORD]
K.AssignProcessToJobObject.argtypes = [W.HANDLE, W.HANDLE]
K.ResumeThread.argtypes = [W.HANDLE]
K.TerminateProcess.argtypes = [W.HANDLE, W.UINT]
K.WaitForSingleObject.argtypes = [W.HANDLE, W.DWORD]
K.GetExitCodeProcess.argtypes = [W.HANDLE, C.POINTER(W.DWORD)]
K.OpenProcess.restype = W.HANDLE
K.QueryFullProcessImageNameW.argtypes = [W.HANDLE, W.DWORD, W.LPWSTR, C.POINTER(W.DWORD)]
K.CloseHandle.argtypes = [W.HANDLE]


class StartupInfo(C.Structure):
    _fields_ = [("cb", W.DWORD), ("riservato", W.LPWSTR), ("desktop", W.LPWSTR), ("titolo", W.LPWSTR)] + \
               [(n, W.DWORD) for n in ("x", "y", "dx", "dy", "cx", "cy", "colore", "flags")] + \
               [("mostra", W.WORD), ("cb2", W.WORD), ("riservato2", C.c_void_p), ("input", W.HANDLE), ("output", W.HANDLE), ("errori", W.HANDLE)]


class ProcessInfo(C.Structure):
    _fields_ = [("processo", W.HANDLE), ("thread", W.HANDLE), ("pid", W.DWORD), ("tid", W.DWORD)]


class JobLimiti(C.Structure):  # JOBOBJECT_EXTENDED_LIMIT_INFORMATION
    _fields_ = [("tempo", C.c_int64 * 2), ("flags", W.DWORD), ("min_ws", C.c_size_t), ("max_ws", C.c_size_t), ("processi", W.DWORD),
                ("affinita", C.c_size_t), ("priorita", W.DWORD), ("classe", W.DWORD), ("io", C.c_uint64 * 6), ("memoria", C.c_size_t * 4)]


def davanti():
    """Il programma di build\\ in primo piano sullo schermo vero, se non è quello che usa Zyruel (z-f.exe, z-t.exe)."""
    pid = W.DWORD()
    U.GetWindowThreadProcessId(U.GetForegroundWindow(), C.byref(pid))
    p = K.OpenProcess(0x1000, False, pid.value)  # PROCESS_QUERY_LIMITED_INFORMATION
    if not p:
        return ""
    b, n = C.create_unicode_buffer(1024), W.DWORD(1024)
    K.QueryFullProcessImageNameW(p, 0, b, C.byref(n))
    K.CloseHandle(p)
    cartella, nome = os.path.split(b.value.lower())
    return nome if os.path.basename(cartella) == "build" and nome not in ("z-f.exe", "z-t.exe") else ""


def main():
    a = sys.argv[1:]
    lascia = a[:1] == ["--lascia"]
    a = a[lascia:]
    if not a or a[0].startswith("-"):
        sys.exit("uso: a-parte.py [--lascia] <script.py | programma.exe> [argomenti]")
    if a[0].lower().endswith(".py"):
        a = [sys.executable, "-I", "-X", "utf8"] + a
    else:
        a[0] = os.path.abspath(a[0])
    desktop = U.CreateDesktopW(NOME, None, None, 0, 0x10000000, None)  # GENERIC_ALL; se c'è già, è quello
    if not desktop:
        sys.exit("il desktop a parte non si crea (errore %d)" % C.get_last_error())
    si, pi = StartupInfo(), ProcessInfo()
    si.cb, si.desktop = C.sizeof(si), "WinSta0\\" + NOME
    if not lascia:  # una finestra lasciata non deve tenere aperta l'uscita di chi ha lanciato
        si.flags = 0x100  # STARTF_USESTDHANDLES
        si.input, si.output, si.errori = (K.GetStdHandle(x) for x in (0xFFFFFFF6, 0xFFFFFFF5, 0xFFFFFFF4))
        for h in (si.input, si.output, si.errori):
            K.SetHandleInformation(h, 1, 1)  # HANDLE_FLAG_INHERIT
    riga = C.create_unicode_buffer(subprocess.list2cmdline(a))
    # CREATE_NO_WINDOW | CREATE_SUSPENDED: nel job prima che possa avviare altro
    if not K.CreateProcessW(None, riga, None, None, not lascia, 0x08000004, None, None, C.byref(si), C.byref(pi)):
        sys.exit("%s non parte (errore %d)" % (a[0], C.get_last_error()))
    if lascia:
        K.ResumeThread(pi.thread)
        print(pi.pid)
        return 0
    job, lim = K.CreateJobObjectW(None, None), JobLimiti()
    lim.flags = 0x2000  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    if not K.SetInformationJobObject(job, 9, C.byref(lim), C.sizeof(lim)) or not K.AssignProcessToJobObject(job, pi.processo):
        e = C.get_last_error()
        K.TerminateProcess(pi.processo, 1)
        sys.exit("il job non si prepara (errore %d)" % e)
    K.ResumeThread(pi.thread)
    presi = {}
    t0 = time.monotonic()
    while K.WaitForSingleObject(pi.processo, 30) == 0x102:  # WAIT_TIMEOUT
        nome = davanti()
        if nome:
            presi.setdefault(nome, time.monotonic() - t0)
    codice = W.DWORD()
    K.GetExitCodeProcess(pi.processo, C.byref(codice))
    for nome, s in presi.items():
        print("PRIMO PIANO PRESO sullo schermo vero: %s dopo %.1f s" % (nome, s), flush=True)
    return 3 if presi else codice.value


sys.exit(main())
