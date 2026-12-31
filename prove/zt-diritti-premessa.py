# [z]t — la premessa delle prove con i diritti (prompt 233): uno script avviato con i diritti di amministratore
# avvia z-t-dev, che li eredita, e gli manda messaggi e tasti. Basta un «Sì» a Windows, per questo script.
# Fa solo questo: avvia un processo-prova.exe, lo sceglie con il filtro, preme Canc due volte, guarda che sia
# finito e chiude ciò che ha avviato (per PID). Non legge comandi da nessuna parte e finisce da sé (al più 90 s).
# Non crea servizi, attività o chiavi di registro. L'esito va in build\diritti-premessa.txt.
#
# Uso (da PowerShell, nella cartella del progetto), con build\z-t-dev.exe e build\processo-prova.exe compilati:
#   Start-Process C:\Python314\python.exe -Verb RunAs -WindowStyle Hidden -Wait -ArgumentList '-I','-X','utf8','prove\zt-diritti-premessa.py'
import ctypes, os, runpy, sys, threading, time
from ctypes import wintypes as W

QUI = os.path.dirname(os.path.abspath(__file__))
ESITO = os.path.join(QUI, "..", "build", "diritti-premessa.txt")
MASSIMO_S = 90


def elevato(pid=None):
    """Il token del processo pid (o di questo) è elevato?"""
    k, a = ctypes.windll.kernel32, ctypes.windll.advapi32
    k.OpenProcess.restype = W.HANDLE
    k.GetCurrentProcess.restype = W.HANDLE
    a.OpenProcessToken.argtypes = [W.HANDLE, W.DWORD, ctypes.POINTER(W.HANDLE)]
    k.CloseHandle.argtypes = [W.HANDLE]
    a.GetTokenInformation.argtypes = [W.HANDLE, ctypes.c_int, ctypes.c_void_p, W.DWORD, ctypes.POINTER(W.DWORD)]
    h = k.OpenProcess(0x1000, False, pid) if pid else k.GetCurrentProcess()  # QUERY_LIMITED_INFORMATION
    tok, v, n = W.HANDLE(), W.DWORD(), W.DWORD()
    if not h or not a.OpenProcessToken(h, 8, ctypes.byref(tok)):  # TOKEN_QUERY
        return False
    ok = a.GetTokenInformation(tok, 20, ctypes.byref(v), 4, ctypes.byref(n))  # TokenElevation
    k.CloseHandle(tok)
    return bool(ok and v.value)


def main():
    sys.stdout = sys.stderr = open(ESITO, "w", encoding="utf-8", buffering=1)
    if not elevato():
        sys.exit("NO  lo script non ha i diritti")
    print("ok  lo script ha i diritti")
    B = runpy.run_path(os.path.join(QUI, "zt-blocco-prova.py"), run_name="lib")  # la finestra e i processi di prova
    if any(c == "z-t-dev" for _, _, c in B["F"]["finestre"]()):
        sys.exit("NO  z-t-dev è già aperto: non si tocca")

    def scaduto():
        print("NO  tempo massimo")
        B["chiudi_tutti"]()
        if w:
            w.p.kill()
        rimetti()
        os._exit(1)

    def rimetti():
        if prima is not None:
            open(imp, "wb").write(prima)
        elif os.path.exists(imp):
            os.remove(imp)

    w = None
    imp = os.path.join(os.environ["APPDATA"], "z-t-dev", "impostazioni.txt")
    prima = open(imp, "rb").read() if os.path.exists(imp) else None
    t = threading.Timer(MASSIMO_S, scaduto)
    t.daemon = True
    t.start()
    try:
        w = B["Finestra"](["--scala=1"])
        print("ok  z-t-dev ha i diritti" if elevato(w.p.pid) else "NO  z-t-dev non ha i diritti")
        p = B["avvia"](B["PROVA"], "dorme")
        w.scegli("processo-prova", [p])
        print("ok  risponde alle domande e il filtro scritto a messaggi sceglie il processo di prova")
        w.canc()
        chiede = w.chiedi(1) == 2 and p.vivo()
        w.canc()
        time.sleep(1.0)
        print("ok  Canc due volte lo termina" if chiede and not p.vivo() else "NO  Canc: chiede=%s vivo=%s" % (chiede, p.vivo()))
    except (Exception, SystemExit) as e:
        print("NO  %r" % (e,))
    finally:
        if w:
            w.chiudi()
        B["chiudi_tutti"]()
        rimetti()
    print("fine")


if __name__ == "__main__":
    main()
