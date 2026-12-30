# [z]f — la fermata delle suite a messaggi (finti.Finestra): con la finestra, o il posto d'arrivo, fuori dalle cartelle
# di prova nessun gesto che cambia i file parte. Nessuna finestra e nessun gesto vero: user32 è sostituito da una copia
# che scrive i messaggi invece di mandarli, e le cartelle «fuori» sono solo nomi.
# Uso:  python -I -X utf8 prove\fermata-prova.py
import contextlib, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import finti
from finti import ALT, CTRL, DEL, ENTER, PROVE_DIR, RILASCIA, RIGHT, LEFT, SHIFT, APPS, Esiti, Finestra

DENTRO = os.path.join(PROVE_DIR, "fermata", "dentro")
FUORI = os.path.join(os.environ["LOCALAPPDATA"], "Temp", "z-f-fuori", "fermata")
MSG_RILASCIO = 0xC123


class UFinto:
    """user32 per le prove della fermata: i messaggi si scrivono in mandati, il resto non fa niente."""

    def __init__(self):
        self.mandati = []

    def PostMessageW(self, h, m, wp, lp):
        self.mandati.append((m, wp))
        return 1

    def SendMessageTimeoutW(self, h, m, wp, lp, *a):
        self.mandati.append((m, wp))
        return 1

    def RegisterWindowMessageW(self, nome):
        return MSG_RILASCIO

    def GetDoubleClickTime(self):
        return 0

    def __getattr__(self, nome):
        return lambda *a: 0


def finestra(aperta, arrivo=None):
    """Una Finestra che crede di mostrare `aperta` e che il posto d'arrivo di Copia → o di un rilascio sia `arrivo`
    (None: non si sa, come con una build vera)."""
    w = Finestra()
    w.h = 1
    w.cartella = lambda: aperta
    w.aspetta_letti = lambda *a: None
    w.destinazioni = lambda *a: None if arrivo is None else [arrivo]
    w.premuti = lambda mods: contextlib.nullcontext()
    return w


def fermata(w, gesto, parte):
    """gesto su w: (si è fermata, il gesto è partito). parte(m, wp) riconosce il messaggio che fa il gesto."""
    finto = finti.U = UFinto()
    try:
        gesto(w)
        ferma = False
    except SystemExit as e:
        ferma = str(e)
    return ferma, any(parte(m, wp) for m, wp in finto.mandati)


def tasto(vk):
    return lambda m, wp: m in (0x100, 0x104) and wp == vk


def main():
    esiti = Esiti()
    vero = finti.U
    sorgente = os.environ.get("ZF_PROVA_RILASCIO")
    os.environ["ZF_PROVA_RILASCIO"] = os.path.join(DENTRO, "sorgente.txt")

    def ferma(nome, w, gesto, parte):
        si, partito = fermata(w, gesto, parte)
        esiti.ok("%s: ferma" % nome, si and not partito)

    def passa(nome, w, gesto, parte):
        si, partito = fermata(w, gesto, parte)
        esiti.ok("%s: passa (%%s)" % nome, not si and partito, si or "")

    premuto = lambda m, wp: m == 0x201
    rilasciato = lambda m, wp: m == MSG_RILASCIO and wp & RILASCIA
    scelta = lambda w: (w.tasto(APPS), w.tasto(ENTER))
    scelta_col_mouse = lambda w: (w.destro(10, 10), w.clic(20, 20))
    copia = lambda w: w.con([CTRL, ALT], RIGHT)
    rilascio = lambda w: w.rilascio(10, 10, 1 | RILASCIA)

    ferma("voce di menu con Invio, fuori", finestra(FUORI), scelta, tasto(ENTER))
    ferma("voce di menu col mouse, fuori", finestra(FUORI), scelta_col_mouse, premuto)
    passa("voce di menu con Invio, dentro", finestra(DENTRO, DENTRO), scelta, tasto(ENTER))
    passa("voce di menu col mouse, dentro", finestra(DENTRO, DENTRO), scelta_col_mouse, premuto)
    passa("clic senza menu, fuori", finestra(FUORI), lambda w: w.clic(20, 20), premuto)
    passa("Invio senza menu, fuori", finestra(FUORI), lambda w: w.tasto(ENTER), tasto(ENTER))
    passa("clic dopo un menu chiuso con Esc, fuori", finestra(FUORI), lambda w: (w.tasto(APPS), w.tasto(27), w.clic(20, 20)), premuto)
    ferma("voce di menu con l'arrivo di Copia → fuori", finestra(DENTRO, FUORI), scelta, tasto(ENTER))

    ferma("rilascio con l'arrivo fuori", finestra(DENTRO, FUORI), rilascio, rilasciato)
    ferma("rilascio con la finestra fuori", finestra(FUORI, DENTRO), rilascio, rilasciato)
    ferma("rilascio senza sapere l'arrivo", finestra(DENTRO), rilascio, rilasciato)
    passa("rilascio dentro", finestra(DENTRO, DENTRO), rilascio, rilasciato)
    passa("file solo sopra, senza rilascio, fuori", finestra(FUORI), lambda w: w.rilascio(10, 10, 1),
          lambda m, wp: m == MSG_RILASCIO)
    os.environ["ZF_PROVA_RILASCIO"] = os.path.join(FUORI, "sorgente.txt")
    ferma("rilascio con il file di partenza fuori", finestra(DENTRO, DENTRO), rilascio, rilasciato)
    os.environ["ZF_PROVA_RILASCIO"] = os.path.join(DENTRO, "sorgente.txt")

    ferma("Copia → con l'arrivo fuori", finestra(DENTRO, FUORI), copia, tasto(RIGHT))
    ferma("Copia ← con l'arrivo fuori", finestra(DENTRO, FUORI), lambda w: w.con([CTRL, ALT], LEFT), tasto(LEFT))
    ferma("Copia → senza sapere l'arrivo", finestra(DENTRO), copia, tasto(RIGHT))
    passa("Copia → dentro", finestra(DENTRO, DENTRO), copia, tasto(RIGHT))

    ferma("Ctrl+Maiusc+F (file nuovo), fuori", finestra(FUORI), lambda w: w.con([CTRL, SHIFT], ord("F")), tasto(ord("F")))
    ferma("Canc, fuori", finestra(FUORI), lambda w: w.tasto(DEL), tasto(DEL))

    finti.U = vero
    if sorgente is None:
        os.environ.pop("ZF_PROVA_RILASCIO", None)
    else:
        os.environ["ZF_PROVA_RILASCIO"] = sorgente
    esiti.chiudi()


if __name__ == "__main__":
    main()
