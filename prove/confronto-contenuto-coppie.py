# Prompt 181: crea le coppie che «confronto-contenuto-misura.exe leggi» legge (in un processo a sé).
# Uso:  python -I -X utf8 prove\confronto-contenuto-coppie.py <cartella> <coppie> <byte> [sospetta]
# Quattro cartelle per lato (<cartella>\a\d0…d3 e b\d0…d3), contenuto casuale e uguale, stessa data. Con «sospetta» c'è
# una coppia in più, la più grande (1 MB), diversa nell'ultimo byte e con la data di b spostata di un giorno.
# Le crea Python e non il programma di misura perché l'antivirus scansiona alla chiusura i file scritti dall'exe di
# prova, e alla prima apertura quelli scritti da Python: 2.000 coppie con 8 thread di sfondo, 65 ms contro 7,6 s
# (27/12/2026). Il caso «file nuovi» è il secondo.
import os, sys

DATA = 1700000000


def scrivi(p, b, t):
    with open(p, "wb") as f:
        f.write(b)
    os.utime(p, (t, t))


def main():
    if len(sys.argv) < 4:
        sys.exit("uso: confronto-contenuto-coppie.py <cartella> <coppie> <byte> [sospetta]")
    base, n, size = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    for lato in "ab":
        for d in range(4):
            os.makedirs(os.path.join(base, lato, "d%d" % d), exist_ok=True)
    for i in range(n):
        b = os.urandom(size)
        for lato in "ab":
            scrivi(os.path.join(base, lato, "d%d" % (i % 4), "f%d.dat" % i), b, DATA)
    if "sospetta" in sys.argv[4:]:
        b = os.urandom(1 << 20)
        scrivi(os.path.join(base, "a", "d3", "sospetta.dat"), b, DATA)
        scrivi(os.path.join(base, "b", "d3", "sospetta.dat"), b[:-1] + bytes([b[-1] ^ 1]), DATA + 86400)


if __name__ == "__main__":
    main()
