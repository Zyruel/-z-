#!/usr/bin/env bash
# [z]f — salva e rimette i file di z-f-dev (%APPDATA%\z-f-dev) intorno a una prova.
# Uso (da Bash):
#   bash prove/dati-dev.sh salva [nome]      copia i file in %LOCALAPPDATA%\Temp\z-f-prova\dati-<nome>
#   bash prove/dati-dev.sh rimetti [nome]    li rimette (con le finestre di prova chiuse)
#   bash prove/dati-dev.sh mostra [nome]     dice cosa è cambiato dalla copia
# Il nome predefinito è "prima". Solo i dati della build di prova: quelli di Zyruel
# (%APPDATA%\z-f) non si toccano mai.
# Perché: nella 1.0.0-beta.11 profili, impostazioni e preferiti di prova si salvavano e si
# rimettevano a mano a ogni prova (4 volte nella sola sessione del rilascio), con una copia nello
# scratchpad dal nome diverso ogni volta.
set -euo pipefail

azione="${1:-}"
nome="${2:-prima}"
if ! [[ "$nome" =~ ^[a-z0-9][a-z0-9-]*$ ]]; then
    echo "nome non valido: \"$nome\"" >&2
    exit 1
fi
dati="$(cygpath -u "$APPDATA")/z-f-dev"
copia="$(cygpath -u "$LOCALAPPDATA")/Temp/z-f-prova/dati-$nome"

aperte() { tasklist //FI "IMAGENAME eq z-f-dev.exe" //FO CSV //NH | cut -d'"' -f4 | grep -E '^[0-9]+$' || true; }

case "$azione" in
    salva)
        [ -d "$dati" ] || { echo "non c'è $(cygpath -w "$dati"): z-f-dev non è mai partita" >&2; exit 1; }
        mkdir -p "$copia"
        rm -f -- "$copia"/*
        cp -p -- "$dati"/*.txt "$copia"/
        echo "salvati in $(cygpath -w "$copia"): $(cd "$copia" && ls | tr '\n' ' ')"
        ;;
    rimetti)
        [ -d "$copia" ] || { echo "nessuna copia \"$nome\": prima bash prove/dati-dev.sh salva $nome" >&2; exit 1; }
        # Una finestra aperta riscrive i suoi file alla chiusura e annullerebbe il ripristino.
        p="$(aperte | tr '\n' ' ')"
        [ -z "$p" ] || { echo "finestre di z-f-dev aperte (PID $p): chiudile per PID, poi rimetti" >&2; exit 1; }
        cp -p -- "$copia"/*.txt "$dati"/
        echo "rimessi: $(cd "$copia" && ls | tr '\n' ' ')"
        for f in "$dati"/*; do
            [ -e "$copia/$(basename "$f")" ] || echo "in più rispetto alla copia (lasciato): $(basename "$f")"
        done
        ;;
    mostra)
        [ -d "$copia" ] || { echo "nessuna copia \"$nome\"" >&2; exit 1; }
        diff -r "$copia" "$dati" || true
        ;;
    *)
        echo "uso: bash prove/dati-dev.sh salva|rimetti|mostra [nome]" >&2
        exit 1
        ;;
esac
