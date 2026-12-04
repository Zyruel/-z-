# Prompt

> La coda del lavoro pronto da lanciare: un file per prompt, una sessione per prompt. Si legge per scegliere la prossima sessione (`/zw:next`). Chi lancia un prompt lo mette "in corso"; chi lo chiude toglie il file (resta in git) e la sua riga da questa tabella (`/zw:close`).

## La coda

| Prompt | Stato | Dopo | In parallelo con |
| --- | --- | --- | --- |
| [034 · Processo unico, fase 3: cartelle da fuori, aggiornamento e riavvio in un processo](034-processo-unico-da-fuori.md) | pronto | — | — |
| [035 · Processo unico, fase 4: dopo un crash si riaprono tutte le finestre](035-processo-unico-crash.md) | pronto | 034 | — |
| [036 · Processo unico, fase 5: un device Direct3D per tutte le finestre](036-processo-unico-device-comune.md) | pronto | 035 | — |
| [037 · Profili con la configurazione completa: tutte le finestre](037-profili-configurazione-completa.md) | pronto | 036 | — |
| [039 · Riquadri, fase 1: App eredita da ListPane, la navigazione nella lista](039-riquadri-listpane.md) | pronto | 037 | — |
| [040 · Riquadri, fase 2: la struttura del riquadro, con un riquadro solo](040-riquadri-struttura.md) | pronto | 039 | — |
| [041 · Riquadri, fase 3: dividere, disegnare e attivare i riquadri](041-riquadri-dividere.md) | pronto | 040 | — |
| [042 · Riquadri, fase 4: osservatore, icone e miniature di tutti i riquadri; memoria](042-riquadri-sfondo.md) | pronto | 041 | — |
| [043 · Riquadri, fase 5: trascinamento tra riquadri e scheda trascinata che divide](043-riquadri-trascinamento.md) | pronto | 042 | — |
| [044 · Riquadri, fase 6: profili, schede riaperte e crash con i riquadri](044-riquadri-profili.md) | pronto | 043 | — |
| [031 · I preferiti come launcher dall'area di notifica: design e piano](031-launcher-tray-design.md) | pronto | 030 | — |

Il prossimo passo si sceglie con Zyruel da `docs/idee.md` e diventa un prompt qui.

## Il modello

Un prompt contiene solo ciò che è specifico del compito. Lingua, formato delle domande e chiusura li porta la base; come si compila, si prova e si aggiornano i documenti lo dicono `CLAUDE.md` e le skill di [z]f.

```text
# NNN · Titolo
Stato: bozza | pronto | in corso · Dopo: NNN · In parallelo con: NNN

## Obiettivo
Una frase: cosa è vero a fine sessione che oggi non lo è.

## Perché
Da dove nasce (idea, voce da sistemare, decisione, revisione del ciclo) e cosa sblocca.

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

- **Correzioni:** un prompt di correzioni tiene una sola area di codice (anteprima, barra laterale, tastiera…) o al massimo circa 6 voci; di più diventano più prompt. Nella 1.0.0-beta.10 i prompt 008 (14 voci) e 009 (11) hanno fatto 118 dei 200 giri del ciclo oltre i 400k token di contesto, le funzioni divise in prompt sono rimaste sotto i 431k.
- **Lavoro in sospeso:** una sessione che finisce con modifiche non committate (sue, o di
  un'altra lasciate lì) aggiunge alla tabella una riga "in sospeso: cosa, file, cosa manca" (una
  prova, lo sguardo di Zyruel, il commit); il commit che le prende toglie la riga (`/zw:close`).
  Nella 1.0.0-beta.11 sei correzioni sono rimaste non committate e non provate per 13 ore, tre
  sessioni sono partite sopra, e Zyruel: "non so più dove siamo arrivati".
- **In parallelo solo su file diversi:** due prompt che toccano gli stessi file, documenti compresi (`NOVITA.md`, `ARCHITETTURA.md`, questa tabella), stanno uno "Dopo" l'altro e il secondo parte dopo il commit del primo. Nella 1.0.0-beta.10 le sessioni dei prompt 008 e 010 si sono fermate ad aspettare il lavoro non committato di un'altra.
