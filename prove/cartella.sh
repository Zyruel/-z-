#!/usr/bin/env bash
# [z]f — cartella di prova con file finti, sempre nello stesso posto, per le prove a schermo.
# Uso (da Bash, nella cartella del progetto):
#   bash prove/cartella.sh <nome> [numero di file-NN.txt, predefinito 40] [--apri [--misura L A]]
#   bash prove/cartella.sh --via <nome>
# Stampa il percorso Windows (quello da dare a prove\dev.bat). Con --apri avvia anche la finestra
# di prova su quella cartella e stampa il suo PID (serve per chiuderla: mai per nome). Con --misura
# la finestra si porta a L × A pixel veri, in (40, 40), come prove\sposta.ps1: serve per i riquadri,
# che a misura minima sono stretti.
# Perché: nella 1.0.0-beta.11 ogni sessione di prove rifaceva la cartella a mano (in almeno 7
# sessioni), e il `rm -rf "$S/…"` per rifarla l'ha fermato 4 volte la guardia zw, giustamente: un
# percorso costruito da una variabile vuota cancella l'albero sbagliato. Qui la radice è fissa,
# %LOCALAPPDATA%\Temp\z-f-prova, e il nome si controlla prima di svuotare.
# Dentro: file-01…file-NN.txt, nota.txt, dati.json, pagina.xml, leggimi.md, grande.bin (200 KB),
# le cartelle lavoro\sotto, foto, documenti, archivio.zip (lavoro e nota.txt), collegamento.lnk
# (a nota.txt), nascosto.txt e "cartella nascosta" con l'attributo nascosto. I casi particolari
# (anteprima, griglia, formattata) restano negli script *-prova.py.
set -euo pipefail

radice="$(cygpath -u "$LOCALAPPDATA")/Temp/z-f-prova"
progetto="$(cd "$(dirname "$0")/.." && pwd)"

if [ "${1:-}" = "--via" ]; then
    nome="${2:-}"
else
    nome="${1:-}"
fi
if ! [[ "$nome" =~ ^[a-z0-9][a-z0-9-]*$ ]]; then
    echo "nome non valido: \"$nome\" (solo lettere minuscole, cifre e trattini)" >&2
    exit 1
fi
dir="$radice/$nome"

if [ "$1" = "--via" ]; then
    rm -rf -- "$dir"
    echo "tolta $(cygpath -w "$dir")"
    exit 0
fi

numero=40
apri=0
larg=""
alt=""
resto=("${@:2}")
i=0
while [ "$i" -lt "${#resto[@]}" ]; do
    a="${resto[$i]}"
    case "$a" in
        --apri) apri=1 ;;
        --misura)
            larg="${resto[$((i + 1))]:-}"
            alt="${resto[$((i + 2))]:-}"
            [[ "$larg" =~ ^[1-9][0-9]*$ && "$alt" =~ ^[1-9][0-9]*$ ]] || { echo "--misura vuole larghezza e altezza in pixel: --misura 2300 1250" >&2; exit 1; }
            i=$((i + 2)) ;;
        *[!0-9]*|'') echo "argomento non valido: $a" >&2; exit 1 ;;
        *) numero="$a" ;;
    esac
    i=$((i + 1))
done
if [ -n "$larg" ] && [ "$apri" = 0 ]; then
    echo "--misura serve con --apri" >&2
    exit 1
fi

# Rifatta da capo: una cartella lasciata da una prova di prima cambierebbe l'esito.
rm -rf -- "$dir"
mkdir -p "$dir/lavoro/sotto" "$dir/foto" "$dir/documenti" "$dir/cartella nascosta"
cd "$dir"
for i in $(seq -w 1 "$numero"); do echo "prova $i" > "file-$i.txt"; done
echo "nota di prova" > nota.txt
echo "a" > lavoro/a.txt
echo "b" > lavoro/sotto/b.txt
cp nota.txt foto/
for i in 1 2 3; do echo "documento $i" > "documenti/doc$i.txt"; done
printf '{\n  "nome": "prova",\n  "voci": [1, 2, 3],\n  "dentro": { "a": true, "b": null }\n}\n' > dati.json
printf '<?xml version="1.0" encoding="utf-8"?>\n<radice>\n  <voce id="1">uno</voce>\n  <voce id="2">due</voce>\n</radice>\n' > pagina.xml
printf '# Titolo\n\nUn paragrafo con **grassetto** e `codice`.\n\n- uno\n- due\n' > leggimi.md
head -c 200000 /dev/urandom > grande.bin
echo "nascosto" > nascosto.txt
w="$(cygpath -w "$dir")"
attrib +h "$w\\nascosto.txt" > /dev/null
attrib +h "$w\\cartella nascosta" > /dev/null
powershell -NoProfile -Command "\$ErrorActionPreference='Stop'; Set-Location -LiteralPath '$w'; Compress-Archive -Path lavoro,nota.txt -DestinationPath archivio.zip -Force; \$l=(New-Object -ComObject WScript.Shell).CreateShortcut('$w\\collegamento.lnk'); \$l.TargetPath='$w\\nota.txt'; \$l.Save()"
echo "$w"

if [ "$apri" = 1 ]; then
    pids() { tasklist //FI "IMAGENAME eq z-f-dev.exe" //FO CSV //NH | cut -d'"' -f4 | grep -E '^[0-9]+$' || true; }
    prima="$(pids)"
    cd "$progetto"
    cmd //c ".\\prove\\dev.bat $w"
    # La finestra nuova è il PID che prima non c'era; z-f-dev parte in meno di un secondo.
    for _ in $(seq 1 20); do
        nuovo="$(comm -13 <(echo "$prima" | sort) <(pids | sort) | head -1)"
        if [ -n "$nuovo" ]; then
            echo "PID $nuovo"
            if [ -n "$larg" ]; then
                # La finestra può non esserci ancora quando compare il PID: sposta.ps1 si riprova
                for _ in $(seq 1 20); do
                    powershell -NoProfile -File prove/sposta.ps1 "$nuovo" 40 40 "$larg" "$alt" > /dev/null 2>&1 && exit 0
                    sleep 0.25
                done
                echo "la finestra del PID $nuovo non si è portata a ${larg} x ${alt}" >&2
                exit 1
            fi
            exit 0
        fi
        sleep 0.25
    done
    echo "nessuna finestra nuova di z-f-dev dopo 5 s" >&2
    exit 1
fi
