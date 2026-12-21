"""[z]f — gli handle di un processo, contati per tipo (prompt 159). Il pannello F12 e memoria.ps1 danno solo il totale
(`HandleCount`); per capire che cosa lo fa salire serve il tipo: Event, Section, File, Key, Thread, Mutant, Semaphore...

Uso (da Bash; da PowerShell lo stesso con `python -I -X utf8`):
  python -I -X utf8 prove/handle-tipi.py <pid> [<pid> ...] [--nomi] [--csv file.csv] [--ogni 5 --per 600]
  --nomi    per i tipi Key, Section, File, Directory, Mutant, Semaphore anche il nome (può mancare: i file sincroni
            bloccano la richiesta del nome, quindi per ogni handle ci si prova su un thread con 0,3 s di tempo, e un
            handle che blocca lascia il suo thread fino alla fine: per prove lunghe con --ogni meglio senza --nomi)
  --ogni N --per M   un campione ogni N secondi per M secondi (con --csv una riga per campione e tipo)
Sola lettura: duplica gli handle nel processo dello script, non tocca il processo letto. Solo per processi dello
stesso utente (PROCESS_DUP_HANDLE). Python e Windows a 64 bit (gli scostamenti delle strutture sono quelli di x64).
"""
import csv, ctypes, sys, threading, time
from collections import Counter
from ctypes import wintypes as W

sys.stdout.reconfigure(encoding="utf-8")
N = ctypes.windll.ntdll
K = ctypes.WinDLL("kernel32", use_last_error=True)
K.OpenProcess.restype = ctypes.c_void_p
K.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
K.GetCurrentProcess.restype = ctypes.c_void_p
K.DuplicateHandle.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p), W.DWORD, W.BOOL, W.DWORD]
K.CloseHandle.argtypes = [ctypes.c_void_p]
N.NtQueryObject.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, W.ULONG, ctypes.POINTER(W.ULONG)]
N.NtQuerySystemInformation.argtypes = [ctypes.c_int, ctypes.c_void_p, W.ULONG, ctypes.POINTER(W.ULONG)]

SYSTEM_EXTENDED_HANDLE_INFORMATION = 64
DUP_SAME_ACCESS = 2


class Voce(ctypes.Structure):   # SYSTEM_HANDLE_TABLE_ENTRY_INFO_EX
    _fields_ = [("oggetto", ctypes.c_void_p), ("pid", ctypes.c_size_t), ("valore", ctypes.c_size_t), ("accesso", W.ULONG),
                ("traccia", W.USHORT), ("tipo", W.USHORT), ("attributi", W.ULONG), ("riservato", W.ULONG)]


def tutti_gli_handle():
    dim = 1 << 22
    while True:
        buf = ctypes.create_string_buffer(dim)
        ret = W.ULONG(0)
        st = N.NtQuerySystemInformation(SYSTEM_EXTENDED_HANDLE_INFORMATION, buf, dim, ctypes.byref(ret))
        if st == 0:
            break
        if (st & 0xFFFFFFFF) != 0xC0000004:   # STATUS_INFO_LENGTH_MISMATCH: si riprova più grande
            raise OSError("NtQuerySystemInformation: 0x%X" % (st & 0xFFFFFFFF))
        dim = max(dim * 2, ret.value + (1 << 20))
    n = ctypes.c_size_t.from_buffer(buf).value
    return (Voce * n).from_buffer(buf, 16), buf


def testo_oggetto(h, classe):
    """La stringa (UNICODE_STRING all'inizio del risultato) di NtQueryObject: classe 1 = nome, 2 = nome del tipo"""
    buf = ctypes.create_string_buffer(2048)
    ret = W.ULONG(0)
    if N.NtQueryObject(h, classe, buf, 2048, ctypes.byref(ret)) != 0:
        return None
    lung = int.from_bytes(buf.raw[0:2], "little")
    ptr = int.from_bytes(buf.raw[8:16], "little")
    return ctypes.wstring_at(ptr, lung // 2) if lung else ""


def nomi_dei_tipi():
    """Indice del tipo → nome, da NtQueryObject(NULL, ObjectTypesInformation): per i tipi di cui nessun handle si duplica"""
    dim = 1 << 16
    while True:
        buf = ctypes.create_string_buffer(dim)
        ret = W.ULONG(0)
        st = N.NtQueryObject(None, 3, buf, dim, ctypes.byref(ret))
        if st == 0:
            break
        if (st & 0xFFFFFFFF) != 0xC0000004:
            return {}
        dim = max(dim * 2, ret.value + 4096)
    base = ctypes.addressof(buf)
    n = int.from_bytes(buf.raw[0:4], "little")
    pos = (base + 8 + 7) & ~7   # la prima voce comincia dopo il conteggio, allineata a 8
    out = {}
    for _ in range(n):
        lung = int.from_bytes(ctypes.string_at(pos, 2), "little")
        massima = int.from_bytes(ctypes.string_at(pos + 2, 2), "little")
        ptr = int.from_bytes(ctypes.string_at(pos + 8, 8), "little")
        out[ctypes.string_at(pos + 0x5A, 1)[0]] = ctypes.wstring_at(ptr, lung // 2)   # OBJECT_TYPE_INFORMATION.TypeIndex
        pos = (ptr + massima + 7) & ~7
    return out


def nome_con_tempo(h, secondi=0.3):
    """Il nome di un handle, o None: certi file (pipe sincrone) bloccano NtQueryObject, quindi su un thread che si abbandona"""
    out = []
    t = threading.Thread(target=lambda: out.append(testo_oggetto(h, 1)), daemon=True)
    t.start()
    t.join(secondi)
    return out[0] if out else "(blocca)"


def conta(pid, nomi=False):
    ps = K.OpenProcess(0x0040 | 0x1000, False, pid)   # PROCESS_DUP_HANDLE | PROCESS_QUERY_LIMITED_INFORMATION
    if not ps:
        sys.exit("OpenProcess(%d) non riesce (errore %d)" % (pid, ctypes.get_last_error()))
    voci, _buf = tutti_gli_handle()
    per_tipo, dettagli, indici, mancanti = Counter(), Counter(), {}, Counter()
    mio = K.GetCurrentProcess()
    for v in voci:
        if v.pid != pid:
            continue
        h = ctypes.c_void_p()
        if not K.DuplicateHandle(ps, ctypes.c_void_p(v.valore), mio, ctypes.byref(h), 0, False, DUP_SAME_ACCESS):
            mancanti[v.tipo] += 1   # il tipo si sa dall'indice, se un altro handle dello stesso tipo si è duplicato
            continue
        tipo = testo_oggetto(h, 2) or "?"
        indici[v.tipo] = tipo
        per_tipo[tipo] += 1
        if nomi and tipo in ("Key", "Section", "File", "Directory", "Mutant", "Semaphore"):
            n = nome_con_tempo(h)
            if n is not None:
                dettagli[(tipo, n)] += 1
        K.CloseHandle(h)
    K.CloseHandle(ps)
    tipi = nomi_dei_tipi()
    for i, n in mancanti.items():   # senza accesso per duplicarli (EtwRegistration…): contati lo stesso, col tipo per indice
        per_tipo["%s (non duplicabile)" % (indici.get(i) or tipi.get(i) or "tipo #%d" % i)] += n
    return per_tipo, dettagli


def main():
    args = sys.argv[1:]
    nomi = "--nomi" in args
    if nomi:
        args.remove("--nomi")
    csv_file = ogni = per = None
    try:
        for nome in ("--csv", "--ogni", "--per"):
            if nome in args:
                i = args.index(nome)
                val = args[i + 1]
                del args[i:i + 2]
                if nome == "--csv":
                    csv_file = val
                elif nome == "--ogni":
                    ogni = float(val)
                else:
                    per = float(val)
        pids = [int(a) for a in args]
    except (IndexError, ValueError):   # un'opzione senza valore, un valore o un PID che non è un numero, un'opzione che non c'è
        sys.exit(__doc__)
    if not pids:
        sys.exit(__doc__)
    t0 = time.time()
    while True:
        for pid in pids:
            per_tipo, dettagli = conta(pid, nomi)
            t = round(time.time() - t0)
            print("pid %d, t %d s, handle %d: %s" % (pid, t, sum(per_tipo.values()), ", ".join("%s %d" % kv for kv in per_tipo.most_common())))
            for (tipo, nome), n in sorted(dettagli.items()):
                print("    %-10s %3d  %s" % (tipo, n, nome))
            if csv_file:
                nuovo = False
                try:
                    open(csv_file, "r").close()
                except OSError:
                    nuovo = True
                with open(csv_file, "a", encoding="utf-8", newline="") as f:
                    w = csv.writer(f)
                    if nuovo:
                        w.writerow(["t_s", "pid", "tipo", "n"])
                    for tipo, n in per_tipo.items():
                        w.writerow([t, pid, tipo, n])
        if not ogni or time.time() - t0 >= (per or 0):
            break
        time.sleep(ogni)


if __name__ == "__main__":
    main()
