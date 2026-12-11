// Gli avvisi della suite: una riga di testo in basso, al posto di una finestra di dialogo (principio
// 6, docs/core/DESIGN.md, "Avvisi"), che scade da sola. Dove si mostra e chi la tiene lo sa l'app:
// notice(), il suo richiamo (core/app-richiami.h), scrive con noticeSet nel Notice giusto.

struct Notice {
    std::wstring text;   // vuoto: nessun avviso
    bool info = false;   // un'informazione (C_ACCENT), non un errore (C_ERR)
    double until = 0;    // quando scade (nowMs)
};

static void noticeSet(Notice& n, const std::wstring& text, bool info) {
    n.text = text;
    n.info = info;
    n.until = nowMs() + (info ? ui::NOTICE_INFO : ui::NOTICE_ERROR);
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
    std::wstring m = c.fail;
    if (!c.holder.empty()) m += L": gli appunti sono aperti da " + c.holder;
    else if (c.err == ERROR_ACCESS_DENIED) m += L": gli appunti sono aperti da un altro programma";
    if (c.err) m += L" (codice " + std::to_wstring(c.err) + L")";
    notice(m, false);
}
