# 119 · Motore: le chiavi della barra laterale solo per un'app che la compila
Stato: in corso · Dopo: 118 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-core, in `-z-\.claude\worktrees\core`

## Obiettivo
`impostazioni.txt` ha `barra_laterale` e `barra_laterale_larghezza` solo se l'app compila la barra
laterale del motore (`core/sidebar.cpp`).

## Perché
Issue 25 (D-026). `settingsText` (`core/settings.cpp`) scrive sempre le due chiavi e
`settingsApply` le legge, perché `UI.sidebar` sta in `UiState` per tutte: un'app senza barra
laterale ha nel file due righe che l'utente può cambiare senza effetto. Dopo il 118 (stesso file).

## Da leggere
`core/settings.cpp` (righe delle chiavi: `settingsText`, `settingsApply`, e il commento di testa che
le elenca), `core/sidebar.cpp` (intestazione). `sidebar.cpp` precede `settings.cpp` in `z-f.cpp`,
`z-t.cpp` e `prove/motore-minimo.cpp` (controllato).

## Da fare
1. `#define ZF_SIDEBAR` in testa a `core/sidebar.cpp`; le due righe di `settingsText` e i due rami
   di `settingsApply` sotto `#ifdef ZF_SIDEBAR`; il commento di testa dice che sono condizionali.
   Una riga rimasta da prima arriva a `appSettingsApply` come ogni chiave sconosciuta: controllare
   che quelli di [z]f e [z]t la saltino.
2. L'ordine sbagliato dà un errore di compilazione: `settings.cpp` definisce un marcatore, e
   `sidebar.cpp` ha `#error` se lo trova già definito.
3. Se `prove/motore-minimo.cpp` non compila senza `sidebar.cpp` (altro codice del motore la usa:
   cercare `sidebar` fuori da `core/sidebar.cpp`), si dice nel resoconto e si prova con un secondo
   file minimo.

## Fuori dal compito
Le altre chiavi che un'app può non usare (`carattere`, `animazioni`): una proposta a parte, se serve.

## Da chiedere a Zyruel
La forma: `#define` messo da `sidebar.cpp` (scelta qui: l'app non deve fare niente) o uno
nell'`id.h` dell'app.

## Fatto quando
- `build.bat motore`: MSVC e zig senza avvisi.
- [z]f e [z]t scrivono lo stesso `impostazioni.txt` di prima (confronto del file); un programma
  senza barra laterale lo scrive senza le due chiavi.
