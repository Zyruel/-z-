// Gli avvisi della suite: una riga di testo in basso, al posto di una finestra di dialogo (principio
// 6, docs/core/DESIGN.md, "Avvisi"), che scade da sola. Dove si mostra e chi la tiene lo sa l'app:
// notice(), il suo richiamo (core/app-richiami.h), scrive con noticeSet nel Notice giusto.

struct Notice {
    std::wstring text;   // vuoto: nessun avviso
    bool info = false;   // un'informazione (C_ACCENT), non un errore (C_ERR)
    double until = 0;    // quando scade (nowMs)
    uint32_t icon = 0;   // 0, o un'icona (IC_*) prima del testo: ciò che il font del testo non ha (lo scudo)
};

static void noticeSet(Notice& n, const std::wstring& text, bool info, uint32_t icon = 0) {
    n.text = text;
    n.info = info;
    n.icon = icon;
    n.until = nowMs() + (info ? ui::NOTICE_INFO : ui::NOTICE_ERROR);
}

// Un lavoro che non parte (workStart falso: handle o memoria esauriti): un'azione dell'utente non
// sparisce senza dire niente, anche nel caso estremo (DESIGN §9, "Errori": cosa non va, il codice tra
// parentesi alla fine). what dice cosa non si è potuto fare ("Impossibile aprire l'anteprima"), anche
// con il nome di ciò che non parte: un testo composto si prepara prima di workStart, perché comporlo
// dopo (memoria, altre chiamate) può cambiare il codice. Il perché è sempre lo stesso, un thread che Windows non
// crea per mancanza di risorse. Il codice è il GetLastError di CreateThread, preso qui per primo: da
// chiamare subito dopo workStart, senza altro in mezzo. Non per il lavoro che l'utente non ha chiesto (icone, miniature, controlli
// periodici): lì un registro basta. Nelle finestre a comparsa del motore (UI.popupWin: Ctrl+V nella
// casella del menu a comparsa) solo il registro: il loro thread non ha lo stato dell'app, che notice()
// userebbe, e l'avviso a comparsa (popupNoticeShow) vorrebbe un thread suo proprio quando i thread non partono
[[maybe_unused]] static void workStartFailed(const wchar_t* what) {
    DWORD err = GetLastError();
    if (UI.popupWin) {
        hitchLog(("finestra a comparsa: " + toUtf8(what) + " (thread)").c_str(), err, 0);
        return;
    }
    notice(std::wstring(what) + L": risorse di sistema esaurite (codice " + std::to_wstring(err) + L")", false);
}

// L'avviso n da x in una barra [y0, y0 + h), fino a maxX: l'icona, se c'è, larga quanto l'altezza del
// testo come quelle della barra di stato (drawBarCount) e dello stesso colore del testo, che la segue a
// GAP_S. Se è vuoto non disegna niente; se è scaduto lo dice l'app, che sa quando lo toglie
[[maybe_unused]] static void drawNotice(float x, float y0, float h, float maxX, const Notice& n) {
    if (n.text.empty()) return;
    uint32_t c = n.info ? C_ACCENT : C_ERR;
    if (n.icon) {
        float iw = (float)F.lineH;
        if (x + iw > maxX) return;
        drawUiIcon(x, y0, iw, h, n.icon, c);
        x += iw + px(ui::GAP_S);
    }
    drawText(x, y0 + floorf((h - F.lineH) * 0.5f), n.text, c, maxX);
}

// Il testo dell'avviso di un'operazione sugli appunti che non è riuscita ad aprirli, uguale per scrivere e
// leggere: l'errore (fail, "Impossibile copiare il percorso"), chi li tiene aperti se si sa, il codice di Windows
static std::wstring clipBusyText(const wchar_t* fail, const std::wstring& holder, DWORD err) {
    std::wstring m = fail;
    if (!holder.empty()) m += L": gli appunti sono aperti da " + holder;
    else if (err == ERROR_ACCESS_DENIED) m += L": gli appunti sono aperti da un altro programma";
    if (err) m += L" (codice " + std::to_wstring(err) + L")";
    return m;
}

// L'avviso di un Ctrl+V che non ha potuto leggere gli appunti (clipAskText, core/text.cpp), da chiamare con
// il testo che arriva alla finestra (WM_APP_CLIPTEXT) anche se è vuoto: un altro programma li teneva aperti
// oltre CLIP_WAIT_MAX, e nella casella non entra niente. Solo per l'ultima richiesta (g_clipGen: una più
// recente la sostituisce, e quella dice il suo esito). Nelle finestre a comparsa (UI.popupWin) niente: non
// hanno dove mostrarlo, e il registro lo scrive già il thread («appunti non letti»). true: dato l'avviso
[[maybe_unused]] static bool clipTextNotice(const ClipText& c) {
    if (c.opened || c.gen != g_clipGen || UI.popupWin) return false;
    notice(clipBusyText(L"Impossibile incollare", c.holder, c.err), false);
    return true;
}

// L'avviso dell'esito di una scrittura negli appunti (clipSetText, core/text.cpp), da chiamare con
// l'esito che arriva alla finestra (WM_APP_CLIPSET). Riuscita: l'avviso di c.done, se c'è. Non riuscita:
// l'errore, con chi tiene aperti gli appunti se si sa, ma solo se è ancora l'ultima copia chiesta: un
// tentativo vecchio che scade dopo una copia più recente non deve dire che gli appunti non hanno il
// testo. Una copia superata da una più recente (skipped) non dice niente. Un Taglia che non è riuscito
// rimette il testo nella casella prima di chiamarlo: è dell'app, che sa dov'è la casella.
[[maybe_unused]] static void clipSetNotice(const ClipSet& c) {
    if (c.skipped) return;
    if (c.ok) {
        if (c.done) notice(c.done, true);
        return;
    }
    if (c.gen != g_clipSetGen) return;
    notice(clipBusyText(c.fail, c.holder, c.err), false);
}
