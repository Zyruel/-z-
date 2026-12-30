# 223 · Prove di [z]f: la fermata guarda anche rilascio, menu e Copia →; i gesti a messaggi in un posto solo
Stato: pronto · Dopo: 222 · In parallelo con: — · Esecuzione: Sonnet, sforzo alto · Ramo: dev-zf, in `-z-\.claude\worktrees\z-f`

## Obiettivo
Dopo un passo di preparazione fallito nessun gesto che cambia i file parte fuori dalla cartella di prova, e
`confronto-prova.py` non rifà per conto suo gesti e cattura.

## Perché
Voci «la fermata delle suite a messaggi guarda solo i tasti» (219) e «`confronto-prova.py` rifà per conto suo i gesti»
(216) di `da-sistemare.md`.

## Da leggere
Le due voci; `controlla_gesto` in `prove/finti.py`; `ProvaMsg` in `prove/confronto-prova.py`; `/prova` §4 e §8.

## Da fare
1. `controlla_gesto` copre il rilascio finto, le voci di menu che eliminano o rinominano e la cartella di arrivo di
   Copia →. Prima il caso che fallisce.
2. Gesti a messaggi e cattura in un modulo con DLL sue (`ctypes.WinDLL`), usato da `confronto-prova.py` e
   `finestra-prova.py`; `premuti` controlla che i modificatori restino premuti. `finestra-prova.py` è uguale in [z]t:
   il ramo `dev-zt` lo prende unendo, e il resoconto lo dice.

## Fuori dal compito
Le due fermate «senza causa trovata» e le voci «se ricapita». Niente codice di `app/` o `core/`: se serve, si scrive.

## Fatto quando
I casi nuovi falliscono senza la correzione e passano; ogni script che importa ciò che è cambiato lanciato una volta,
le suite intere una volta sola alla fine; voci tolte.
