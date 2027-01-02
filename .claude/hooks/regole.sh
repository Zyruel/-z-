#!/usr/bin/env bash
# Hook PreToolUse di Claude Code per Bash, PowerShell e due strumenti del controllo dello schermo
# (request_access, open_application; .claude/settings.json): ferma prima che
# partano i comandi che infrangono le regole di CLAUDE.md (finestre chiuse per nome, registro,
# git, modifiche ai file con Python in linea, nomi per lo schermo). Uscita 2 = comando bloccato, e il motivo
# arriva a Claude su stderr. Le regole sono scritte lì; qui solo il controllo, perché a memoria
# venivano dimenticate (finestre chiuse per nome: 20 volte nelle sessioni della 1.0.0-beta.4).
# Prova: bash .claude/hooks/regole.sh --prova

if [ "$1" = "--prova" ]; then
    # comando atteso (0 passa, 2 bloccato) e comando, come arriva nel JSON
    ok=0; ko=0
    while IFS='|' read -r atteso c; do
        printf '{"tool_input":{"command":"%s","description":"x"}}' "$c" | bash "$0" 2>/dev/null
        r=$?
        if [ "$r" = "$atteso" ]; then ok=$((ok+1)); else ko=$((ko+1)); echo "SBAGLIATO ($r invece di $atteso): $c"; fi
    done <<'CASI'
2|taskkill //IM z-f-dev.exe
2|taskkill /F /IM \"z-f.exe\"
2|sleep 1; taskkill //im z-f-dev.exe >/dev/null
2|Stop-Process -Name z-f-dev -Force
2|Get-Process z-f-dev -ErrorAction SilentlyContinue | Stop-Process -Confirm:$false
2|Get-Process z-f | ForEach-Object { $_.CloseMainWindow() }
2|reg add HKCU\\Software\\Classes\\Folder /f
2|Set-ItemProperty -Path HKCU:\\Software\\x -Name a -Value 1
2|git commit --no-verify -m x
2|git push --no-verify origin dev
2|git push origin main
2|git push origin dev:main
2|cd x && git push -u origin main
2|git push --force origin dev
2|git push -f origin dev
0|taskkill //PID 1234
0|taskkill //F //PID 1234 && tasklist //FI \"IMAGENAME eq z-f-dev.exe\"
0|Stop-Process -Id 1234
0|Get-Process z-f, z-f-dev | Select-Object Id, StartTime
0|tasklist //FI \"IMAGENAME eq z-f.exe\"
2|reg add HKCU\\Software\\z-t-prova\\..\\Microsoft\\x /f
2|reg add \"HKCU\\Software\\z-t-prova\\a ..\\..\\Microsoft\" /f
2|reg add HKCU\\Software\\z-t-prova /f; reg add HKCU\\Software\\x /f
2|reg copy HKCU\\Software\\z-t-prova\\a HKLM\\Software\\a /s /f
2|reg add HKEY_CURRENT_USER\\Software\\z-t-prova\\a /f
2|New-Item -Path Registry::HKEY_CURRENT_USER\\Software\\z-t-prova\\a
2|reg add HKCU\\Software\\z-t-prova2 /f
2|Remove-Item -Path \"HKCU:\\Software\\z-t-prova*\" -Recurse
2|Remove-Item -Path HKCU:Software\\z-t-prova -Recurse
2|reg import prova.reg
0|reg query HKCU\\Software\\Classes\\Folder
0|Get-ItemProperty HKCU:\\Software\\x
0|reg add HKCU\\Software\\z-t-prova\\Run /v uno /d \"C:\\\\x\\\\uno.exe\" /f
0|reg add \"HKCU\\Software\\z-t-prova\\App di avvio\" /f\nreg delete HKCU\\Software\\z-t-prova /f
0|Remove-Item -Path \"HKCU:\\Software\\z-t-prova\" -Recurse
0|New-Item -Path 'HKCU:\\Software\\z-t-prova\\a' -Force | Out-Null; Set-ItemProperty -Path 'HKCU:\\Software\\z-t-prova\\a' -Name x -Value 1
0|git push origin dev
0|git push -u origin dev
0|git push -u origin dev-core
0|git -C .claude/worktrees/z-f push origin dev-zf
2|git -C .claude/worktrees/core push origin dev-core:main
0|git push origin v1.0.0-beta.4
0|git push --force-with-lease origin dev
0|git push --follow-tags origin dev
0|git fetch origin main
0|git merge --ff-only origin/main
0|git commit -q -F - <<'EOF'\nMai --no-verify ne' push su main\nEOF
0|grep -n \"taskkill /IM\" CLAUDE.md
0|cmd //c '.\\build.bat z-f dev'
2|cmd //c 'start \"\" /wait build\\z-f-dev.exe'
2|cmd /c start \"\" build\\z-f-dev.exe
2|cd build && cmd.exe //c \"start \\\"\\\" x.exe\"
0|cmd //c 'prove\\avvio.bat 1'
0|cmd //c start /wait build\\x.exe
0|powershell -Command Start-Process -Wait build\\z-f-dev.exe
0|grep -n 'start \"\"' CLAUDE.md
2|cd app/z-f && python - <<'EOF'\np='tooltip.cpp'\ns=open(p,encoding='utf-8').read()\nopen(p,'w',encoding='utf-8',newline='').write(s)\nEOF
2|python3 -c \"open('core/nuovo','w').write('x')\"
2|python3 -c \"open('app\\\\z-f\\\\nuovo', mode='a').write('x')\"
0|python3 -c \"print(open('core/theme.h').read()[:50])\"
2|python -I -X utf8 -c \"import pathlib; pathlib.Path('NOVITA.md').write_text('x')\"
2|python3 -c \"s=open('app/z-f/app.cpp').read(); open('app/z-f/app.cpp', mode=\\\"w\\\").write(s)\"
0|python -I -X utf8 -c \"print(open('NOVITA.md',encoding='utf-8').read()[:100])\"
0|python - <<'EOF'\nimport json\nopen('dati.json','w').write('{}')\nEOF
0|python -I prove/rotella.py 1234 2
0|python -I -X utf8 prove/formattata-prova.py
2|python -I -X utf8 prove/zt-blocco-prova.py --caso gesto
2|cd x && C:/Python314/python.exe -I -X utf8 C:/x/prove/motore-prove.py
2|for c in uno due; do python -I -X utf8 prove/blocco-prova.py --caso \"$c\" 2>&1 | tail -4; done
2|cmd //c '.\\build.bat z-t dev' && python -I -X utf8 prove\\zt-colonne-prova.py
2|python -I -X utf8 prove/prova-nuova.py
2|python -I -X utf8 prove/a-parte.py prove/zt-avvio-prova.py; python -I -X utf8 prove/zt-avvio-prova.py
2|build/z-t-dev.exe --scala=1 &
2|Start-Process build\\processo-prova.exe -ArgumentList ignora
0|python -I -X utf8 prove/a-parte.py prove/zt-blocco-prova.py --caso gesto
0|python -I -X utf8 C:/x/prove/a-parte.py --lascia build/z-t-dev.exe
0|PC_LIBERO=1 python -I -X utf8 prove/zt-blocco-prova.py --caso riga
0|$env:PC_LIBERO='1'; python -I -X utf8 prove/zt-blocco-prova.py
0|python -I -X utf8 prove/finestra-prova.py 1234 foto x.png
0|cat prove/zt-blocco-prova.py | head; git add prove/zt-blocco-prova.py
0|tasklist //FI \"IMAGENAME eq z-t-dev.exe\"
0|ls -la build/z-t-dev.exe
0|git diff dev -- prove/zt-blocco-prova.py prove/zt-colonne-prova.py
0|$P -I -X utf8 C:/x/prove/a-parte.py prove/zt-blocco-prova.py --caso x
0|wc -l prove/gesti.py prove\\zt-avvio-prova.py
2|py prove/zt-blocco-prova.py
2|git diff -- prove/a.py prove/b.py; python prove/zt-blocco-prova.py
2|bash -c \"cd x\npython -I prove/zt-blocco-prova.py\"
2|\"C:\\Python314\\python.exe\" -I prove\\zt-blocco-prova.py
2|sed -i 's/a/b/' docs/prompt/README.md
2|cd docs && sed -E -i \"s/a/b/\" prompt/120-x.md
2|sed --in-place 's/a/b/' NOVITA.md
0|sed -n 10,20p docs/prompt/README.md
0|sed -i 's/a/b/' build/x.txt
0|grep -n x a.md | sed 's/a/b/'
0|git push origin dev\ngit commit -F x
0|git push origin dev\r\ngit commit -q -F x
0|git push origin dev\ngit log main
0|git commit -m \"uno\ndue\"\ngit push origin dev\ngit commit -F x
0|git commit -F - <<'EOF'\nl'ordine\nEOF\ngit push origin dev\ngit commit -F x
0|# l'ordine\ngit push origin dev\ngit commit -F x
2|git commit -F - <<'EOF'\nl'ordine\nEOF\ngit push origin main
2|echo x\ngit push origin main
2|cd x\r\ngit push origin main\r\necho x
2|git push origin dev \\\n main
2|git push origin dev \\\n--force
2|git push origin dev `\n--force
2|git push origin dev `\r\n main
2|git push origin dev -f\necho ok
2|git push origin dev -f; echo ok
2|git push -o \"uno\ndue\" origin main
0|sed -i 's/a/b/' build/x.txt\ncat NOVITA.md
2|sed -i 's/a/b/\ns/c/d/' NOVITA.md
2|sed -i 's/a/b/' \\\n NOVITA.md
0|taskkill //PID 1234\necho /IM z-f.exe
2|taskkill //F \\\n //IM z-f.exe
2|Get-Process z-f | ForEach-Object {\n $_.CloseMainWindow()\n }
0|git -C locale push
0|git -C locale push origin main
0|git -C ./locale push -u origin main
0|git -C C:/x/locale/ push origin main
0|git -C \"C:\\x\\locale\" push origin main
0|cd x && git -C ..\\..\\locale push origin main
0|git -C locale push origin main\ngit push origin dev
2|git -C mylocale push origin main
2|git -C locale-copia push origin main
2|git -C locale/.. push origin main
2|git -C x/locale/y push origin main
2|git -C .claude/worktrees/core push origin main
2|git -c locale push origin main
2|git -C locale push --force origin main
2|git -C locale push -f origin dev
2|git -C locale push origin main -f
2|git -C locale push --force-with-lease origin main
2|git -C locale push origin +main
2|git -C locale push origin :main
2|git -C locale push --delete origin main
2|git -C locale push --mirror origin main
2|git -C locale push --no-verify origin main
2|git -C locale push origin main && git push origin main
2|git -C locale push origin main\ngit push origin main
2|git push origin main; git -C locale push
CASI
    # Controllo dello schermo: JSON intero (atteso|strumento|input)
    while IFS='|' read -r atteso t i; do
        printf '{"session_id":"x","cwd":"C:\\\\x\\\\[z]f","tool_name":"%s","tool_input":%s}' "$t" "$i" | bash "$0" 2>/dev/null
        r=$?
        if [ "$r" = "$atteso" ]; then ok=$((ok+1)); else ko=$((ko+1)); echo "SBAGLIATO ($r invece di $atteso): $t $i"; fi
    done <<'CASI'
2|mcp__computer-use__request_access|{"apps":["z-f-dev"],"reason":"prova"}
2|mcp__computer-use__request_access|{"apps":["[z]f - C:\\Users\\utente"],"reason":"prova"}
2|mcp__computer-use__request_access|{"apps":["File Explorer","Z-f-dev"],"reason":"prova"}
2|mcp__computer-use__open_application|{"app":"z-f-dev.exe"}
2|mcp__computer-use__open_application|{"app":"Z-f-dev"}
0|mcp__computer-use__request_access|{"apps":["z-f-dev.exe","File Explorer"],"reason":"z-f-dev e [z]f"}
0|mcp__computer-use__request_access|{"apps":["C:\\Users\\utente\\[z]f\\build\\z-f-dev.exe"],"reason":"prova"}
0|mcp__computer-use__request_access|{"apps":["dialoghi-prova.exe"],"reason":"z-f-dev"}
0|mcp__computer-use__open_application|{"app":"Rundll32"}
CASI
    echo "prove: $ok giuste, $ko sbagliate"
    [ "$ko" = 0 ]; exit
fi

in=$(cat)
shopt -s nocasematch

blocca() {
    printf 'Bloccato da .claude/hooks/regole.sh: %s\n' "$1" >&2
    [ -n "$cmd" ] && printf '(Se il testo bloccato era solo una stringa, in un grep o in un messaggio, riformulalo.)\n' >&2
    exit 2
}

# Controllo dello schermo (/prova, sezione 4): i nomi che lo strumento non riconosce e la finestra
# di prova in più. Sbagliati anche nelle sessioni che non caricano /prova (1.0.0-beta.6).
tool=$(printf '%s' "$in" | sed -nE 's/.*"tool_name"[[:space:]]*:[[:space:]]*"([^"]*)".*/\1/p')
zf='(z-f|\[z\]f)'
case $tool in
mcp__computer-use__request_access)
    apps=$(printf '%s' "$in" | sed -nE 's/.*"apps"[[:space:]]*:[[:space:]]*\[(("([^"\\]|\\.)*"[[:space:],]*)*)\].*/\1/p')
    while read -r a; do
        a=${a#\"}; a=${a%\"}
        [[ $a =~ $zf && ! $a =~ \.exe$ ]] && blocca "\"$a\" non è un nome che lo strumento riconosce. Per la finestra di prova si chiede [\"z-f-dev.exe\", \"File Explorer\"] dopo averla avviata con prove\\dev.bat (/prova, sezione 4)."
    done < <(printf '%s' "$apps" | grep -oE '"([^"\\]|\\.)*"')
    exit 0 ;;
mcp__computer-use__open_application)
    app=$(printf '%s' "$in" | sed -nE 's/.*"app"[[:space:]]*:[[:space:]]*"(([^"\\]|\\.)*)".*/\1/p')
    [[ $app =~ $zf ]] && blocca "open_application su [z]f avvia un'altra finestra di prova. Per portare davanti z-f-dev si clicca la sua barra del titolo; se davanti c'è il desktop serve \"File Explorer\" in request_access (/prova, sezione 4)."
    exit 0 ;;
esac

# Solo il comando, ancora con gli escape del JSON (\" e \\): il resto del JSON contiene percorsi
# della sessione che hanno "z-f" nel nome
cmd=$(printf '%s' "$in" | sed -nE 's/.*"command"[[:space:]]*:[[:space:]]*"(([^"\\]|\\.)*)".*/\1/p')
[ -z "$cmd" ] && exit 0

Q="\"'"                              # virgolette doppie e semplici
A="(^|[;&|({${Q}\\]|\\\\n)[[:space:]]*" # inizio di un comando: riga, separatore, virgolette
S="[[:space:]${Q}\\]"                # spazi e virgolette (anche con l'escape del JSON)
N='[^;&|]*'                          # resto dello stesso comando

# «Stesso comando»: nel JSON un a capo è la coppia \n, che N passava (git push origin dev e, sulla
# riga dopo, git commit -F x: fermato come push forzato). In uno gli a capo che separano due comandi
# diventano ";". Restano quelli tra virgolette e le continuazioni (\ o apice rovesciato in fondo
# alla riga); con le virgolette spaiate restano tutti i successivi, cioè si ferma di più. Gli
# apostrofi nei commenti (#) e nel corpo di un heredoc non contano come virgolette.
uno=$(printf '%s' "$cmd" | awk '
BEGIN { A = sprintf("%c", 39) }
{
    n = length($0); out = riga = q = ""; esc = nota = corpo = attesi = letti = 0; prima = " "
    for (i = 1; i <= n; i++) {
        t = c = substr($0, i, 1)
        if (t == "\\" && i < n) {           # coppia del JSON: c è il carattere vero
            c = substr($0, ++i, 1); t = t c
            if (c == "n") c = "\n"; else if (c == "r") c = "\r"; else if (c == "t") c = "\t"
        }
        if (c == "\r") { out = out t; continue }
        if (c == "\n") {
            if (corpo) {                    # riga di un heredoc: finisce con il suo delimitatore
                if (tab[letti]) sub(/^\t+/, "", riga)
                if (riga == fine[letti] && ++letti == attesi) corpo = 0
                out = out ";"
            } else if (q != "" || esc) out = out t
            else { out = out ";"; corpo = (letti < attesi) }
            riga = ""; nota = esc = 0; prima = c
            continue
        }
        out = out t; riga = riga c
        if (corpo || nota) continue
        if (esc == 1) { esc = 0; prima = c; continue }
        esc = 0
        if (q == A) { if (c == A) q = "" }
        else if (q == "\"") { if (c == "\\" || c == "`") esc = 1; else if (c == q) q = "" }
        else if (c == "\\") esc = 1
        else if (c == "`") esc = 2          # conta solo se subito dopo si va a capo
        else if (c == "\"" || c == A) q = c
        else if (c == "#" && prima ~ /[ \t\n;&|(]/) nota = 1
        else if (c == "<" && prima != "<" && substr($0, i + 1, 1) == "<") {
            s = substr($0, i + 2)
            if (match(s, /^-?[ \t]*(\\"|\047|\\\\)?[A-Za-z_][A-Za-z0-9_.-]*/)) {
                w = substr(s, 1, RLENGTH); tab[attesi] = (w ~ /^-/)
                sub(/^-?[ \t]*(\\"|\047|\\\\)?/, "", w); fine[attesi++] = w
            }
        }
        prima = c
    }
    printf "%s", out
}')
[ -z "$uno" ] && uno=$cmd
chk() { [[ ${3-$uno} =~ $1 ]] && blocca "$2"; }

# Prove che aprono finestre: sul desktop a parte (prove/a-parte.py), perché lì non prendono il fuoco a Zyruel. Il
# 01/01/2027 processo-prova.exe gliel'ha preso per ore, e un messaggio a una sessione non è bastato a fermarla. Passano
# gli script che non aprono finestre; uno nuovo si ferma finché non è scritto qui. PC_LIBERO=1: solo se Zyruel ha detto
# che ha lasciato il PC, per i casi con il mouse vero.
if [[ ! $uno =~ PC_LIBERO ]]; then
    m="apre finestre di prova sullo schermo di Zyruel. Si lancia con: python -I -X utf8 prove/a-parte.py prove/<script>.py … (stessi argomenti e stesso codice d'uscita; anche per un .exe). Se a-parte.py manca in questa copia: git merge dev. Solo se Zyruel ha detto che ha lasciato il PC, e per i casi con il mouse vero: PC_LIBERO=1 davanti (/prova, sezione 3)."
    # Davanti a python non c'è un altro pezzo di nome: il .py in fondo a un file non è un lancio
    P="(^|[^.a-z0-9_-]|[\\][nrt])(python3?|py)([.]exe)?[\\]*[${Q}]?([[:space:]]+(-[a-z]+|utf8))*[[:space:]]+[\\]*[${Q}]?([^[:space:]${Q};&|]*[/\\])?prove[/\\]+([a-z0-9_-]+)[.]py"
    resto=$uno
    while [[ $resto =~ $P ]]; do
        case ${BASH_REMATCH[7],,} in
            a-parte|finestra-prova|gesti|rotella|riferimento|build-ambiente|scadute|handle-tipi|formattata-tokenizer) ;;
            aggiornamenti-prova|anteprima-prova|colonne-prova|confronto-azioni-prova|confronto-contenuto-coppie) ;;
            confronto-filtro-prova|confronto-ordine-prova|correzioni-messaggi-prova|formattata-prova|griglia-prova|riquadri-prova) ;;
            *) blocca "$m" ;;
        esac
        resto=${resto#*"${BASH_REMATCH[0]}"}
    done
    chk "(^|[;&|(])[[:space:]]*(start-process[[:space:]]+)?[\\]*[${Q}]?([^[:space:]${Q};&|]*[/\\])?(z-t-dev|processo-prova)[.]exe" "$m"
fi

# Finestre chiuse per nome: chiuderebbero anche quelle di Zyruel (z-f.exe) o le finestre di prova
# di un'altra sessione (z-f-dev.exe). Si chiude per PID.
m="chiude per nome le finestre di [z]f. Si chiude per PID: taskkill //PID <pid> (Bash) o Stop-Process -Id <pid> (CLAUDE.md, \"Compilare e provare\")."
chk "${A}taskkill${N}[/-]+im${S}+z-f" "$m"
chk "${A}stop-process${N}-(process)?name${S}+z-f" "$m"
# Questa legge il comando intero: la pipe e il suo blocco { } continuano sulle righe dopo.
chk "${A}get-process${N}z-f[^;]*[|][^;]*(stop-process|[.]kill|closemainwindow)" "$m" "$cmd"
chk "${A}(pkill|killall)${N}z-f" "$m"
chk "${A}wmic${N}z-f${N}(terminate|delete)" "$m"

# "cmd … start "" programma": le virgolette vuote del titolo si perdono (Git Bash e PowerShell 5.1 le
# rovinano), cmd prende \\ o il primo argomento per il programma e la shell mostra a Zyruel, sul suo
# schermo, «Impossibile trovare '\\'». Successo più volte (/prova: «successo più volte, l'ultima nel
# 099», e il 18/12/2026) nonostante la nota scritta nella skill: ora lo ferma l'hook. Si lancia con
# prove\avvio.bat o prove\dev.bat, o con Start-Process da PowerShell.
E='[\\]*"[\\]*"'                      # due virgolette di fila, con gli escape del JSON (anche annidati)
chk "${A}cmd([.]exe)?${N}${S}start[[:space:]]+(${E}|'')" \
    "usa cmd … start \"\": le virgolette vuote del titolo si perdono, cmd legge \\\\ come programma e la shell mostra «Impossibile trovare '\\\\'» sullo schermo di Zyruel. Per avviare la finestra di prova: prove\\dev.bat, prove\\avvio.bat, oppure Start-Process da PowerShell (/prova, sezioni 2 e 3)."

# Registro: l'interruttore "[z]f al posto di Explorer" lo usa Zyruel, non Claude. Eccezione (D-025):
# le chiavi finte delle prove di [z]t (--avvio-prova=<chiave>) sotto HKCU\Software\z-t-prova. Passa
# solo un comando in cui ogni chiave, scritta HKCU\ o HKCU:\, sta lì sotto senza risalire con "..";
# HKEY_CURRENT_USER e Registry:: non passano, per avere una sola forma da controllare. Legge il comando
# intero (cmd, non uno): un percorso tra parentesi può stare sulla riga dopo.
if [[ $cmd =~ ${A}reg([.]exe)?[[:space:]]+(add|delete|import|copy|restore|load|unload)([[:space:]]|$) \
   || $cmd =~ ${A}(set|new|remove|rename|clear)-item(property)?${N}(hk(cu|lm|cr|u|cc)|registry::) ]]; then
    m="scrive nel registro di Windows. Non si scrive nel registro al posto di Zyruel (CLAUDE.md, \"Compilare e provare\"): glielo si chiede. Unica eccezione (D-025): le chiavi di prova di [z]t, scritte HKCU\\Software\\z-t-prova\\… o HKCU:\\Software\\z-t-prova\\…, senza \"..\" e senza altre chiavi nello stesso comando."
    # Gli escape del JSON tolti in ordine: prima le coppie \\ (un backslash vero), poi \n e \"
    t=$(printf '%s' "$cmd" | sed -E 's/\\\\/\x01/g; s/\\[nt]/ /g; s/\\"/"/g; s/\x01/\\/g')
    [[ $t =~ [\\/][.][.]|[.][.][\\/] ]] && blocca "$m"
    P='^hkcu:?\\software\\z-t-prova(\\|$)'
    n=0
    while read -r k; do
        [ -z "$k" ] && continue
        k=${k#[^[:alpha:]]}
        n=$((n+1))
        [[ $k =~ $P && ! $k =~ [.][.] && ! $k =~ [*?] ]] || blocca "$m"
    done < <(printf '%s' "$t" | grep -oiE "(^|[^[:alnum:]_])(registry::)?(hk(cu|lm|cr|u|cc)|hkey_[a-z_]+)[^[:space:]\"';|&()\`]*")
    [ "$n" = 0 ] && blocca "$m"
fi

# Git: main si aggiorna solo con la pull request di /rilascio; i controlli del pre-push non si
# scavalcano; niente push forzati. Il messaggio di un commit (dopo -m "…" o in un heredoc <<) non
# conta.
G="${A}git[[:space:]]+(-C${S}+[^[:space:]]+[[:space:]]+)?"
chk "${G}(commit|push|merge|rebase|cherry-pick|am)[[:space:]]([^;&|<${Q}]*[[:space:]])?--no-verify" \
    "usa --no-verify. I controlli di .githooks non si scavalcano: si corregge il commit (CLAUDE.md, \"Repository\")."

# Il push di main è permesso solo in locale (repository privato, ramo main), quando il comando è
# "git -C <…locale> push" senza forzature né cancellazioni. In senza_locale quei "git -C … push" sono
# tolti; un altro push nello stesso comando resta. Qui le maiuscole contano: -c non è -C.
L="git[[:space:]]+-C[[:space:]]+([\\]*[${Q}])?([^[:space:]${Q};&|]*[/\\])?locale[/\\]*([\\]*[${Q}])?[[:space:]]+push(${N})"
FZ="([[:space:]${Q}\\]|\\\\n)(--force|--mirror|--delete|--prune|[+:]|-[a-z]*[fd][a-z]*([^a-z-]|$))"
shopt -u nocasematch
senza_locale=; resto=$uno
while [[ $resto =~ $L ]]; do
    tutto=${BASH_REMATCH[0]}; coda=${BASH_REMATCH[4]}
    senza_locale+=${resto%%"$tutto"*}; resto=${resto#*"$tutto"}
    if [[ $coda =~ $FZ ]]; then senza_locale+=$tutto; else senza_locale+=" $coda"; fi
done
senza_locale+=$resto
shopt -s nocasematch

# Prima di main e di --force può esserci ancora \n: la riga continuata senza spazio all'inizio.
chk "${G}push${N}([[:space:]:+${Q}\\]|\\\\n)main([[:space:]${Q}\\;&|]|$)" \
    "pusha su main. main si aggiorna solo con la pull request di /rilascio, che lancia Zyruel (CLAUDE.md, \"Repository\")." \
    "$senza_locale"
chk "${G}push${N}([[:space:]]|\\\\n)(--force|-[a-z]*f[a-z]*)([[:space:]${Q}\\;&|=]|$)" \
    "forza il push. Su origin non si riscrive la storia: chiedilo a Zyruel."

# Sorgenti e documenti modificati con Python in linea (python -c, python - <<): la regola di Edit
# scritta in CLAUDE.md non è bastata (34 script così in una sessione della 1.0.0-beta.7, con i
# backslash dei .md rovinati). Servono tre cose insieme: codice in linea, un file aperto in
# scrittura, un file del codice (core/, app/) o un .md.
PY="${A}(python3?|py)([.]exe)?([[:space:]]${N})?[[:space:]](-c|-)([[:space:]]|$)"
W="(open[(][^)]*,[[:space:]]*(mode[[:space:]]*=[[:space:]]*)?[\\]*[${Q}][wa]|write_(text|bytes)[(])"
F="([.](cpp|h|hlsl|md)([^[:alnum:]]|$)|(core|app)[/\\])"
[[ $uno =~ $PY && $cmd =~ $W && $cmd =~ $F ]] && blocca "modifica sorgenti o documenti con uno script Python in linea. Le modifiche ai file si fanno con lo strumento Edit (CLAUDE.md, \"Convenzioni del codice\"). Per un cambio meccanico uguale su molti file: uno script in un file dello scratchpad, con un assert per ogni sostituzione."

# Documenti modificati con sed -i: nella 1.0.0-beta.15 20 volte su file tracciati, 11 sulla tabella
# della coda (docs/prompt/README.md). Nei .md i backslash dei percorsi si rovinano: si usa Edit.
chk "${A}sed[[:space:]]([^;&|]*[[:space:]])?(-[a-z]*i|--in-place)${N}[.]md([^[:alnum:]]|$)" \
    "modifica un .md con sed -i. I documenti si modificano con lo strumento Edit (CLAUDE.md, \"Provare\": i backslash dei percorsi)."

exit 0
