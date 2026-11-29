# Prompt

> La coda del lavoro pronto da lanciare: un file per prompt, una sessione per prompt. Si legge per scegliere la prossima sessione (`/zw:next`). Chi lancia un prompt lo mette "in corso"; chi lo chiude toglie il file (resta in git) e la sua riga da questa tabella (`/zw:close`).

## La coda

| Prompt | Stato | Dopo | In parallelo con |
| --- | --- | --- | --- |
| [008 · Anteprima, Markdown e tastiera: piccole correzioni](008-anteprima-piccole-correzioni.md) | pronto | — | — |
| [009 · Barra laterale e voci di rete: piccole correzioni](009-rete-piccole-correzioni.md) | pronto | — | — |
| [010 · Misure mancanti e tema all'avvio](010-misure-tema.md) | pronto | — | — |

Il prossimo passo si sceglie con Zyruel da `docs/idee.md` e diventa un prompt qui.

## Il modello

Un prompt contiene solo ciò che è specifico del compito. Lingua, formato delle domande e chiusura li porta la base; come si compila, si prova e si aggiornano i documenti lo dicono `CLAUDE.md` e le skill di [z]f.

```text
# NNN · Titolo
Stato: bozza | pronto | in corso · Dopo: NNN · In parallelo con: NNN

## Obiettivo
Una frase: cosa è vero a fine sessione che oggi non lo è.

## Perché
Da dove nasce (idea, voce da sistemare, decisione, bilancio) e cosa sblocca.

## Da leggere
Solo i file o le sezioni che servono (di DESIGN.md e ARCHITETTURA.md, la parte dell'area).

## Da fare
Passi numerati, solo quelli che non si ricavano dalle skill.

## Fuori dal compito
Cosa non si tocca, cosa si propone senza farlo.

## Da chiedere a Zyruel
Le scelte che spettano a Zyruel, se si conoscono già.

## Fatto quando
Criteri verificabili.
```

Regole: un prompt è una sessione; se non ci sta, diventa due prompt con la loro dipendenza. Soglia indicativa: circa 40 righe. Il file si chiama `NNN-nome.md`, con un numero mai usato (anche nella storia di git). Due prompt girano insieme solo se uno elenca l'altro in "In parallelo con".
