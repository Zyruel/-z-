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
