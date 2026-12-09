# 050 · Rilascio 1.0.0-beta.13: osservatori con più riquadri
Stato: pronto · Dopo: 049 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Con più riquadri, nessun riquadro rilegge per niente o aspetta gli aggiornamenti di un altro, e la
cartella aperta si segue anche dopo la rinomina della cartella sopra.

## Perché
Revisione e `/controllo cambiati` del rilascio 1.0.0-beta.13 (9/12/2026, punti 2, 3, 11, 18, più
due righe di pulizia). Zyruel ha scelto: tutto prima di pubblicare.

## Da leggere
ARCHITETTURA "Osservatore" e "Riquadri"; DESIGN §7 "Riquadri" ("Osservatore perso");
`src/watch.cpp` (`watchThread`, `startWatch`, `watchRetry`, `onDirChanged`).

## Da fare
1. `watchRetry` (`watch.cpp:432`): uscire subito con Questo PC (`path.empty()`) o dentro uno zip
   (`zipLen`), le cartelle che `startWatch` non osserva apposta; oggi ogni attivazione del riquadro
   le rilegge tutte.
2. Timer 3 (e 17 dell'anteprima, `watch.cpp:392`) condivisi tra i riquadri: `onDirChanged` non
   deve far ripartire il conto per i riquadri già in attesa (una scadenza sola, o `SetTimer` solo
   se nessun altro riquadro aspetta). Scenario: modifiche a giro in due riquadri, A aspetta ~2×
   `WATCH_BATCH`.
3. `watchThread`, ramo `hit` (`watch.cpp:238-240`): `real` si calcola una volta all'avvio. Prima
   provare se NTFS lascia rinominare la cartella sopra mentre l'osservatore tiene aperte cartella e
   superiore; se sì, ricalcolare `real` con `finalPathOf(c->parent)` alla notifica. Scenario:
   `C:\Progetti\foto` aperta, si rinomina `Progetti` in `Lavori`, poi `foto` in `foto2`.
4. `netThread` (`sidebar.cpp:1345`): l'attesa di 5000 ms in `theme.h` (per esempio
   `ui::NET_WATCH_WAIT`) e un'attesa totale per tutti i riquadri, non 5 s per riquadro in fila.
5. Pulizia: spazio dopo `=` in `preview.cpp:2838`; commento di `shellMenusClose`
   (`shell.cpp:471-476`): le richieste rimaste si scartano, e non ce ne sono perché `closeDeferred`
   aspetta `shellMenuBusy`.

## Fatto quando
Punti 1–3 provati con due riquadri (Questo PC a sinistra e clic ripetuti: nessuna rilettura nel
registro; modifiche a giro; rinomina della cartella sopra); zero avvisi MSVC; `/controllo` sui file
toccati; commit su `dev`.
