# Documenti di [z]f

> Indice dei documenti: a cosa serve ogni file e quando si legge. Si aggiorna quando un file nasce, cambia nome o sparisce.

| File | A cosa serve | Quando si legge | Come si aggiorna |
| --- | --- | --- | --- |
| [CLAUDE.md](../CLAUDE.md) | Regole: i principi, come si compila e si prova, le convenzioni del codice | A ogni sessione (lo carica Claude Code) | Solo con un sì di Zyruel |
| [DESIGN.md](DESIGN.md) | Regole dell'interfaccia, vincolanti: componenti, colori, misure, tempi, testi. Prima la regola, poi le eccezioni; niente date, prompt né chi ha scelto | Prima di cominciare una funzione | Quando nasce un elemento davvero nuovo, con un sì di Zyruel; data e motivo della scelta in `locale/scelte-design.md` |
| [ARCHITETTURA.md](ARCHITETTURA.md) | Com'è fatto, per area: come funziona, perché così, "Misurato:", la tabella dei moduli. Niente storia (date, prompt, "Provato", "prima…") né comportamento visibile; di una misura solo l'ultima | Prima di toccare un'area | Nello stesso commit del codice |
| `locale/decisioni.md` (privato) | Le scelte sul modo di lavorare, con data, stato e motivo; le opzioni non scelte in `locale/idee.md`; data e motivo delle regole di DESIGN in `locale/scelte-design.md`. Sono in un repository privato di Zyruel, clonato in `locale/`: non sono in questo repository | Prima di proporre qualcosa che le tocca | Si aggiunge, non si riscrive; commit e push nel repository di `locale/` |
| [z-t/DESIGN.md](z-t/DESIGN.md) | Regole dell'interfaccia di [z]t, il task manager della suite: solo ciò che è suo, le regole generali sono in `DESIGN.md`; ciò che non è deciso è segnato *Proposta* | Prima di una fase di [z]t | Come `DESIGN.md`; data e motivo in `locale/scelte-design.md`, sezione "[z]t" |
| [z-t/ARCHITETTURA.md](z-t/ARCHITETTURA.md) | Com'è fatto [z]t: per ora cosa si legge di Windows con le misure (`prove\processi-prova.cpp`) e cosa chiede al motore | Prima di toccare [z]t o il motore | Come `ARCHITETTURA.md` |
| [da-sistemare.md](da-sistemare.md) | Aperti, in due parti: "Da decidere" (scelte minori di Zyruel) e "Da correggere" | Quando si tocca quel codice; "Da decidere" a fine della sessione che aggiunge una voce | Appena viene fuori qualcosa; la voce fatta si toglie, quella decisa passa in "Da correggere" |
| [prove/da-verificare.md](../prove/da-verificare.md) | Aperti: le prove a mano che restano, per sezione | Dopo una funzione, prima di un rilascio | Appena viene fuori qualcosa; la prova fatta si toglie |
| [prove/solo-zyruel.md](../prove/solo-zyruel.md) | Aperti: le prove a mano che Claude non può fare (175%, tasto tenuto col mouse premuto, rete, hardware, altre app, giudizi), marcate `(Zyruel)` o `(lavoro)`, per sezione | Quando Zyruel è al PC con tempo per provare; prima di un rilascio | Appena viene fuori qualcosa che Claude non può provare; la prova fatta si toglie |
| [idee.md](idee.md) | Idee non ancora decise, con cosa servirebbe e cosa le frena rispetto ai principi | Per scegliere il prossimo passo | Appena viene in mente; quando diventa lavoro diventa un prompt |
| [prompt/](prompt/README.md) | La coda del lavoro pronto da lanciare, un file per prompt | Per scegliere la prossima sessione (`/zw:next`) | Chi lancia mette "in corso", chi chiude toglie il file |
| [NOVITA.md](../NOVITA.md) | Storia: cosa cambia in ogni versione; la sezione del rilascio è la nota della Release | Prima di un rilascio | Con ogni funzione, nella sezione della versione in corso, divisa in Novità, Ottimizzazioni e Correzioni |
| [README.md](../README.md) | Per chi usa [z]f: cos'è, dove scaricarlo, cosa sa fare, scorciatoie, come compilarlo. Breve, niente misure né dettagli interni | — | Solo se cambia qualcosa per chi lo usa |

La storia del codice è quella di git. Fuori da git: `build/` (eseguibili, registro `z-f-log.txt`, i bilanci fino alla 1.0.0-beta.7 in `build/bilanci/`) e `locale/`, che è la copia di un repository privato di Zyruel: decisioni, opzioni non scelte, provenienza delle regole di DESIGN, dati e resoconti di `/zw:review`, piani.
