#!/usr/bin/env bash
# [z]f — dati di prova della rete, senza un server: percorsi di rete di Windows e preferiti finti.
# Uso (da Bash, nella cartella del progetto):
#   bash prove/rete-prova.sh crea     li mette (e la cartella di prova "rete", prove/cartella.sh)
#   bash prove/rete-prova.sh togli    li toglie e rimette i preferiti di prima di z-f-dev
#   bash prove/rete-prova.sh mostra   dice cosa c'è
# Percorsi di rete (in %APPDATA%\Microsoft\Windows\Network Shortcuts: valgono per tutto l'account,
# quindi si vedono anche in Explorer e nelle finestre vere di [z]f di Zyruel; solo per il tempo della
# prova, e si tolgono appena finita):
#   zz-prova-locale   verso la cartella di prova su C: (un percorso con lettera)
#   zz-prova-unc      verso la stessa cartella da \\localhost\C$ (una condivisione che risponde)
#   zz-prova-spento   verso \\192.0.2.1\prova (indirizzo di documentazione: non risponde mai)
# Preferiti in %APPDATA%\z-f-dev\preferiti.txt, aggiunti in fondo a quelli che ci sono:
#   \\192.0.2.1\prova (il glifo arriva dopo circa 40 s), Q:\prova (lettera che non c'è),
#   \\127.0.0.1\nonesiste (codice 67 in pochi ms), la cartella di prova da \\localhost\C$ e
#   nota.txt da lì come preferito-file.
# Con le finestre di z-f-dev chiuse: una finestra aperta riscrive preferiti.txt coi suoi.
# Perché: nei prompt 009 e 010 questi dati si sono creati e tolti a mano tre volte.
set -euo pipefail

progetto="$(cd "$(dirname "$0")/.." && pwd)"
cd "$progetto"
azione="${1:-}"
posti="$(cygpath -u "$APPDATA")/Microsoft/Windows/Network Shortcuts"
dati="$(cygpath -u "$APPDATA")/z-f-dev"
nomi=(zz-prova-locale zz-prova-unc zz-prova-spento)

aperte() { tasklist //FI "IMAGENAME eq z-f-dev.exe" //FO CSV //NH | cut -d'"' -f4 | grep -E '^[0-9]+$' | tr '\n' ' ' || true; }
chiuse() {
    local p
    p="$(aperte)"
    [ -z "$p" ] || { echo "finestre di z-f-dev aperte (PID $p): chiudile per PID, poi riprova" >&2; exit 1; }
}

# Un percorso di rete di Windows: una cartella in sola lettura con target.lnk e il desktop.ini che
# la fa trattare come collegamento (CLSID delle cartelle-collegamento)
posto() {
    local nome="$1" verso="$2" w
    w="$(cygpath -w "$posti/$nome")"
    mkdir -p "$posti/$nome"
    printf '[.ShellClassInfo]\r\nCLSID2={0AFACED1-E828-11D1-9187-B532F1E9575D}\r\nFlags=2\r\n' > "$posti/$nome/desktop.ini"
    powershell -NoProfile -Command "\$ErrorActionPreference='Stop'; \$l=(New-Object -ComObject WScript.Shell).CreateShortcut('$w\\target.lnk'); \$l.TargetPath='$verso'; \$l.Save()"
    attrib +h +s "$w\\desktop.ini" > /dev/null
    attrib +r "$w" > /dev/null
}

case "$azione" in
    crea)
        chiuse
        for n in "${nomi[@]}"; do
            [ ! -e "$posti/$n" ] || { echo "c'è già $n: prima bash prove/rete-prova.sh togli" >&2; exit 1; }
        done
        bash prove/dati-dev.sh salva rete-prova > /dev/null # prima di tutto: se non si può, non resta niente
        # A metà strada (un percorso che non si crea) si toglie quello che c'è già
        trap '[ $? = 0 ] || { echo "crea non finito: tolgo quello che ha messo" >&2; bash prove/rete-prova.sh togli; }' EXIT
        w="$(bash prove/cartella.sh rete | tail -1)"
        unc="\\\\localhost\\${w:0:1}\$${w:2}" # la condivisione amministrativa della sua unità
        posto zz-prova-locale "$w"
        posto zz-prova-unc "$unc"
        posto zz-prova-spento '\\192.0.2.1\prova'
        {
            printf '\\\\192.0.2.1\\prova\r\n'
            printf 'Q:\\prova\r\n'
            printf '\\\\127.0.0.1\\nonesiste\r\n'
            printf '%s\r\n' "$unc"
            printf '%s\t\tfile\r\n' "$unc\\nota.txt"
        } >> "$dati/preferiti.txt"
        echo "cartella di prova: $w"
        echo "percorsi di rete: ${nomi[*]}"
        echo "preferiti aggiunti in $(cygpath -w "$dati/preferiti.txt") (5 righe); per togliere tutto: bash prove/rete-prova.sh togli"
        ;;
    togli)
        chiuse
        for n in "${nomi[@]}"; do
            if [ -e "$posti/$n" ]; then
                attrib -r "$(cygpath -w "$posti/$n")" > /dev/null
                attrib -h -s "$(cygpath -w "$posti/$n/desktop.ini")" > /dev/null 2>&1 || true
                rm -rf -- "$posti/$n"
                echo "tolto $n"
            fi
        done
        copia="$(cygpath -u "$LOCALAPPDATA")/Temp/z-f-prova/dati-rete-prova"
        if [ -d "$copia" ]; then
            bash prove/dati-dev.sh rimetti rete-prova
            # rimetti lascia i file che prima non c'erano: senza preferiti.txt prima, si toglie quello della prova
            [ -e "$copia/preferiti.txt" ] || rm -f -- "$dati/preferiti.txt"
            rm -rf -- "$copia"
        fi
        bash prove/cartella.sh --via rete > /dev/null
        ;;
    mostra)
        for n in "${nomi[@]}"; do
            if [ -e "$posti/$n" ]; then
                echo "$n -> $(powershell -NoProfile -Command "(New-Object -ComObject WScript.Shell).CreateShortcut('$(cygpath -w "$posti/$n")\\target.lnk').TargetPath" | tr -d '\r')"
            fi
        done
        grep -nE '192\.0\.2\.1|^Q:|127\.0\.0\.1|localhost' "$dati/preferiti.txt" 2>/dev/null | tr -d '\r' || echo "nessun preferito di prova"
        ;;
    *)
        echo "uso: bash prove/rete-prova.sh crea|togli|mostra" >&2
        exit 1
        ;;
esac
