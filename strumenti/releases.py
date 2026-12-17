# [z] — releases.json di una cartella di aggiornamenti (core/update.cpp, ZF_UPD_SOURCE; prompt 124).
#
#   python -I -X utf8 strumenti\releases.py <cartella> --file=<ZF_FILE> --tag=<ZF_TAG>
#
# Nella cartella, per ogni versione, l'exe e la sua firma (strumenti\firma.cpp: build\firma.exe <exe>):
#
#   <ZF_FILE>-1.2.0.exe        <ZF_FILE>-1.2.0.exe.sig
#   <ZF_FILE>-1.3.0-beta.1.exe <ZF_FILE>-1.3.0-beta.1.exe.sig
#
# Lo script scrive <cartella>\releases.json: lo stesso formato dell'API delle Release di GitHub, dalla
# più nuova, con dimensione e impronta SHA-256 veri. L'app lo legge con ReadFile, se la sua sorgente è
# una cartella (id.h: ZF_UPD_SOURCE, o --aggiorna-da=<cartella>); da un server (--aggiorna-da=<url>) lo
# stesso file va servito, con in più <base> davanti ai nomi (--base=http://127.0.0.1:8766/).
#
#   --file  il nome dei file dell'app (ZF_FILE in id.h); senza, tutti i *-<versione>.exe della cartella
#   --tag   il prefisso dei tag (ZF_TAG: "z-f-v"): il tag di una versione è <tag><versione>
#   --base  davanti ai nomi nei download (solo per un server; da una cartella non conta)
#
# Il formato di ogni Release, quello che l'app legge (updRun): tag_name, prerelease, draft, html_url
# (da una cartella non serve) e assets: l'exe con name, size, digest ("sha256:<64 cifre>",
# obbligatorio) e il suo .sig con name. Le versioni con un "-" (1.3.0-beta.1) sono prerelease.
import hashlib, json, os, re, sys


def releases(root, file, tag, base=""):
    """Le Release di <root>, dalla più nuova (l'ordine delle versioni è quello del nome: si ordina per
    numeri, e a parità la beta prima della stabile)."""
    found = []
    pattern = re.compile((re.escape(file) if file else r".+?") + r"-(\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?)\.exe")
    for name in os.listdir(root):
        m = pattern.fullmatch(name)
        if not m:
            if name.endswith(".exe"):
                print("saltato (il nome non è <file>-<versione>.exe):", name, file=sys.stderr)
            continue
        ver = m.group(1)
        data = open(os.path.join(root, name), "rb").read()
        assets = [{"name": name, "size": len(data), "digest": "sha256:" + hashlib.sha256(data).hexdigest(),
                   "browser_download_url": base + name}]
        if os.path.exists(os.path.join(root, name + ".sig")):
            assets.append({"name": name + ".sig", "size": 64, "digest": None, "browser_download_url": base + name + ".sig"})
        found.append((ver, {"tag_name": tag + ver, "prerelease": "-" in ver, "draft": False,
                            "html_url": base + "pagina-" + ver, "assets": assets}))

    def key(v):
        core, _, pre = v[0].partition("-")
        # una versione senza "-" è più nuova della sua beta
        return tuple(int(n) for n in core.split(".")), pre == "", [(0, int(p)) if p.isdigit() else (1, p) for p in pre.split(".")]
    return [r for _, r in sorted(found, key=key, reverse=True)]


def write(root, out):
    """Scrive <root>\\releases.json con le Release di releases() (più, se serve, altre davanti)."""
    json.dump(out, open(os.path.join(root, "releases.json"), "w"), indent=1)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")  # la console di Windows non è UTF-8, e -I ignora PYTHONUTF8
    opts = {a[2:].split("=")[0]: a.split("=", 1)[1] for a in sys.argv[1:] if a.startswith("--") and "=" in a}
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) != 1 or "tag" not in opts:
        sys.exit("Uso: python -I -X utf8 strumenti\\releases.py <cartella> --tag=<ZF_TAG> [--file=<ZF_FILE>] [--base=<url>]")
    out = releases(args[0], opts.get("file", ""), opts["tag"], opts.get("base", ""))
    write(args[0], out)
    print("releases.json:", [r["tag_name"] for r in out])
