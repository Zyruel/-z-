# [z]t — novità

Cosa cambia in ogni versione di [z]t, il task manager della suite [z], dalla più recente. Ogni
versione è divisa in tre parti, come quelle di [z]f: **Novità**, **Ottimizzazioni** e
**Correzioni**; una parte senza voci si toglie. I dettagli tecnici sono in
[`ARCHITETTURA.md`](ARCHITETTURA.md).

## 0.1.0 (in corso)

### Novità

- **L'elenco dei processi:** nome con l'icona dell'exe, PID, CPU, Memoria (il working set privato)
  e I/O (letture e scritture al secondo), aggiornati ogni secondo; la CPU compare dopo un quarto
  di secondo. Uno zero si lascia vuoto. Ridotto a icona, [z]t non legge niente.
- **Ordine fermo:** ordinato per CPU (o per un'altra colonna, con un clic sull'intestazione), con
  il mouse sull'elenco o per qualche secondo dopo una freccia le righe restano al loro posto; un
  processo nuovo va in fondo, uno finito resta in grigio fino al riordino.
- **Digitare filtra** per nome e PID, come in [z]f; Esc toglie il filtro.
- **Una finestra sola:** aprire [z]t con [z]t già aperto porta davanti quella che c'è.
- **Tooltip** sul titolo di una colonna (per cosa ordina, il verso di adesso e quello del clic) e
  sul campo del filtro (come si filtra e come si toglie il filtro).
- **Barra di scorrimento:** un clic sulla traccia porta lì il cursore e lo prende, così si
  continua a trascinare senza rilasciare.
- **F12** a ogni apertura e chiusura fa ripartire da zero i tempi peggiori, anche quelli della
  lettura dei processi.
