# [z]t — quali processi tengono handle di file e quali non si aprono per copiarli (PROCESS_DUP_HANDLE): ciò che alza
# «partial» nella ricerca di chi tiene aperto una cartella (app/z-t/aperti.cpp). Legge e conta: non tocca niente e non
# legge comandi. Senza diritti conta e basta; con i diritti accende il privilegio di debug, come fa [z]t. L'uscita va
# sullo schermo o nel file dato come argomento (lo passa zt-diritti-prova.py, che lo lancia).
import ctypes as C
import ctypes.wintypes as W
import os
import sys

k = C.WinDLL("kernel32", use_last_error=True)
adv = C.WinDLL("advapi32", use_last_error=True)
nt = C.WinDLL("ntdll")
k.CloseHandle.argtypes = [W.HANDLE]
k.OpenProcess.restype = k.CreateFileW.restype = k.GetCurrentProcess.restype = k.CreateToolhelp32Snapshot.restype = W.HANDLE
adv.OpenProcessToken.argtypes = [W.HANDLE, W.DWORD, C.POINTER(W.HANDLE)]

SISTEMA = ("system", "registry", "smss.exe", "csrss.exe", "wininit.exe", "services.exe", "lsass.exe", "winlogon.exe",
           "dwm.exe", "fontdrvhost.exe", "msmpeng.exe")


class LUID(C.Structure):
    _fields_ = [("lo", W.DWORD), ("hi", W.LONG)]


class PRIV(C.Structure):
    _fields_ = [("n", W.DWORD), ("luid", LUID), ("attr", W.DWORD)]


class H(C.Structure):
    _fields_ = [("obj", C.c_void_p), ("pid", C.c_size_t), ("value", C.c_size_t), ("access", W.ULONG),
                ("bt", W.USHORT), ("type", W.USHORT), ("attrs", W.ULONG), ("res", W.ULONG)]


class PE(C.Structure):
    _fields_ = [("size", W.DWORD), ("usage", W.DWORD), ("pid", W.DWORD), ("heap", C.c_void_p), ("mod", W.DWORD),
                ("threads", W.DWORD), ("ppid", W.DWORD), ("pri", W.LONG), ("flags", W.DWORD), ("exe", C.c_wchar * 260)]


def debug_on():
    t = W.HANDLE()
    adv.OpenProcessToken(k.GetCurrentProcess(), 0x28, C.byref(t))
    p = PRIV(1, LUID(), 2)
    adv.LookupPrivilegeValueW(None, "SeDebugPrivilege", C.byref(p.luid))
    adv.AdjustTokenPrivileges(t, False, C.byref(p), 0, None, None)
    return C.get_last_error() == 0


def names():
    snap = k.CreateToolhelp32Snapshot(2, 0)
    e = PE()
    e.size = C.sizeof(PE)
    out = {}
    ok = k.Process32FirstW(snap, C.byref(e))
    while ok:
        out[e.pid] = e.exe
        ok = k.Process32NextW(snap, C.byref(e))
    return out


def main():
    out = open(sys.argv[1], "w", encoding="utf-8") if len(sys.argv) > 1 else sys.stdout
    print("privilegio di debug:", "acceso" if debug_on() else "non c'è (senza diritti)", file=out)
    mine = k.CreateFileW(sys.executable, 0, 7, None, 3, 0, None)
    buf = C.create_string_buffer(64 << 20)
    assert nt.NtQuerySystemInformation(64, buf, len(buf), None) >= 0
    n = C.c_size_t.from_buffer(buf).value
    hs = (H * n).from_buffer(buf, 2 * C.sizeof(C.c_size_t))
    me = os.getpid()
    ftype = next(h.type for h in hs if h.pid == me and h.value == mine)
    count = {}
    for h in hs:
        if h.type == ftype and h.pid != me:
            count[h.pid] = count.get(h.pid, 0) + 1
    nm = names()
    closed = []
    for pid, c in count.items():
        h = k.OpenProcess(0x40 | 0x1000, False, pid)  # PROCESS_DUP_HANDLE | QUERY_LIMITED, come holdHandles
        if h:
            k.CloseHandle(h)
        else:
            closed.append((c, nm.get(pid, "?"), pid, C.get_last_error()))
    print(f"processi con handle di file: {len(count)}, handle: {sum(count.values())}", file=out)
    print(f"non si aprono: {len(closed)} processi, {sum(c for c, *_ in closed)} handle di file", file=out)
    for c, name, pid, err in sorted(closed, reverse=True):
        print(f"  {name:40} pid {pid:6}  handle {c:5}  errore {err}", file=out)
    # Quali processi di sistema Windows segna come critici: gli altri [z]t coi diritti li termina dopo «Terminare?»
    for pid, name in sorted(nm.items(), key=lambda e: e[1].lower()):
        if name.lower() not in SISTEMA:
            continue
        h = k.OpenProcess(0x1000, False, pid)
        err, crit = C.get_last_error(), W.BOOL()
        if not h:
            stato = f"non si apre, errore {err}"
        elif not k.IsProcessCritical(W.HANDLE(h), C.byref(crit)):
            stato = f"nessuna risposta, errore {C.get_last_error()}"
        else:
            stato = "critico" if crit.value else "NON critico"
        t = k.OpenProcess(0x1001, False, pid)  # aprirlo per terminarlo: si guarda solo se Windows lo concede
        for x in (h, t):
            if x:
                k.CloseHandle(x)
        print(f"  {name:28} pid {pid:6}  {stato}; aprirlo per terminarlo: {'concesso' if t else 'negato'}", file=out)


main()
