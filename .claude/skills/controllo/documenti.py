"""Storia e voci lunghe in docs/DESIGN.md e docs/ARCHITETTURA.md, per /controllo.

I due documenti dicono com'è [z]f, non come ci si è arrivati: la storia sta in git e in
NOVITA.md, data e motivo delle regole di DESIGN in locale/scelte-design.md (docs/README.md).
Scritta e basta, la regola non bastava: ARCHITETTURA è raddoppiata in tre rilasci. Questo
script trova la parte meccanica; il resto ("prima…" che racconta il codice vecchio, il
confronto con la build di prima) lo giudica chi controlla, sulle righe segnate come indizio.

Uso (dalla radice del repository):
  python .claude/skills/controllo/documenti.py            righe cambiate rispetto a HEAD
  python .claude/skills/controllo/documenti.py origin/main righe cambiate rispetto a un ref
  python .claude/skills/controllo/documenti.py tutto       i due file interi
Legge e basta: non cambia nessun file.
"""
import re
import subprocess
import sys

FILES = ('docs/DESIGN.md', 'docs/ARCHITETTURA.md')

# Oltre questa soglia una voce o un paragrafo si segnala (scelta di Zyruel; misurata sui file
# appena asciugati, è il 95° percentile delle voci di DESIGN e l'86° di ARCHITETTURA).
MAX_WORDS = 100

MONTHS = 'gennaio|febbraio|marzo|aprile|maggio|giugno|luglio|agosto|settembre|ottobre|novembre|dicembre'
# Una data seguita da un'ora è un esempio di testo dell'interfaccia ("25/11/2026 14:18").
# Anche senza anno ("2/12"), ma non le frazioni: "1/2", "1/4" e "1/8" sono scale.
DATE = re.compile(r'\b\d{1,2}/\d{1,2}/20\d\d\b(?! \d{1,2}:\d\d)|\b20\d\d-\d\d-\d\d\b|\b(?:%s) 20\d\d\b'
                  r'|(?<![\d/.,])(?!1/[248]\b)(?:[12]?\d|3[01])/(?:1[0-2]|0?[1-9])(?![\d/])' % MONTHS, re.I)
PROMPT = re.compile(r'\bprompt \d{3}\b', re.I)
# Chi ha scelto e da dove viene la scelta: in DESIGN tutto è già deciso (ci entra solo con un sì).
ORIGIN = re.compile(r'\bZyruel\b|\bClaude\b|\bproposto da\b|idee\.md|\bissue #\d+', re.I)
# "Provato" come esito (maiuscolo o in corsivo); "non provato", "riprovato" non sono storia.
TRIED = re.compile(r'\*[Pp]rovat[oi]\*|(?<![\w*])Provat[oi]\b')
# Una data dentro una misura è il quando della misura: si tiene.
MEASURE = re.compile(r'isurat|\d[\d.,–-]*\s?(?:ms|µs|s|KB|MB|GB|%)(?!\w)')
# Indizi da guardare a mano, solo sulle righe cambiate: troppo comuni per essere regole.
# "prima di…" è l'ordine nel codice, e "→" senza numeri un percorso nei menu: non contano.
HINT = re.compile(r"\bprima (?:si|era|erano|c'era|c'erano|veniva|faceva|usava|serviva|bastava|non)\b"
                  r'|\bora invece\b|\bnon più\b|\bda quando\b|build di prima|\b(?:era|erano) \d'
                  r'|\d\s?(?:ms|µs|KB|MB|GB|%)?\s?→\s?\d', re.I)


def git(*args):
    return subprocess.run(('git',) + args, capture_output=True, text=True, encoding='utf-8',
                          check=True).stdout


def added_lines(base, fn):
    """Numeri delle righe del file di oggi aggiunte o cambiate rispetto a base."""
    out = set()
    for m in re.finditer(r'^@@ -\S+ \+(\d+)(?:,(\d+))? @@', git('diff', '-U0', base, '--', fn), re.M):
        start, count = int(m.group(1)), int(m.group(2) or 1)
        out.update(range(start, start + count))
    return out


def blocks(lines):
    """Voci di elenco e paragrafi: (prima riga, ultima riga, testo). Niente titoli, tabelle, codice."""
    out = []
    cur = None
    code = False

    def close():
        nonlocal cur
        if cur:
            out.append(tuple(cur))
        cur = None

    for i, line in enumerate(lines, 1):
        if line.startswith('```'):
            close()
            code = not code
            continue
        if code or not line.strip() or line.lstrip().startswith(('#', '|', '>')):
            close()
            continue
        m = re.match(r'^\s*(?:[-*]|\d+\.)\s+(.*)', line)
        if m:
            close()
            cur = [i, i, m.group(1)]
        elif cur:
            cur[1] = i
            cur[2] += ' ' + line.strip()
        else:
            cur = [i, i, line.strip()]
    close()
    return out


def check(fn, changed):
    lines = open(fn, encoding='utf-8').read().split('\n')
    design = fn.endswith('DESIGN.md')
    found = []
    hints = []
    long_blocks = []
    for first, last, text in blocks(lines):
        span = range(first, last + 1)
        touched = changed is None or any(n in changed for n in span)
        if not touched:
            continue
        words = len(text.split())
        if words > MAX_WORDS:
            long_blocks.append((words, first))
        in_measure = bool(MEASURE.search(text))
        for n in span:
            if changed is not None and n not in changed:
                continue
            line = lines[n - 1]
            for m in DATE.finditer(line):
                if design:
                    found.append((n, 'data', m.group(0)))
                elif not in_measure:
                    found.append((n, 'data fuori da una misura', m.group(0)))
            for m in PROMPT.finditer(line):
                found.append((n, 'numero di prompt', m.group(0)))
            if design:
                for m in ORIGIN.finditer(line):
                    found.append((n, 'provenienza della scelta', m.group(0)))
            else:
                for m in TRIED.finditer(line):
                    found.append((n, '"Provato"', m.group(0)))
                if changed is not None and HINT.search(line):
                    hints.append((n, line.strip()))
    return found, hints, long_blocks


def main():
    # La console di Windows non è UTF-8: "→" e "—" la farebbero fermare.
    sys.stdout.reconfigure(encoding='utf-8')
    arg =sys.argv[1] if len(sys.argv) > 1 else 'HEAD'
    everything = arg == 'tutto'
    total = 0
    for fn in FILES:
        changed = None if everything else added_lines(arg, fn)
        if changed is not None and not changed:
            print('%s: nessuna riga cambiata rispetto a %s' % (fn, arg))
            continue
        found, hints, long_blocks = check(fn, changed)
        scope = 'tutto il file' if everything else '%d righe cambiate rispetto a %s' % (len(changed), arg)
        print('== %s (%s)' % (fn, scope))
        for n, what, text in found:
            print('  %s:%d — %s: "%s"' % (fn, n, what, text))
        long_blocks.sort(reverse=True)
        shown = long_blocks[:10] if everything else long_blocks
        for words, n in shown:
            print('  %s:%d — voce di %d parole (soglia %d)' % (fn, n, words, MAX_WORDS))
        if everything and len(long_blocks) > len(shown):
            print('  … e altre %d voci oltre %d parole' % (len(long_blocks) - len(shown), MAX_WORDS))
        if hints:
            print('  da guardare ("prima…" sul codice vecchio, confronto con la build di prima):')
            for n, line in hints:
                print('    %s:%d  %s' % (fn, n, line[:150]))
        if not found and not long_blocks and not hints:
            print('  niente')
        total += len(found) + len(long_blocks)
    print('Segnalazioni: %d' % total)


if __name__ == '__main__':
    main()
