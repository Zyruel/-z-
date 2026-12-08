# 044 · Riquadri, fase 6: profili, schede riaperte e crash con i riquadri
Stato: pronto · Dopo: 043 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto

## Obiettivo
Profili, schede riaperte all'avvio, riavvio dopo un aggiornamento e dopo un crash ricreano
l'albero dei riquadri con le misure, e per ogni riquadro schede, cartelle e anteprima.

## Perché
Ultima fase di "Riquadri affiancati" (`docs/DESIGN.md` §10, "Profili e schede salvate", Deciso il
4/12): è la configurazione completa decisa per i profili il 3/12.

## Da leggere
- `docs/DESIGN.md` §10, "Riquadri affiancati" e "Tutte le finestre in un solo processo";
  §7 "Profili".
- `docs/ARCHITETTURA.md`, "Schede" (riapertura, profili), "File di [z]f e impostazioni".
- `src/tabs.cpp` (`tabsSerialize`, `tabsRestore`), `src/profiles.cpp`.

## Da fare
1. Il formato: righe dell'albero e dei riquadri in `schede.txt` e `profili.txt`, leggibili a mano;
   i file di prima (senza riquadri) si leggono come un riquadro solo.
2. Salvataggio e ripristino per profili, `riapri_schede`, `riavvio-<pid>.txt`, crash.
3. Prove: salvare e riaprire un profilo con 3 riquadri; file vecchi; finestra più piccola di
   quella salvata (misura minima).

## Fuori dal compito
Nuove opzioni dei profili.

## Fatto quando
- Un profilo con 3 riquadri si riapre uguale; i file di prima funzionano; zero avvisi.
- DESIGN §7 "Profili" e ARCHITETTURA aggiornati.
