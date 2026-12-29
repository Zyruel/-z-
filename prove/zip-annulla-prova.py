# [z]f — l'estrazione da uno zip con un blocco Deflate solo si ferma all'annullamento (prompt 211, zInflate). Scrive uno
# zip con un file di 256 MB di zeri, compresso a livello 1 (con lo zlib-ng di Python 3.14: un blocco solo, seguito da
# uno vuoto), compila prove/zip-annulla-prova.cpp e lo lancia. Niente finestre né dati di [z]f.
#
#   python -I -X utf8 prove/zip-annulla-prova.py
# Esce con 1 se l'estrazione non si ferma.
import os, subprocess, sys, zipfile, zlib

QUI = os.path.dirname(os.path.abspath(__file__))
RADICE = os.path.dirname(QUI)
DIR = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-prova", "zip-annulla")
ZIP = os.path.join(DIR, "un-blocco-" + zlib.ZLIB_VERSION + ".zip") # uno zip per versione di zlib: cambia il modo di comprimere


def main():
    # Con uno zlib classico lo zip ha molti blocchi, e il controllo tra un blocco e l'altro (che c'era già) basta: la prova
    # passerebbe anche senza la correzione. Meglio dirlo che dare un «ok» che non prova niente
    if "zlib-ng" not in zlib.ZLIB_VERSION:
        sys.exit("nessuna prova: serve lo zlib-ng (Python 3.14), per avere un blocco Deflate solo; qui c'è zlib " + zlib.ZLIB_VERSION)
    os.makedirs(DIR, exist_ok=True)
    if not os.path.exists(ZIP):
        with zipfile.ZipFile(ZIP, "w", zipfile.ZIP_DEFLATED, compresslevel=1) as z:
            with z.open("zeri.bin", "w") as f:
                pezzo = bytes(1 << 20)
                for _ in range(256):
                    f.write(pezzo)
    print("zlib", zlib.ZLIB_VERSION, "- zip di", os.path.getsize(ZIP), "byte")
    r = subprocess.run(["cmd", "/c", ".\\build.bat", "prova", "prove\\zip-annulla-prova.cpp"], cwd=RADICE, capture_output=True)
    if r.returncode:
        sys.exit("compilazione fallita\n" + r.stdout.decode("cp850", "replace")[-3000:] + r.stderr.decode("cp850", "replace")[-1500:])
    r = subprocess.run([os.path.join(RADICE, "build", "zip-annulla-prova.exe"), ZIP, "zeri.bin"], capture_output=True)
    print(r.stdout.decode("utf-8", "replace").strip())
    sys.exit(r.returncode)


main()
