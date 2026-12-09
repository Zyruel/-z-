# 052 · Rilascio 1.0.0-beta.13: le impostazioni della finestra nel profilo
Stato: pronto · Dopo: 051 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Un profilo e `schede.txt` riaprono ogni finestra con la sua barra laterale (aperta, larghezza,
Preferiti e Unità aperti) e la vista delle cartelle nell'anteprima, come dice DESIGN §10.

## Perché
`/controllo cambiati` del rilascio 1.0.0-beta.13 (9/12/2026, punto 14): DESIGN §10 "Impostazioni
con più finestre" dice che queste impostazioni sono della finestra "e vanno nel suo profilo", ma
profili e `schede.txt` salvano solo l'anteprima (`panePrevText`). Oggi la barra di ogni finestra
riaperta segue `impostazioni.txt`, cioè l'ultima finestra che ha salvato. Zyruel ha scelto di
salvarle nel profilo, prima di pubblicare.

## Da leggere
DESIGN §10 "Impostazioni con più finestre" e §7 "Profili"; ARCHITETTURA "Profili" e "Finestre
riaperte"; `settingsText` e `panePrevText`/`panePrevApply` (`settings.cpp`); `tabsSerialize`,
`layoutParse` (`tabs.cpp`); `panesRestore` (`panes.cpp`); `profiles.cpp`.

## Da fare
1. Le chiavi `barra_laterale`, `barra_laterale_larghezza`, `preferiti_aperti`, `unita_aperte`,
   `anteprima_vista` nel blocco della finestra, come le quattro dell'anteprima: scritte da
   `tabsSerialize`, lette in `SavedLayout`, applicate alla finestra riaperta.
2. Compatibilità: un profilo o `schede.txt` senza queste chiavi (versione di prima) usa
   `impostazioni.txt` come oggi.
3. Il commento di `settingsText` (`settings.cpp:342-346`) senza il futuro e senza "prompt 037".
4. DESIGN §10 e §7 "Profili", ARCHITETTURA "Profili" aggiornati; voce in `NOVITA.md`
   (Ottimizzazioni o Correzioni, dentro la 1.0.0-beta.13).

## Fatto quando
Due finestre, una con la barra nascosta e l'anteprima in elenco, salvate in un profilo: riaperto il
profilo (e dopo un riavvio, da `schede.txt`) ognuna torna com'era; un profilo della beta.12 si
apre senza errori; zero avvisi MSVC; `/controllo` sui file toccati; commit su `dev`.
