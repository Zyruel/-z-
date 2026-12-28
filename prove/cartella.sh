#!/usr/bin/env bash
# [z]f — cartella di prova con file finti, sempre nello stesso posto, per le prove a schermo.
# Uso (da Bash, nella cartella del progetto):
#   bash prove/cartella.sh <nome> [numero di file-NN.txt, predefinito 40] [--fissa] [--apri [--davanti] [--scala N] [--misura L A]]
#   bash prove/cartella.sh --via <nome>
#   bash prove/cartella.sh <nome> --vuota
# Con --vuota la cartella è solo vuota: la destinazione di una copia. Con la cartella di prova piena
# le voci uguali (file-01…, nota.txt) fanno comparire la finestra di Windows "Sostituisci o ignora",
# che blocca la finestra che copia: una copia lunga si prova su una destinazione vuota.
# La finestra di --apri parte in fondo, senza prendere il fuoco (ZF_DIETRO); per lo strumento dello schermo, che la
# deve vedere davanti, --davanti.
# Con --apri --scala N la finestra si apre a quella scala (prove\dev.bat --scala=N, anche col PC a 96 DPI). Con --misura
# sta in (40, 40): se il mouse vero è lì sopra, per le foto di riferimento si sposta con prove\sposta.ps1.
# Con --fissa la cartella è sempre uguale a se stessa, anche rifatta: la stessa data di creazione, modifica e
# accesso a ogni voce, e grande.bin con byte fissi (non casuali). Serve alle foto di riferimento (prove/riferimento.py,
# prompt 136): una foto è uguale solo se lo è ciò che mostra.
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
davanti=0
fissa=0
vuota=0
scala=""
larg=""
alt=""
resto=("${@:2}")
i=0
while [ "$i" -lt "${#resto[@]}" ]; do
    a="${resto[$i]}"
    case "$a" in
        --apri) apri=1 ;;
        --davanti) davanti=1 ;;
        --fissa) fissa=1 ;;
        --vuota) vuota=1 ;;
        --scala)
            scala="${resto[$((i + 1))]:-}"
            [[ "$scala" =~ ^[1-3]([.,][0-9]+)?$ ]] || { echo "--scala vuole un numero da 1 a 3: --scala 1.75" >&2; exit 1; }
            i=$((i + 1)) ;;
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
if [ -n "$scala" ] && [ "$apri" = 0 ]; then
    echo "--scala serve con --apri" >&2
    exit 1
fi
if [ -n "$larg" ] && [ "$apri" = 0 ]; then
    echo "--misura serve con --apri" >&2
    exit 1
fi
if [ "$davanti" = 1 ] && [ "$apri" = 0 ]; then
    echo "--davanti serve con --apri" >&2
    exit 1
fi
if [ "$vuota" = 1 ] && { [ "$apri" = 1 ] || [ -n "$scala" ] || [ -n "$larg" ]; }; then
    echo "--vuota non si combina con --apri, --scala e --misura (la cartella resta vuota, senza finestra)" >&2
    exit 1
fi

# Rifatta da capo: una cartella lasciata da una prova di prima cambierebbe l'esito.
rm -rf -- "$dir"
if [ "$vuota" = 1 ]; then
    mkdir -p "$dir"
    cygpath -w "$dir"
    exit 0
fi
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
if [ "$fissa" = 1 ]; then
    head -c 200000 /dev/zero | tr '\0' 'g' > grande.bin # byte fissi, non casuali: la foto di riferimento mostra anche l'anteprima
else
    head -c 200000 /dev/urandom > grande.bin
fi
echo "nascosto" > nascosto.txt
w="$(cygpath -w "$dir")"
attrib +h "$w\\nascosto.txt" > /dev/null
attrib +h "$w\\cartella nascosta" > /dev/null
# --fissa: la stessa data di creazione, modifica e accesso a tutto (cartella compresa), prima e dopo lo zip e il
# collegamento: `touch` non cambia la data di creazione, che una colonna di Dettagli può mostrare
fissa_date="Get-ChildItem -LiteralPath '$w' -Recurse -Force | ForEach-Object { \$_.CreationTime=\$d; \$_.LastWriteTime=\$d; \$_.LastAccessTime=\$d }"
# la cartella stessa a parte, e alla fine: PowerShell ci sta dentro (Set-Location) e finché ci sta non si cambia
fissa_radice="Set-Location -LiteralPath \$env:TEMP; \$r=Get-Item -LiteralPath '$w'; \$r.CreationTime=\$d; \$r.LastWriteTime=\$d; \$r.LastAccessTime=\$d"
cd "$progetto" # anche Bash sta nella cartella (cd "$dir" sopra): Windows non lascia cambiare la data di una cartella in uso
fissa_pre=""
fissa_post=""
if [ "$fissa" = 1 ]; then
    fissa_pre="\$d=[datetime]'2026-01-01 12:00:00'; $fissa_date; "
    fissa_post="; $fissa_date; $fissa_radice"
fi
powershell -NoProfile -Command "\$ErrorActionPreference='Stop'; Set-Location -LiteralPath '$w'; ${fissa_pre}Compress-Archive -Path lavoro,nota.txt -DestinationPath archivio.zip -Force; \$l=(New-Object -ComObject WScript.Shell).CreateShortcut('$w\\collegamento.lnk'); \$l.TargetPath='$w\\nota.txt'; \$l.Save()${fissa_post}"
echo "$w"

if [ "$apri" = 1 ]; then
    pids() { tasklist //FI "IMAGENAME eq z-f-dev.exe" //FO CSV //NH | cut -d'"' -f4 | grep -E '^[0-9]+$' || true; }
    prima="$(pids)"
    [ "$davanti" = 1 ] || export ZF_DIETRO=1
    [ "$davanti" = 1 ] || echo "finestra in fondo, per i messaggi (ZF_DIETRO); per lo strumento dello schermo o i tasti veri: --davanti"
    cmd //c ".\\prove\\dev.bat ${scala:+--scala=$scala }$w"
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
