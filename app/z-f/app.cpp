// [z]f — logica della vista: layout, selezione, filtro, navigazione, ricariche, formattazione.

// Una variabile d'ambiente, misurata prima: un valore lungo (un profilo oltre MAX_PATH, il PATH) non
// si perde. "" se manca o cambia tra le due letture
static std::wstring envVar(const wchar_t* name) {
    DWORD n = GetEnvironmentVariableW(name, nullptr, 0);
    if (!n) return {};
    std::wstring v(n, L'\0');
    DWORD got = GetEnvironmentVariableW(name, &v[0], n);
    v.resize(got < n ? got : 0);
    return v;
}
// La cartella dell'utente: dove si ripiega e dove parte ciò che si lancia senza una cartella aperta
static std::wstring userHome() { return envVar(L"USERPROFILE"); }

// La chiave di un percorso per confrontarlo e per le mappe (Windows non distingue le maiuscole): pathKey
// lo porta in minuscolo com'è; dirKey toglie anche le barre finali di una cartella, tranne la radice
// "C:\" (dimensioni, "Vai a"). Una sola copia: erano cinque
static std::wstring pathKey(std::wstring s) {
    if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size());
    return s;
}
static std::wstring dirKey(std::wstring p) {
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    return pathKey(std::move(p));
}

// Spazio per le colonne dopo il nome: tutto tranne il minimo del nome
static float colRoom() { return A.listR - A.sbW - A.padX - A.listX - px(ui::COL_NAME_MIN); }

// Larghezza massima di Destinazione con la colonna dopo in nextX: mai più larga di Nome. Senza
// questo limite, con la finestra stretta Nome restava al suo minimo e lo spazio in più andava tutto
// a Destinazione; così le due colonne crescono e calano insieme.
static float linkMax(float nextX) { return floorf((nextX - A.listX) * ui::LINK_MAX); }

// Larghezza dell'anteprima che la lista lascia libera con le colonne al minimo. L'anteprima tiene
// la larghezza scelta e le colonne si adattano allo spazio che resta: se l'anteprima prendesse
// solo quello che avanza dalle colonne alla larghezza scelta, ogni colonna stretta col mouse la
// allargherebbe, e allargare una colonna sarebbe impossibile (ci si scontra con l'anteprima).
// Si contano le colonne di Dettagli anche nelle altre viste: cambiando vista l'anteprima non salta.
static float previewRoom() {
    int n = 0;
    for (int c : kColOrder) n += colWanted(c, false);
    return floorf(A.paneX + A.paneW - A.listX - px(ui::COL_NAME_MIN) - px(ui::COL_MIN) * n - A.padX - A.sbW);
}

// In basso: l'altezza che lascia alla lista l'intestazione, PREVIEW_LIST_ROWS righe e le barre in fondo
static float previewRoomH() {
    return floorf(A.paneY + A.paneH - A.listTop - A.rowH * ui::PREVIEW_LIST_ROWS - A.footH);
}

// Anteprima: la misura scelta (larghezza a destra, altezza in basso), al massimo PREVIEW_MAX del
// riquadro e quello che la lista lascia (a destra con le colonne al minimo, in basso con
// PREVIEW_LIST_ROWS righe); sotto il minimo sparisce (resta aperta: torna quando c'è spazio).
static float previewSize() {
    if (!A.prevOpen) return 0;
    if (A.prevBottom) {
        float h = std::min({px(A.prevHeight), floorf(A.paneH * ui::PREVIEW_MAX), previewRoomH()});
        return h >= px(ui::PREVIEW_HMIN) ? h : 0;
    }
    float w = std::min({px(A.prevWidth), floorf(A.paneW * ui::PREVIEW_MAX), previewRoom()});
    return w >= px(ui::PREVIEW_MIN) ? w : 0;
}

// Punto dentro il pannello di anteprima (intestazione, corpo e banda in fondo)
static bool inPreview(int x, int y) {
    return A.prevW > 0 && x >= A.prevX && x < A.prevX + A.prevW && y >= A.prevY && y < A.prevY + A.prevH;
}
// Riga della barra in fondo alla lista di App: la barra di stato della lista principale (sopra
// l'anteprima, se è in basso) o, nel PaneScope dell'anteprima, la sua banda in fondo al riquadro
static float barTop() { return (g_inPane ? A.prevY + A.prevH : A.footY) - A.statusH; }
// Barra dei tempi e di stato della lista principale
static bool inListFoot(int x, int y) {
    return x >= A.listX && x < A.listR && y >= A.footY - A.footH && y < A.footY;
}

static float lineLen();
static float viewLen();
static bool cursorInView(float s, bool whole);
static void ensureVisible();
static void groupsPlace();

// Si sta davvero sulla voce del cursore. Conta solo nell'ordine per Destinazione: lì quello mai mosso, nato sulla
// prima voce, non trattiene la lista quando le destinazioni la portano altrove (DESIGN §7, colonna Destinazione)
static bool cursorHeld(const TabList& l) { return l.cursorMoved || l.sortCol != COL_LINK; }
// Il cursore scelto: chi lo porta su una voce, per scelta dell'utente o perché quella voce è chiesta per nome
// (selectAfterApply, pendingSelect, selectByName), passa da cursorSet; chi apre la voce dov'è, la rinomina, la alterna
// o ne apre il menu, da cursorChoose (DESIGN §7, colonna Destinazione). Se lo sposta il programma di suo (filtro,
// rilettura, destinazioni arrivate) si scrive solo A.sel; chi rimette o copia un cursore rimette anche il suo cursorMoved
static void cursorChoose() { A.cursorMoved = true; }
static void cursorSet(int vi) { A.sel = vi; cursorChoose(); }
// La voce del cursore può fare da sola: Canc, Ctrl+C e le altre senza selezione, e Invio. Per Destinazione quella di un
// cursore mai mosso non l'ha scelta l'utente, e conta solo se è selezionata o si vede, anche in parte (DESIGN §7,
// colonna Destinazione)
static bool cursorActs() {
    return A.sel >= 0 && A.sel < (int)A.view.size() &&
           (cursorHeld(A) || tableIsSel(A, A.view[A.sel]) || cursorInView(A.scrollTarget, false));
}
// Il nome della voce sotto il cursore, "" se non ce n'è
static std::wstring cursorEntry(const TabList& l) {
    if (!l.cur || l.sel < 0 || l.sel >= (int)l.view.size() || l.view[l.sel] >= l.cur->e.size()) return std::wstring();
    const Entry& e = l.cur->e[l.view[l.sel]];
    return std::wstring(l.cur->name(e), e.nameLen);
}
// La voce che le schede salvate e Dividi ritrovano: "" (la prima) se non ci si sta sopra
static std::wstring cursorName(const TabList& l) { return cursorHeld(l) ? cursorEntry(l) : std::wstring(); }

// La geometria di prima, presa prima di cambiare i bordi: il cursore che si vedeva resta in vista
// anche con quella nuova (l'anteprima che si apre stringe Elenco e la colonna del cursore uscirebbe
// a destra). Se l'utente ha scorso lontano dal cursore la lista non si muove.
struct LayoutKeep { bool cursor; int perLine; float line, view; };
static LayoutKeep layoutKeep() { return { cursorInView(A.scrollY, false), A.perLine, lineLen(), viewLen() }; }

// Geometria delle voci dentro listX…listR, da listTop per listH, nella vista di A.zoom: colonne e
// celle. La lista principale (layout) e l'anteprima di una cartella (preview.cpp, nel suo
// PaneScope), che in Dettagli non ha Destinazione e, a destra, solo Dimensione (noDate).
static void layoutItems(bool noDate, const LayoutKeep& k) {
    // Colonne, solo in Dettagli: Nome prende quello che avanza, le altre stanno a destra nell'ordine
    // di kColOrder. Il nome è ciò che serve di più e resta leggibile (DESIGN §7, "Lista"): se la lista è
    // stretta le altre cedono nell'ordine di kColYield, ognuna fino al minimo, e quelle che non ci stanno
    // nemmeno così si nascondono, con un filtro per ultime (tableColsPlace; senza salvare: a ogni layout si
    // riparte dalle colonne scelte). Destinazione inoltre non supera Nome (linkMax).
    for (int c = 0; c < COL_COUNT; c++)
        A.colWd[c] = A.zoom == ZOOM_DETAILS && c != COL_NAME && colWanted(c, noDate) ? px(A.colW[c]) : 0;
    tableColsPlace(kCols, A, A.listR - A.sbW - A.padX, colRoom(), &A.colFilter);
    if (A.colWd[COL_LINK] > 0) { // Destinazione è la prima da sinistra: si stringe verso destra
        float next = A.colX[COL_LINK] + A.colWd[COL_LINK];
        A.colWd[COL_LINK] = std::max(px(ui::COL_MIN), std::min(A.colWd[COL_LINK], linkMax(next)));
        A.colX[COL_LINK] = next - A.colWd[COL_LINK];
    }
    A.nameEnd = A.colX[kColOrder[0]] - A.padX;
    // Voci: in Dettagli una colonna di righe. In Icone il riquadro della miniatura a GAP_M dai
    // bordi, sotto il nome su GRID_NAME_LINES righe; le voci di una riga si dividono la larghezza.
    // In Elenco colonne larghe LIST_COL_W di righe alte una riga, quante ne stanno sopra la barra di
    // scorrimento orizzontale (alta sbW, in fondo alla lista).
    float lw = itemsRight() - A.listX;
    if (gridView()) {
        float m = px(ui::GAP_S), pad = px(ui::GAP_M);
        A.thumbPx = px(ui::THUMB_PX[A.zoom - ZOOM_ICONS]);
        A.perLine = std::max(1, (int)((lw - m * 2) / (A.thumbPx + pad * 2)));
        A.cellW = floorf((lw - m * 2) / A.perLine);
        A.cellX = A.listX + m;
        A.cellH = pad * 2 + A.thumbPx + px(ui::GAP_S) + ui::GRID_NAME_LINES * (float)F.lineH +
                  (ui::GRID_NAME_LINES - 1) * px(ui::LINE_GAP);
    } else if (listView()) {
        float m = px(ui::GAP_XS); // più GAP_XS di fondo: le righe cominciano a GAP_S come in Dettagli
        A.thumbPx = 0;
        A.cellH = A.rowH;
        A.perLine = std::max(1, (int)((A.listH - A.sbW) / A.rowH) - (grouped() ? 1 : 0)); // con i gruppi la prima riga è delle intestazioni
        A.cellW = std::max(1.0f, std::min(px(ui::LIST_COL_W), lw - m * 2));
        A.cellX = A.listX + m;
        A.nameEndInset = m + px(ui::GAP_S); // il fondo della voce (itemBg) e il margine del nome: lo usa anche listParts
    } else {
        A.thumbPx = 0;
        A.perLine = 1;
        A.cellW = lw;
        A.cellX = A.listX;
        A.cellH = A.rowH;
    }
    if (!listView()) A.nameEndInset = 0; // lo legge solo Elenco (across): fuori da lì non vale
    groupsPlace();
    mqFollow(false); // un rettangolo in corso: il suo inizio resta sulla sua voce nella geometria nuova
    bool changed = A.perLine != k.perLine || lineLen() != k.line || viewLen() != k.view;
    // La lista di una finestra avviata ridotta a icona compare adesso: il cursore di allora (/select) non si
    // è potuto mostrare, quindi si va da lui. Uno scorrimento non a zero (salvato con la scheda) resta
    bool first = k.view <= 0 && A.scrollTarget == 0;
    if ((first || (k.cursor && changed)) && viewLen() > 0 && !cursorInView(A.scrollTarget, true)) ensureVisible();
}

// Filtro all'inizio della barra in fondo, allineato alla lista di App (anche l'anteprima, nel suo
// PaneScope): la larghezza voluta, quella mostrata la decide il disegno (drawBarFilter)
static void fltLayout() { tableFilterBarPlace(A, lines()); }

static float sideKeep(); // più sotto: serve a titleLayout

// La fila di schede del riquadro di App: [▯] [profili] schede [+] · spazio per trascinare ·
// [–][□][×]. Il blocco ▯ profili solo nel riquadro in alto a sinistra, sopra la barra laterale: le
// schede cominciano a GAP_S dal bordo del loro riquadro (paneX) in ogni caso, anche con la barra
// chiusa: lì il blocco non c'è, ▯ sta in alto nella banda del motore e i profili sotto di lui, all'altezza
// della riga del percorso (chromeRect). I pulsanti di sistema solo nel riquadro in alto a destra, lo
// spazio per trascinare in ogni riquadro in alto (DESIGN §7, "Barra del titolo").
// Da layout, e da sola quando cambia il numero di schede (tabs.cpp) o finisce la tenuta
// (titleHoldRelease): la lista non va rifatta
static void titleLayout() {
    A.tabH = floorf(A.rowH * ui::TAB_BAR);
    A.tabY = A.paneY;
    A.btnW = A.tabH;
    A.capW = px(ui::CAPTION_W);
    float right = A.rowX1 - (A.lastPane ? A.capW * 3 : 0) - (A.topRow ? px(ui::DRAG_MIN) : 0) - A.rowH * ui::TAB_PLUS_W;
    float x0 = A.rowX0;
    if (A.firstPane && !A.cmpWin) { // la finestra del confronto non ha ▯ né profili: la fila comincia con la sua cartella
        // Profili: icona con la ˅ sull'angolo e nome del profilo in uso (se c'è, fino a PROFILE_NAME_MAX;
        // chrome.cpp). Il blocco ▯ profili sta sopra la barra laterale e il nome prende lo spazio che
        // resta della sua larghezza (a SIDE_MIN poco o niente: allora solo l'icona, il tooltip dice il
        // nome). Con la barra chiusa i profili stanno nella banda, larghi come lei (senza il suo bordo)
        float profFixed = px(ui::GAP_S) * 2 + uiIconMenuW(IC_PROFILE);
        if (A.sidebar.visible) {
            float nameRoom = std::min(px(A.sidebar.width), sidebarMaxW(sideKeep())) - A.btnW - profFixed - px(ui::GAP_S);
            A.profNameW = A.profile.empty() ? 0
                        : floorf(std::min({ px(ui::PROFILE_NAME_MAX), nameRoom, (float)textWidth(A.profile.c_str(), (int)A.profile.size()) }));
            if (std::min(px(ui::PROFILE_NAME_MAX), nameRoom) < (float)F.lineH) A.profNameW = 0; // lo spazio, non il nome: "Io" si vede
            // senza nome almeno quadrato come ▯ (DESIGN comune §7, "Pulsanti a icona"): icona e ˅ da
            // sole sono più strette che alte, e il bersaglio del clic sarebbe una striscia
            A.profW = floorf(std::max(A.btnW, profFixed + (A.profNameW > 0 ? px(ui::GAP_S) + A.profNameW : 0)));
            x0 += A.btnW + A.profW;
        } else {
            A.profNameW = 0;
            A.profW = sidebarBandW() - 1;
        }
    }
    // Il primo riquadro comincia dopo la barra laterale (paneX), gli altri sono già a paneX (rowX0)
    A.tabStripX = std::max(A.paneX, x0) + px(ui::GAP_S);
    A.tabStripW = std::max(0.0f, right - A.tabStripX);
}

// Il mouse è sulla fila di schede del riquadro attivo (schede, spazio vuoto, pulsanti): le schede
// chiuse da qui tengono ferme le larghezze (tabClose). GetCursorPos: niente attese. WindowFromPoint:
// una finestra di un'altra app sopra la barra (sempre in primo piano, per esempio) non è la barra; a
// un'altra finestra non manda messaggi (WM_NCHITTEST solo a quelle di questo thread)
static bool titleMouseOver() {
    POINT p;
    if (!A.hwnd || !GetCursorPos(&p) || WindowFromPoint(p) != A.hwnd || !ScreenToClient(A.hwnd, &p)) return false;
    return p.x >= A.rowX0 && p.x < A.rowX1 && p.y >= A.tabY && p.y < A.tabY + A.tabH;
}

// Finita la serie di chiusure: le schede tornano alla loro larghezza. Anche quando cambia qualcosa
// che la larghezza tenuta non sa: una scheda nuova, un profilo aperto o salvato, le misure della
// finestra, la scala, la dimensione del testo, un'altra app davanti
static void titleHoldRelease() {
    if (A.tabHoldW <= 0) return;
    A.tabHoldW = 0;
    titleLayout();
    A.dirty = true;
}

// Il mouse ha lasciato la barra del titolo. Dai movimenti e dalle uscite del mouse, nell'area
// client e fuori (input.cpp, chrome.cpp); senza tenuta esce subito
static void titleHoldCheck() {
    if (A.tabHoldW <= 0) return;
    if (!titleMouseOver()) titleHoldRelease();
}

// Lo spazio che la barra laterale lascia a destra (sidebarMaxW, sidebarLayout): i minimi dei riquadri
// (si ferma lei, non loro; con un riquadro solo, PANE_MIN_W)
static float sideKeep() {
    return A.paneTree.empty() ? px(ui::PANE_MIN_W) : paneMinW(0);
}

static void layout() {
    if (g_inPane) { g_paneAfter.push_back(layout); return; } // App è l'anteprima (PaneScope): all'uscita
    if (g_paneOther) { g_paneLayout = true; return; }        // un riquadro non attivo (PaneOn): all'uscita
    cmpWinQuiet(); // la finestra del confronto: niente barra laterale né anteprima
    A.rowH = rowHeightNow();
    A.topH = (float)(int)(A.rowH * ui::PATH_BAR);
    A.headH = A.rowH;
    A.statusH = A.rowH;
    A.sbW = px(ui::SCROLL_W);
    A.padX = px(ui::PAD_X);
    // Dall'alto: le schede; sotto, la barra laterale a sinistra e a destra la riga del percorso, poi
    // [intestazione + lista | anteprima]. I due pannelli arrivano in fondo alla finestra; tra loro, sotto
    // la lista, la barra dei tempi (se scelta) e quella di stato, con il filtro: sono del corpo centrale.
    // Le schede sono sempre visibili: se comparissero alla seconda, il contenuto salterebbe in
    // basso proprio mentre si sta cliccando.
    // Con più riquadri (DESIGN §7) a destra della barra laterale c'è l'albero delle divisioni: ogni
    // riquadro ha le sue schede, la sua riga del percorso, la sua lista e la sua anteprima (paneLayout)
    A.tabH = floorf(A.rowH * ui::TAB_BAR);
    A.navW = floorf(A.rowH * ui::NAV_W);
    A.navMenuW = floorf(A.rowH * ui::NAV_MENU_W);
    // Dalla barra del titolo (la sua linea in fondo ne è il bordo in alto) fino in fondo alla finestra: la
    // riga del percorso, il filtro e le barre in basso stanno a destra (render.cpp; DESIGN §7). Con le opzioni
    // (true): ⚙ in fondo alla barra, e a barra chiusa la banda (sidebarBandW) con ▯ e i profili
    // La finestra del confronto non ha né la barra né la banda (senza opzioni: larghezza 0 a barra chiusa)
    sidebarLayout(A.tabH, (float)G.h, sideKeep(), !A.cmpWin);
    A.timesH = A.timesBar ? A.rowH : 0;
    A.footH = A.statusH + A.timesH;
    panesLayout(); // i rettangoli, poi paneLayout per ogni riquadro (quelli non attivi nel loro PaneOn)
}

// Il layout del riquadro di App nel suo rettangolo (paneX…, da panesLayout): schede, riga del
// percorso, lista, anteprima, barre in fondo
static void paneLayout() {
    LayoutKeep keep = layoutKeep();
    titleLayout();
    A.pathY = A.tabY + A.tabH;
    A.bodyY = A.pathY + A.topH;
    A.listX = A.paneX;
    A.listTop = A.bodyY + A.headH;
    float right = A.paneX + A.paneW, bottom = A.paneY + A.paneH;
    // Anteprima a destra: dall'intestazione al fondo, la lista alla sua sinistra. In basso: sotto le
    // barre della lista, larga quanto la lista, fino al fondo
    float ps = previewSize();
    if (A.prevBottom) {
        A.prevX = A.listX;
        A.prevW = ps > 0 ? right - A.listX : 0;
        A.prevH = ps;
        A.prevY = bottom - ps;
        A.listR = right;
    } else {
        A.prevW = ps;
        A.prevX = right - ps;
        A.prevY = A.bodyY;
        A.prevH = ps > 0 ? bottom - A.bodyY : 0;
        A.listR = A.prevX;
    }
    A.footY = A.prevBottom && A.prevW > 0 ? A.prevY : bottom;
    A.listH = std::max(0.0f, A.footY - A.listTop - A.footH);
    fltLayout();
    A.fltW = A.fltWant;
    layoutItems(false, keep);
}

// Bordo b tra due colonne: quello a sinistra della colonna b (COL_*, tableColBorderX del motore).
// Ogni bordo comanda la colonna alla sua destra: colChosen è il valore scelto (impostazioni.txt),
// colShown la larghezza mostrata adesso.
// Oltre ai bordi delle colonne si trascinano con lo stesso gesto quelli dei pannelli (barra
// laterale, anteprima): cursore ↔, Esc torna a prima, si salva al rilascio (listmouse.cpp).
enum { EDGE_SIDE = COL_COUNT, EDGE_PREVIEW };
static float& colChosen(int b) {
    return b < COL_COUNT ? A.colW[b] : b == EDGE_SIDE ? sidebarChosen() : A.prevBottom ? A.prevHeight : A.prevWidth;
}
static float colShown(int b) {
    return b < COL_COUNT ? A.colWd[b] : b == EDGE_SIDE ? sidebarShown() : A.prevBottom ? A.prevH : A.prevW;
}
// Bordo di un pannello sotto il mouse: EDGE_SIDE, EDGE_PREVIEW o -1. Barra laterale con
// sidebarEdgeAt del motore (la lista ha GAP_S di margine). Anteprima per tutto il suo lato:
// COL_GRIP verso il pannello, solo GAP_XS verso la lista per non prendere la barra di scorrimento
// (in basso, quella orizzontale di Elenco).
static int panelEdgeAt(int x, int y) {
    float grip = px(ui::COL_GRIP), in = px(ui::GAP_XS);
    if (sidebarEdgeAt(x, y)) return EDGE_SIDE;
    if (y < A.bodyY || A.prevW <= 0) return -1;
    if (A.prevBottom) {
        if (x >= A.prevX && x < A.prevX + A.prevW && y >= A.prevY - in && y < A.prevY + grip) return EDGE_PREVIEW;
    } else if (x >= A.prevX - in && x < A.prevX + grip && y < A.prevY + A.prevH) {
        return EDGE_PREVIEW;
    }
    return -1;
}
// Il bordo b si trascina in verticale (quello dell'anteprima in basso) e non in orizzontale
static bool edgeVertical(int b) { return b == EDGE_PREVIEW && A.prevBottom; }
static int colBorderAt(int x, int y) {
    if (A.zoom != ZOOM_DETAILS) return -1; // in Elenco e Icone l'intestazione ha solo le etichette per ordinare
    if (y < A.bodyY || y >= A.listTop || x < A.listX || x >= A.listR - A.sbW) return -1;
    return tableColBorderAt(kCols, A, x, A.padX);
}
// Colonna dell'intestazione sotto x; in Elenco e Icone l'etichetta (sortX, dal disegno), -1 fuori
static int colAt(int x) {
    if (A.zoom != ZOOM_DETAILS) {
        for (int i = 0; i < A.sortN; i++)
            if (x >= A.sortX[i] - px(ui::GAP_S) && x < A.sortX[i + 1] - px(ui::GAP_XL) + px(ui::GAP_S)) return A.sortC[i];
        return -1;
    }
    return tableColAt(kCols, A, x, A.padX);
}

// L'imbuto del filtro nell'intestazione di Dettagli, con le funzioni del motore (core/table-cols.cpp):
// il rettangolo cliccabile della colonna c, la colonna dell'imbuto sotto il punto (solo dove si vede)
// e la colonna con filtro la cui intestazione è sotto il punto (l'imbuto compare lì); -1 se nessuna
static Box colGlyphBox(int c) { return tableGlyphBox(kCols, A, A, colHead(), c, A.padX); }
static int colGlyphAt(int x, int y) {
    if (A.zoom != ZOOM_DETAILS) return -1;
    return tableGlyphAt(kCols, A, A, A, colHead(), x, y, A.padX, colFltMenu());
}
static int colFilterHeadAt(int x, int y) {
    if (A.zoom != ZOOM_DETAILS) return -1;
    return tableFilterHeadAt(kCols, A, A, colHead(), x, y, A.padX);
}

// Scorrimento automatico trascinando oltre un bordo (rettangolo della lista, selezione nell'anteprima):
// righe per passo del timer, col segno di d (dove sta il mouse rispetto al bordo), più veloce quanto più il
// mouse è lontano, fino a MARQUEE_SCROLL_MAX volte. unit: l'altezza di una riga
static float dragScrollRows(float d, float unit) {
    return (d < 0 ? -1 : 1) * ui::DRAG_SCROLL * std::min(ui::MARQUEE_SCROLL_MAX, 1 + fabsf(d) / unit);
}

// --- scorrimento e gruppi: le voci stanno su linee (righe; colonne in Elenco), che scorrono lungo un
// asse; ogni gruppo (tableGroupsBuild da applyFilter) è un'intestazione e le sue linee. La geometria è
// del motore (core/table-rows.cpp) sulla lista di App, con l'asse della vista di adesso (lines(),
// app.h): qui i nomi con cui la usa [z]f
static float lineLen() { return tableLineLen(lines()); }
static float viewLen() { return tableViewLen(lines()); }
static float groupHeadLen() { return tableGroupHeadLen(lines()); }
static int groupLines(const Group& g) { return tableGroupLines(A, lines(), g); }
static void groupsPlace() { tableGroupsPlace(A, lines()); }
static int groupOf(int vi) { return tableGroupOf(A, vi); }
static int groupAtLen(float a) { return tableGroupAtLen(A, a); }
static float itemAlong(int vi) { return tableItemAlong(A, lines(), vi); }
static float maxScroll() { return tableMaxScroll(A, lines()); }
static void clampScroll() { tableClampScroll(A, lines()); }
// Lo scorrimento della lista di App cambia di d (pixel lungo l'asse, col segno); jump: senza animazione. Col
// confronto acceso lo scorrimento è uno, di chi comanda (DESIGN §7, "Righe allineate"): in un riquadro che non
// comanda il cambio va a quello che comanda, e questo lo segue subito (cmpScrollFollow, compare.cpp). Lo usano la
// rotellina e il trascinamento al bordo, che possono agire su un riquadro non attivo
static void scrollBy(float d, bool jump) {
    if (PaneState* lead = cmpScrollLead()) {
        lead->scrollTarget = std::max(lead->scrollTarget + d, 0.0f); // il massimo lo mette chi comanda (clampScroll a ogni frame): la sua lista può essere più alta o più bassa di questa
        // Chi comanda non è il riquadro attivo (3 o più riquadri): nessuno chiede i frame della sua animazione
        if (jump || paneActiveId() != A.pair.pane[A.pair.lead]) lead->scrollY = lead->scrollTarget;
        cmpScrollFollow();
        return;
    }
    A.scrollTarget += d;
    clampScroll();
    if (jump) A.scrollY = A.scrollTarget;
}
// Rotellina sulla lista di App (anche l'anteprima nel suo PaneScope), con lo scorrimento morbido.
// Icone: una riga di voci a scatto; Elenco: una colonna (scorre in orizzontale)
static void listWheel(float lines) {
    scrollBy(-lines * (gridView() ? A.cellH : listView() ? A.cellW : A.rowH * ui::WHEEL_LINES), false);
    A.dirty = true;
}

// Di quanto lo scorrimento sposta le voci (pixel interi): in y, in Elenco in x
static void scrollOffset(float& ox, float& oy) { tableScrollOffset(A, lines(), ox, oy); }

// --- voci: un solo posto per "rettangolo di una voce" e "voce sotto il punto" ----------------
// Dettagli, Elenco e Icone passano da qui (in Dettagli: una colonna alta una riga).
// Rettangolo della voce vi nel contenuto, senza scorrimento: x come nella finestra, y da 0 =
// inizio della lista. Nella finestra: (x - ox, listTop + y - oy), con scrollOffset.
static Box itemRect(int vi) {
    int k = vi % A.perLine;
    float along = itemAlong(vi), cross = 0;
    if (!A.groups.empty()) { // k dall'inizio del gruppo; in Elenco sotto la riga delle intestazioni
        k = (vi - A.groups[groupOf(vi)].first) % A.perLine;
        if (listView()) cross = A.rowH;
    }
    if (listView()) return { A.cellX + along, cross + k * A.cellH, A.cellW, A.cellH };
    return { A.cellX + k * A.cellW, along, A.cellW, A.cellH };
}
// Fondo di hover, selezione e cursore: in Dettagli con un margine di GAP_S ai lati, in Elenco di
// GAP_XS ai lati (le colonne non si toccano, le righe sì), in Icone di GAP_XS tutto intorno
static Box itemBg(int vi) {
    Box b = itemRect(vi);
    if (A.zoom == ZOOM_DETAILS) return { A.listX + px(ui::GAP_S), b.y, b.w - px(ui::GAP_S) * 2, b.h };
    float m = px(ui::GAP_XS);
    if (listView()) return { b.x + m, b.y, b.w - m * 2, b.h };
    return { b.x + m, b.y + m, b.w - m * 2, b.h - m * 2 };
}
// Elenco: icona, inizio e fine del nome di una voce (x come itemRect). Icona e nome stanno nella
// colonna dove stanno nella riga di Dettagli (A.iconX, A.nameX, misurati dal disegno)
struct RowParts { float iconX, nameX, nameEnd; };
static RowParts listParts(int vi) {
    Box b = itemRect(vi), bg = itemBg(vi);
    float d = b.x - A.cellX;
    // Elenco: la fine del nome è quella dell'intestazione di un gruppo (tableGroupHeadsDraw), da nameEndInset
    return { A.iconX + d, A.nameX + d, listView() ? b.x + b.w - A.nameEndInset : bg.x + bg.w - px(ui::GAP_S) };
}
// Griglia: riquadro della miniatura e spazio del nome di una voce (stesse coordinate di itemRect)
struct CellParts { Box thumb, name; };
static CellParts gridParts(int vi) {
    Box b = itemRect(vi);
    float pad = px(ui::GAP_M), tx = floorf(b.x + (b.w - A.thumbPx) * 0.5f), ny = b.y + pad + A.thumbPx + px(ui::GAP_S);
    return { { tx, b.y + pad, A.thumbPx, A.thumbPx }, { b.x + px(ui::GAP_S), ny, b.w - px(ui::GAP_S) * 2, b.y + b.h - pad - ny } };
}

// Voce sotto il punto (coordinate della finestra), -1 se nessuna. blank: il punto sta su una riga vuota del
// confronto (la riga "manca", DESIGN §7, "Righe allineate"): per i gesti un clic lì non fa niente, nemmeno toglie la selezione
static int itemAt(int x, int y, bool* blank = nullptr) {
    if (blank) *blank = false;
    if (y < A.listTop || y >= A.listTop + A.listH || x < A.listX || x >= itemsRight()) return -1;
    float ox, oy;
    scrollOffset(ox, oy);
    float cx = x + ox - A.cellX, cy = y - A.listTop + oy;
    float along = listView() ? cx : cy, cross = listView() ? cy : cx;
    int first = 0, n = (int)A.view.size();
    const Group* grp = nullptr;
    if (!A.groups.empty()) { // il gruppo lungo l'asse; fuori dalle sue voci (intestazione, spazio tra i gruppi) nessuna
        const Group& g = A.groups[groupAtLen(along)];
        along -= g.at + groupHeadLen();
        if (listView()) cross -= A.rowH;
        if (along < 0 || cross < 0) return -1;
        first = g.first;
        n = g.n;
        grp = &g;
    }
    int line = (int)floorf(along / lineLen()), k = listView() ? (int)floorf(cross / A.cellH) : gridView() ? (int)floorf(cross / A.cellW) : 0;
    if (line < 0 || k < 0 || k >= A.perLine) return -1;
    if (tableSlotted(A, lines())) { // il confronto: la linea è un posto, che può essere una riga vuota (nessuna voce)
        if (grp && line >= (int)grp->slots) return -1;
        int vi = tableSlotItem(A, lines(), (grp ? (int)grp->slot0 : 0) + line);
        if (vi < 0 && blank) *blank = line < (grp ? (int)grp->slots : (int)A.slots); // un posto senza voce, non lo spazio sotto l'ultimo
        return vi;
    }
    int i = line * A.perLine + k;
    return i < n ? first + i : -1;
}
// Intestazione di gruppo sotto il punto (coordinate della finestra): l'indice in A.groups, -1 se nessuna
static int groupHeadAt(int x, int y) { return tableGroupHeadAt(A, lines(), x, y); }
// Le voci che stanno, anche in parte, tra a0 e a1 lungo l'asse (contenuto): da first a last escluso
static void itemsInSpan(float a0, float a1, int& first, int& last) { tableItemsInSpan(A, lines(), a0, a1, first, last); }
// Prima voce visibile (per tenerla in vista quando cambia la geometria)
static int firstVisibleItem() { return tableFirstVisible(A, lines()); }
static void scrollToItem(int vi) { tableScrollToItem(A, lines(), vi); }
// Il cursore, con lo scorrimento s, si vede tutto (whole) o almeno in parte
static bool cursorInView(float s, bool whole) { return tableCursorInView(A, lines(), s, whole); }
// Il cursore in vista, da tastiera e a ogni cambio di geometria (layoutItems). Senza spazio (finestra
// avviata ridotta a icona) non si scorre: la lista, mostrata, si troverebbe una riga più giù
static void ensureVisible() { if (viewLen() > 0) tableEnsureVisible(A, lines()); }
// Il richiamo di tableEnsureVisible: una voce in rinomina più alta della lista (Icone grandi in una
// lista bassa) si mostra dal fondo, dove sta la casella sul nome
static bool appRowShowEnd(uint32_t row) { return A.renaming && gridView() && (int)row == A.renameEntry; }

// ---------------------------------------------------------------------------
// Selezione multipla
// ---------------------------------------------------------------------------

// La selezione è del motore (core/table-rows.cpp) sulla tabella di App: le righe sono le voci di
// A.cur, gli intervalli indici della vista
static inline bool isSel(uint32_t ei) { return tableIsSel(A, ei); }
static void selReset() { tableSelReset(A, A.cur ? A.cur->e.size() : 0); }
static void selClear() { tableSelClear(A); }
static int viewIndexOf(int ei) { return tableViewIndexOf(A, ei); }
// Lo stesso nome, con le maiuscole di qualsiasi lingua ("Èlite" ed "èlite"): _wcsicmp nel locale C
// le riconosce solo per le lettere ASCII
static bool sameNoCase(const std::wstring& a, const std::wstring& b) {
    return CompareStringOrdinal(a.c_str(), (int)a.size(), b.c_str(), (int)b.size(), TRUE) == CSTR_EQUAL;
}
// La riga della lista con quel nome, -1 se non c'è; senza badare alle maiuscole, salvo exact. Anche delle lettere
// accentate: _wcsicmp (senza setlocale) pareggia solo A–Z, e un `/select,…\È.txt` non troverebbe `è.txt` su disco.
// Il nome scritto uguale vince: in una cartella che distingue le maiuscole «a.txt» e «A.txt» sono due file
static int viewIndexOfName(const std::wstring& name, bool exact) {
    if (!A.cur || name.empty()) return -1; // vuoto: nessuna voce chiesta, la vista non si scorre
    int any = -1; // la prima che è quel nome solo senza badare alle maiuscole
    for (int i = 0; i < (int)A.view.size(); i++) {
        const Entry& x = A.cur->e[A.view[i]];
        const wchar_t* n = A.cur->name(x);
        if (name == n) return i;
        if (!exact && any < 0 && CompareStringOrdinal(n, (int)x.nameLen, name.c_str(), (int)name.size(), TRUE) == CSTR_EQUAL) any = i;
    }
    return any;
}
static void selOnly(int vi) { tableSelOnly(A, vi); }
static void selRange(int a, int b) { tableSelRange(A, a, b); } // indici di vista, inclusi
// Le voci selezionate che si vedono e, con bytes, la loro dimensione (le cartelle non contano)
static int selCount(uint64_t* bytes) {
    if (!bytes) return tableSelCount(A);
    uint64_t b = 0;
    int n = tableSelEach(A, [&b](uint32_t ei) { if (!(A.cur->e[ei].attr & FILE_ATTRIBUTE_DIRECTORY)) b += A.cur->e[ei].size; });
    *bytes = b;
    return n;
}
// Toglie dalla selezione ciò che il filtro nasconde: le operazioni future agiranno solo su ciò che si vede
static void selKeepVisible() { tableSelKeepVisible(A); }

// Filtro o gruppi per una data: alla prossima mezzanotte locale la vista si rifà (timer 19,
// onDayChange), perché colCtxInit calcola "Oggi", "Ieri"… solo quando si filtra. Senza date nella
// vista il timer è spento: a riposo nessun lavoro. Della lista di App, non dell'anteprima di una
// cartella (PaneScope: lo stato scambiato non è quello della lista)
static thread_local uint64_t g_dayEnd = 0; // la mezzanotte (FILETIME UTC) a cui scatta il timer 19; 0: spento
static void dayTimerUpdate() {
    if (g_inPane || !A.hwnd) return;
    if (!viewUsesDates()) {
        if (g_dayEnd) { KillTimer(A.hwnd, 19); g_dayEnd = 0; }
        return;
    }
    if (g_dayEnd) return; // già armato per la stessa mezzanotte
    g_dayEnd = nextLocalMidnight();
    FILETIME f;
    GetSystemTimeAsFileTime(&f);
    uint64_t now = fileTime64(f);
    SetTimer(A.hwnd, 19, g_dayEnd > now ? (UINT)((g_dayEnd - now) / 10000 + 1) : 0, nullptr); // al più 25 ore
}

// Applica i filtri all'ordine corrente (la tabella del motore, sulle voci di A.cur)
static void applyFilter() {
    // Col confronto acceso la vista è fatta dalle righe unite dei due riquadri (compare.cpp), ordinate,
    // filtrate e raggruppate come vuole la coppia (lo stato del riquadro dove si agisce); senza, o se le righe non valgono (una lista
    // appena riletta), è quella di sempre, senza la mappa dei posti
    if (!cmpViewBuild()) {
        A.slot.clear();
        A.slots = 0;
        double t0 = nowMs();
        FileRows rows(A.cur, viewCtxCols()); // una per filtro e gruppi: i totali delle cartelle si leggono una volta sola
        tableFilterInto(rows, A, A.view, -1);
        double t1 = nowMs();
        A.filterMs = t1 - t0;
        tableGroupsBuild(rows, A); // i gruppi dopo i filtri: un gruppo c'è solo se ha voci che passano
        groupsPlace();
        if (!A.groups.empty()) {
            A.groupMs = nowMs() - t1;
            if (A.groupMs > ui::LOG_MSG) hitchLog("gruppi lenti", (unsigned)A.view.size(), A.groupMs);
        }
    }
    A.counts.dirty = true; // un filtro diverso può dare lo stesso numero di voci, ma non le stesse
    dayTimerUpdate();
    dropRetarget(); // la vista è cambiata: un trascinamento fermo sopra non punta più all'indice di prima
    mqFollow(true); // e l'inizio di un rettangolo in corso segue la sua voce, dove è andata
}
static bool filtering() { return !A.filter.empty() || A.colFilter.any(); }

static void rebuildView(bool keepSelection) {
    int before = A.cur ? selCount(nullptr) : 0;
    uint32_t selEntry = (keepSelection && A.sel >= 0 && A.sel < (int)A.view.size()) ? A.view[A.sel] : UINT32_MAX;
    applyFilter();
    A.sel = 0;
    if (selEntry != UINT32_MAX)
        for (int i = 0; i < (int)A.view.size(); i++)
            if (A.view[i] == selEntry) { A.sel = i; break; }
    // Selezione multipla: restano selezionate le voci ancora visibili.
    // Una sola voce selezionata è di fatto il cursore: col filtro digitato passa al primo risultato.
    selKeepVisible();
    if ((!keepSelection && before <= 1) || selCount(nullptr) == 0) selOnly(A.sel);
    clampScroll();
    ensureVisible();
}

// I filtri o i gruppi danno un risultato diverso senza che la lista debba seguire il cursore (un totale
// di cartella arrivato, un gruppo chiuso): come rebuildView, ma la lista non scorre verso il cursore.
// Il cursore uscito dalla vista resta allo stesso indice, o con closed (indice in A.groups, che
// chiudere un gruppo non cambia) va alla prima voce dei gruppi dopo quel gruppo: all'ultima voce
// prima, se dopo non ce ne sono di aperti. Se la selezione esce tutta dalla vista, si seleziona la
// voce al cursore, come rebuildView e listReload: non si resta senza nessuna voce selezionata, salvo
// che quella del cursore non si veda e non l'abbia scelta l'utente (cursorActs)
static void viewKeepSel(bool hadSel, uint32_t selEntry, int closed = -1) {
    int sel = -1;
    for (int i = 0; selEntry != UINT32_MAX && i < (int)A.view.size(); i++)
        if (A.view[i] == selEntry) { sel = i; break; }
    if (sel < 0) sel = closed >= 0 && closed < (int)A.groups.size() ? A.groups[closed].first : A.sel;
    A.sel = std::max(0, std::min(sel, (int)A.view.size() - 1));
    selKeepVisible();
    clampScroll();
    if (hadSel && selCount(nullptr) == 0 && cursorActs()) selOnly(A.sel);
}
// (viewKeepSel sopra è la parte che tiene cursore e selezione: refilterQuiet è applyFilter e lei)
static void refilterQuiet(int closed = -1) {
    if (!A.cur) return;
    bool hadSel = selCount(nullptr) > 0;
    uint32_t selEntry = A.sel >= 0 && A.sel < (int)A.view.size() ? A.view[A.sel] : UINT32_MAX;
    applyFilter();
    viewKeepSel(hadSel, selEntry, closed); // anche il confronto, per la vista dell'altro riquadro (cmpSideApply)
    A.dirty = true;
}

// Timer 19, ora di sistema cambiata (WM_TIMECHANGE: timeChanged) o ritorno dalla sospensione: se è
// passata la mezzanotte, o l'ora è cambiata, la vista si rifà (e applyFilter riarma per la prossima);
// se il timer è scattato prima (o la sospensione l'ha spostato), si riarma per il resto
static void onDayChange(bool timeChanged) {
    if (!g_dayEnd || g_inPane) return; // nessuna data nella vista
    KillTimer(A.hwnd, 19);
    uint64_t end = g_dayEnd;
    g_dayEnd = 0;
    FILETIME f;
    GetSystemTimeAsFileTime(&f);
    if (!timeChanged && fileTime64(f) < end) { dayTimerUpdate(); return; }
    refilterQuiet();
}

// Clic sull'intestazione del gruppo g: lo chiude o lo apre (A.groupClosed, della scheda). La lista
// non scorre verso il cursore: l'intestazione resta sotto il mouse (i gruppi prima non cambiano);
// le voci selezionate di un gruppo chiuso escono dalla selezione, come col filtro
static void groupToggle(int g) {
    if (!A.cur || g < 0 || g >= (int)A.groups.size()) return;
    const TableValue v = A.groups[g].v;
    auto it = std::find_if(A.groupClosed.begin(), A.groupClosed.end(), [&](const TableValue& c) { return tableValueSame(c, v); });
    if (it != A.groupClosed.end()) A.groupClosed.erase(it);
    else A.groupClosed.push_back(v);
    refilterQuiet(g);
}

// Il posto del cursore su cui si sta (cursorHeld) se si vede, anche in parte; -1 se no
static int cursorSeenAt() { return cursorHeld(A) && cursorInView(A.scrollTarget, false) ? A.sel : -1; }

// La prima voce che comincia in vista con lo scorrimento di adesso; se nessuna, quella che spunta in cima; -1 se non
// se ne vede nessuna (nel confronto solo righe vuote, o solo intestazioni di gruppi chiusi)
static int firstShownItem() {
    int first, last;
    const float top = A.scrollTarget, view = viewLen(), len = lineLen();
    itemsInSpan(top, top + view, first, last); // first…last possono comprendere una linea oltre il bordo
    if (view <= 0 || len <= 0) return std::min(first, (int)A.view.size() - 1); // senza spazio (ridotta a icona) non si sa
    int part = -1;
    for (int i = first; i < last; i++) {
        const float at = itemAlong(i);
        if (at >= top + view || at + len <= top) continue;
        if (at >= top) return i;
        if (part < 0) part = i;
    }
    return part;
}

// Il cursore mai mosso e al più una voce selezionata, sua o di un'altra riga (dopo F6 nel confronto): né il
// cursore né la voce li ha scelti l'utente (selMark e cursorToView)
static bool cursorUntouched() { return !A.cursorMoved && selCount(nullptr) <= 1; }

// Arrivate le destinazioni (resort, o una rilettura che le porta), le prime righe del confronto o la fine del suo primo
// calcolo lungo: il cursore mai mosso non resta dove l'ordine l'ha portato, forse fuori vista: passa alla prima voce in
// vista, con la selezione se è di una voce sola, perché Canc e Ctrl+C agiscano solo su ciò che si vede (DESIGN §7,
// colonna Destinazione). Senza selezione (un clic nel vuoto) si sposta il solo cursore; senza voci in vista niente
// resta selezionato. Resta mai mosso
static void cursorToView() {
    if (cursorHeld(A) || !cursorUntouched()) return;
    const bool selected = selCount(nullptr) > 0;
    cmpScrollFollow(); // nel confronto, il riquadro che non comanda ha lo scorrimento dell'altro solo al frame dopo
    const int vi = firstShownItem();
    if (vi >= 0) A.sel = vi;
    if (selected && vi >= 0) { selOnly(vi); return; }
    selClear();
    // Maiusc+freccia parte dal cursore, non dalla voce selezionata prima
    if (A.sel >= 0 && A.sel < (int)A.view.size()) A.anchor = (int)A.view[A.sel];
}

// cursorToView (nel confronto nei due lati), subito anche col tasto giù: Canc deve trovarlo in vista appena si
// rilascia. Non col rettangolo, che rimette la selezione di prima lasciando il cursore altrove; con un gesto in mano
// si rifà a gesto finito (timer 27): la pressione lo tiene mosso, ma Esc lo rimette mai mosso
static void cursorToViewNow() {
    if (!mqHeld()) {
        cursorToView();
        cmpOtherCursorToView();
    }
    if (gestureBusy()) linksResort();
}

// quiet: per valori arrivati da soli (le destinazioni). Lo scorrimento segue la riga del cursore solo se ci si stava
// sopra ed era in vista (non si perde la voce su cui si stava; DESIGN §7, "Lista", colonna Destinazione), se no resta
// dov'è, e nel confronto resta sempre; un ordine chiesto dall'utente tiene in vista il cursore comunque. seenBefore: per la
// stessa cartella riletta, il posto visto prima della rilettura, perché l'ordine senza destinazioni che questa ha in
// mezzo non si è mai disegnato
static void resort(bool quiet = false, const int* seenBefore = nullptr) {
    if (!A.cur) return;
    double t0 = nowMs();
    const int at = seenBefore ? *seenBefore : quiet && !cmpHere() ? cursorSeenAt() : -1; // con l'ordine di prima
    if (A.sortCol == COL_SIZE) dirSizeFill(A.cur); // le cartelle col totale già contato
    sortListing(A.cur, A.order, A.sortCol, A.sortDesc);
    A.cur->lnkResort = false; // con le destinazioni arrivate fin qui
    A.sortMs = nowMs() - t0;
    if (!quiet) { rebuildView(true); return; }
    refilterQuiet();
    // Una riga che non ha cambiato posto non si sposta per finire di comparire; una rinomina la tiene in vista
    // comunque (si sta scrivendo il suo nome). Riletta (Questo PC), sotto un gesto la lista non scorre
    if (A.renaming || (at >= 0 && A.sel != at && !cursorInView(A.scrollTarget, true) && !(seenBefore && rowsHeld()))) ensureVisible();
    if (!seenBefore) { // la stessa cartella riletta la guarda onListing, che sa se ha portato destinazioni nuove
        cursorToView();
        cmpOtherCursorToView();
    }
}

// Il clic sul titolo di una colonna: ordina per lei, o inverte il verso se è già quella (date e dimensioni
// cominciano dal più recente e dal più grande, il resto dalla A). Anche l'intestazione di mezzo del confronto
static void colSortClick(int col) {
    if (col == A.sortCol) A.sortDesc = !A.sortDesc;
    else { A.sortCol = col; A.sortDesc = kCols[col].desc; }
    resort();
    A.dirty = true;
}

static bool parentOf(std::wstring p, std::wstring& parent, std::wstring& child);

static void navigate(const std::wstring& path, int history, const std::wstring& selectName, bool refresh = false) {
    if (g_inPane) {
        // Dall'anteprima di una cartella (PaneScope): la lista principale si muove all'uscita. Aprire
        // una sua voce (cartella, zip) non scende nell'anteprima e non sposta la lista: la apre in una
        // nuova scheda in background, come il clic centrale (scelta con Zyruel: per ora niente
        // navigazione dentro l'anteprima)
        std::wstring here = A.cur ? A.cur->path : L"", p = path, s = selectName, parent, child;
        if (s.empty() && !refresh && parentOf(p, parent, child) && !_wcsicmp(parent.c_str(), here.c_str())) {
            g_paneAfter.push_back([p] { tabNew(p, false); });
            return;
        }
        g_paneAfter.push_back([p, history, s, refresh] { navigate(p, history, s, refresh); });
        return;
    }
    if (!refresh && renameInFlight(path)) { // si sta rinominando: il nome di prima non si apre
        if (!g_pairFollow && !g_navFromDisk) renameRefuses(true); // chiesta dall'utente: lo si dice
        return;
    }
    // La finestra del confronto non esce dalle due cartelle di partenza (pair.cpp, cmpWinStays): Su, un segmento
    // del percorso, "Vai a" non fanno niente. Quello che il collegamento porta all'altro lato (PairFollow) è già dentro
    if (A.cmpWin && !refresh && !g_pairFollow && !g_navFromDisk && !cmpWinStays(path)) {
        notice(L"Il confronto resta nelle due cartelle di partenza", true);
        return;
    }
    if (!refresh && !g_pairFollow) pairNavStart(); // una navigazione dell'utente: la lettura non è più del collegamento
    // Una sola navigazione: la prima dopo che il percorso è arrivato da fuori (askPath)
    const bool ask = !refresh && !A.askPath.empty() && samePath(A.askPath, path);
    A.askPath.clear();
    if (!refresh) A.loadAsk = ask;
    std::unique_ptr<ListRequest> r(new ListRequest{ A.hwnd, A.gen = workGen(), path, A.sortCol, A.sortDesc, refresh, g_pairFollow > 0, ask });
    if (refresh) {
        A.refreshAgain = false; // la lettura che parte ora vede già tutti i cambiamenti arrivati finora
        A.refreshInFlight = workStart<listRun>(r);
        return;
    }
    // La generazione nuova scarta la ricarica in corso, e durante il caricamento requestRefresh non
    // rilegge: se la cartella nuova non si apre si resta in questa, che va riletta (refreshAgain,
    // onListing ramo d'errore). Prima un cambiamento arrivato intanto si perdeva, e con lui la voce
    // attesa di una Nuova cartella, che restava per una rilettura molto più tardi
    if (A.refreshInFlight) A.refreshAgain = true;
    A.refreshInFlight = false;
    A.loading = true;
    A.loadStart = nowMs();
    A.loadPath = path;
    A.pendingHistory = history;
    A.pendingSelect = selectName;
    if (!workStart<listRun>(r)) { // si resta nella cartella di prima, e si dice perché non si è aperta quella nuova
        workStartFailed(L"Impossibile aprire la cartella");
        A.loading = false;
        return;
    }
    // Un nome appena perso per «fare altro»: il suo avviso resta quando la cartella nuova arriva
    if (renameDroppedShowing()) A.noticeKeep = true;
    cmpNavStarted(); // il confronto: il calcolo di prima non aspetta la cartella nuova per fermarsi
    SetTimer(A.hwnd, 2, ui::LOADING_AFTER, nullptr); // per mostrare "caricamento…" se è lento
}

// Perché una cartella (o un preferito-file) non si apre, in una frase con la maiuscola: l'avviso comincia
// da qui, e drag.cpp o l'anteprima la abbassano o la usano come nota. errWhy (fileops.cpp) è invece il
// perché di un elemento che un'operazione non ha potuto usare, dopo i due punti, in minuscolo: i codici in
// comune (accesso negato, non trovato, rete) hanno due frasi, perché i due testi stanno in posti diversi.
// file: l'errore è di un file, non di una cartella
static const wchar_t* errText(DWORD e, bool file = false) {
    // 67 è anche una condivisione scritta male su un server acceso: il suo testo, ma resta in netDown
    // (la voce prende il glifo come per una condivisione sparita)
    if (netErrorCode(e)) return L"Rete non raggiungibile";
    switch (e) {
    case ERROR_LOGON_FAILURE:    return L"Il server non accetta le credenziali";
    case ERROR_ACCESS_DENIED:    return L"Accesso negato";
    case ERROR_PATH_NOT_FOUND:
    case ERROR_FILE_NOT_FOUND:   return L"Percorso non trovato";
    case ERROR_DIRECTORY:        return L"Non è una cartella";
    case ERROR_NOT_READY:        return L"Dispositivo non pronto";
    case ERROR_BAD_NETPATH:      return L"Percorso di rete non trovato";
    case ERROR_BAD_NET_NAME:     return L"Condivisione non trovata";
    case ERROR_INVALID_NAME:     return L"Nome non valido";
    case ERROR_BAD_FORMAT:       return L"Archivio zip non valido o non supportato";
    default:                     return file ? L"Impossibile aprire il file" : L"Impossibile aprire la cartella";
    }
}

// La cartella p non si legge (err). Un'unità o un percorso di rete scollegato lo dice la sua voce
// nella barra laterale (glifo e tooltip): l'avviso serve solo se nessuna voce visibile lo mostra
// file: p è un file (un preferito-file che non si apre), per il testo
// true se l'avviso è stato dato (non se lo dice già la voce della barra laterale)
static bool listErrNotice(const std::wstring& p, DWORD err, bool file = false) {
    if (sideNetResult(p, err)) return false;
    wchar_t buf[512];
    _snwprintf(buf, 511, L"%s: %s (codice %lu)", errText(err, file), p.c_str(), (unsigned long)err);
    buf[511] = 0;
    A.noticeKeep = false; // questo errore sostituisce l'avviso che doveva restare
    notice(buf, false);
    return true;
}


// Dal Listing vecchio (o) a quello nuovo (l) della stessa cartella riletta, per nome minuscolo
// (buildLower): i flag di selezione, rifatti alla misura di l, e gli indici di voce in idx (ancora,
// voce in rinomina, cursore, partenza del rettangolo), -1 se la voce non c'è più. true se c'era una
// selezione. Un posto solo per listReload e mqReload (il rettangolo in corso).
// Le due letture hanno le voci nello stesso ordine: una voce si riconosce confrontando il suo nome con
// quello che in o viene al suo posto. Le poche fuori posto (aggiunte, o dopo voci tolte) si cercano
// scorrendo o; se sono tante, la tabella dei nomi selezionati, fatta una volta, con viste sui nomi di
// o (vive fino alla fine). Con stringhe copiate e la tabella per ogni voce, WinSxS tutta selezionata
// (30.734 voci) costava 22–28 ms sul thread UI a ogni ricarica (2/12). In una cartella che distingue
// maiuscole e minuscole due nomi minuscoli possono coincidere: il confronto tiene la selezione della
// voce, la tabella (come prima) le seleziona tutte e due; il cursore e le altre posizioni di idx vanno
// al nome scritto uguale, o F2 dopo una rilettura rinominerebbe l'altro file
static bool remapByName(const Listing* o, const Listing* l, std::vector<uint8_t>& flags, std::initializer_list<int*> idx) {
    size_t on = std::min(flags.size(), o->e.size());
    bool anySel = false;
    for (size_t i = 0; i < on && !anySel; i++) anySel = flags[i] != 0;
    std::vector<std::wstring_view> want, same; // di ogni posizione: il nome minuscolo e quello com'è scritto
    want.reserve(idx.size());
    same.reserve(idx.size());
    bool anyIdx = false;
    for (int* p : idx) {
        bool in = *p >= 0 && *p < (int)o->e.size();
        want.push_back(in ? std::wstring_view(o->lowerName(o->e[*p])) : std::wstring_view());
        same.push_back(in ? std::wstring_view(o->name(o->e[*p])) : std::wstring_view());
        anyIdx |= in;
        *p = -1;
    }
    std::vector<uint8_t> nf(l->e.size(), 0);
    if (!anySel && !anyIdx) { flags.swap(nf); return false; }
    std::unordered_set<std::wstring_view> names;
    bool namesBuilt = false;
    const size_t osz = o->e.size();
    size_t j = 0;       // la voce di o che dovrebbe venire ora: le due letture hanno lo stesso ordine, salvo voci aggiunte o tolte
    size_t skipped = 0; // voci di o prima di j saltate (tolte, o più avanti in l): solo allora serve cercare indietro
    int scans = 0;      // voci fuori posto cercate scorrendo o: oltre kScans conviene la tabella
    const int kScans = 8;
    for (size_t i = 0; i < l->e.size(); i++) {
        const wchar_t* nl = l->lowerName(l->e[i]);
        std::wstring_view n = nl;
        if (anySel) {
            size_t m = SIZE_MAX;
            bool known = true; // m dice se la voce c'era in o
            if (j < osz && !wcscmp(nl, o->lowerName(o->e[j]))) m = j;
            else if (j >= osz && !skipped) {} // dopo l'ultima di o, senza voci saltate: aggiunta
            else if (scans < kScans) { // tolte (più avanti in o), aggiunte (non c'è) o, di rado, spostate (più indietro)
                scans++;
                for (size_t k = j; k < osz && m == SIZE_MAX; k++) if (!wcscmp(nl, o->lowerName(o->e[k]))) m = k;
                for (size_t k = 0; k < j && skipped && m == SIZE_MAX; k++) if (!wcscmp(nl, o->lowerName(o->e[k]))) m = k;
            } else known = false;
            if (m != SIZE_MAX) { // la stessa voce: un nome c'è una volta sola
                nf[i] = m < on && flags[m];
                if (m >= j) { skipped += m - j; j = m + 1; }
                else skipped--; // una saltata ritrovata più avanti in l: j resta
            } else if (!known) {
                if (!namesBuilt) {
                    namesBuilt = true;
                    for (size_t s = 0; s < on; s++) if (flags[s]) names.insert(o->lowerName(o->e[s]));
                }
                nf[i] = names.count(n) ? 1 : 0;
            }
        }
        size_t k = 0;
        for (int* p : idx) {
            // La prima con quel nome minuscolo, o quella scritta uguale se viene dopo
            if (!want[k].empty() && want[k] == n && (*p < 0 || same[k] == l->name(l->e[i]))) *p = (int)i;
            k++;
        }
    }
    flags.swap(nf);
    return anySel;
}

// La stessa cartella riletta (l) nella lista di App: la principale (applyRefresh) o, nel suo
// PaneScope, l'anteprima (pvPaneSet). Restano filtro e scorrimento; selezione, cursore, ancora e voce
// in rinomina si ritrovano per nome (minuscolo: buildLower). selectAfter: dopo una nuova cartella,
// Annulla o una copia "nome (2)", la voce su cui mettere il cursore (renameAfter: da
// rinominare; noteIfHidden: l'avviso se c'è ma non si vede; quiet, con la nota: solo l'avviso, il
// cursore resta dov'è); se la lettura non la contiene ancora, resta per la prossima. partial: la lettura
// si è fermata prima del fondo (solo l'anteprima)
static void listReload(Listing* l, std::wstring& selectAfter, bool& renameAfter, std::wstring& noteIfHidden, bool quiet, bool partial = false) {
    int oldSel = A.sel;
    Listing* old = A.cur; // vive fino a remapByName e mqReload
    // Cursore (una posizione nella vista) e voce in rinomina come voci, da ritrovare per nome. La voce in
    // rinomina è la sua: il cursore può essersi spostato durante la rinomina
    int curEntry = old && A.sel >= 0 && A.sel < (int)A.view.size() ? (int)A.view[A.sel] : -1;
    int renameEntry = old && A.renaming ? A.renameEntry : -1;
    // La destinazione di un collegamento premuta e non ancora rilasciata (Download che riceve file):
    // senza ritrovarla il rilascio vedrebbe un'altra lista e il clic non aprirebbe la cartella
    bool linkHere = old && A.linkPress >= 0 && A.linkPressFor == old->id;
    int linkEntry = linkHere && A.linkPress < (int)A.view.size() ? (int)A.view[A.linkPress] : -1;
    // Il clic rimandato su una voce già selezionata (premuto, non ancora rilasciato): una voce, non un indice
    int deferEntry = dragDeferEntry(old);
    bool deferHere = deferEntry >= 0;
    // Il cursore di prima della pressione (Esc lo rimette): anche lui una voce, non di un Listing::id che la ricarica cambia
    int beforeEntry = dragCurBeforeEntry(old);
    bool beforeHere = beforeEntry >= 0;
    // La rilettura di una rinomina non ancora finita ha già il nome nuovo: lo prende anche la lista di prima
    if (old) renameCatchUp(old, l);
    // La voce al cursore l'ha rinominata [z]f: se la rilettura non la mostra, la selezione non va alla vicina
    const bool renamedHere = curEntry >= 0 && (uint32_t)curEntry == old->renamed;
    A.cur = l;
    A.order.swap(l->order);
    std::vector<uint32_t>().swap(l->order);
    cmpCarry(old, l); // lo stato di prima fino al nuovo (confronto acceso)
    applyFilter();
    bool hadSel = false;
    if (old) {
        hadSel = remapByName(old, l, A.selFlags, { &A.anchor, &renameEntry, &curEntry, &linkEntry, &deferEntry, &beforeEntry });
        mqReload(old, l); // un rettangolo in corso: la sua selezione di prima del clic e il punto di partenza
    } else {
        selReset();
    }
    delete old;

    if (linkHere) { A.linkPressFor = l->id; A.linkPress = viewIndexOf(linkEntry); }
    if (deferHere) dragDeferSet(deferEntry, l->id);
    if (beforeHere) dragCurBeforeSet(beforeEntry, l->id);
    selKeepVisible();
    A.sel = viewIndexOf(curEntry);
    // La rinominata si segue solo se è ancora selezionata: dopo un clic nel vuoto il cursore resta alla sua riga
    // (DESIGN §8)
    const bool follows = renamedHere && A.sel >= 0 && isSel(A.view[A.sel]);
    if (renamedHere && !follows) A.sel = -1;
    if (A.sel < 0) A.sel = std::max(0, std::min(oldSel, (int)A.view.size() - 1)); // eliminata: resta lì
    clampScroll();
    // Sparita la selezione (eliminata da fuori, Canc): si seleziona la voce che ne prende il posto.
    // Senza selezione prima (Ctrl+clic l'ha tolta) resta senza: la ricarica non sceglie al posto dell'utente, né
    // seleziona una voce che non si vede e che l'utente non ha scelto (cursorActs)
    if (hadSel && !renamedHere && selCount(nullptr) == 0 && cursorActs()) selOnly(A.sel);
    if (follows) ensureVisible(); // la rinominata è andata al suo posto nell'ordine

    // Prima la rinomina già aperta, poi quella della nuova cartella: beginRename imposta già la voce
    // giusta nella lista nuova, e questo controllo la rimetterebbe su un nome della lista vecchia
    if (A.renaming) { // la voce in rinomina esiste ancora? Il nome che si sta scrivendo resta
        A.renameEntry = renameEntry;
        if (A.renameEntry < 0) { // eliminata o rinominata da fuori: la casella se ne va, e un avviso dice perché
            A.renaming = false;
            // Di una lettura parziale non si può dire che la voce non c'è più: può stare oltre il taglio
            notice(partial ? L"Nome non applicato: l'anteprima è cambiata" : L"Nome non applicato: la voce non c'è più", false);
        }
    }
    selectAfterApply(selectAfter, renameAfter, noteIfHidden, quiet);
}

// Perché una voce di A.cur non si vede: true se non passa i filtri, false se li passa e il suo gruppo
// è chiuso (la sorgente pronta solo per le colonne filtrate)
static bool hiddenByFilter(uint32_t ei) {
    FileRows rows(A.cur, A.colFilter.cols());
    TableTest t;
    return tableTestInit(t, rows, A, -1) && !tableTestPass(t, rows, ei);
}

// La voce attesa (selectAfter, con gli stessi parametri di listReload) nella lettura che la lista di
// App ha ora (A.cur: la principale o, nel suo PaneScope, l'anteprima): cursore, rinomina o avviso.
// true se c'è, e non la si aspetta più; false: resta per la prossima rilettura. exact: la lettura può
// essere quella di prima dell'operazione, e vale solo il nome scritto uguale
static bool selectAfterApply(std::wstring& selectAfter, bool& renameAfter, std::wstring& noteIfHidden, bool quiet, bool exact) {
    const Listing* l = A.cur;
    if (selectAfter.empty() || !l) return false;
    std::wstring want = selectAfter;
    CharLowerBuffW(&want[0], (DWORD)want.size());
    // Il nome scritto uguale, se c'è, è l'unico che conta: in una cartella che distingue le maiuscole
    // l'altro è un altro file
    bool same = false;
    for (size_t i = 0; i < l->e.size() && !same; i++) same = selectAfter == l->name(l->e[i]);
    if (exact && !same) return false;
    auto wanted = [&](const Entry& x) { return same ? selectAfter == l->name(x) : want == l->lowerName(x); };
    bool found = false;
    // Un ciclo suo e non viewIndexOfName: cerca anche tra le voci che la vista non mostra (sotto), e con lowerName
    for (int i = 0; i < (int)A.view.size(); i++)
        if (wanted(l->e[A.view[i]])) {
            found = true;
            if (quiet && !noteIfHidden.empty()) break; // si vede: niente da dire, e il cursore è dell'utente
            cursorSet(i); // messo su una voce precisa
            selOnly(i);
            ensureVisible();
            if (renameAfter) { renameAfter = false; beginRename(true); }
            break;
        }
    // C'è ma il filtro (o un gruppo chiuso) la nasconde: non la si aspetta più. Altrimenti, tolto
    // il filtro, una rilettura molto più tardi la selezionerebbe (e aprirebbe la rinomina) senza
    // motivo. Una voce col nome scelto da [z]f ("nome (2)") lo dice, o non si saprebbe dov'è
    if (!found) {
        uint32_t hit = 0;
        for (uint32_t i = 0; i < (uint32_t)l->e.size() && !found; i++)
            if (wanted(l->e[i])) { found = true; hit = i; }
        if (found && !noteIfHidden.empty()) // con il motivo vero
            notice(noteIfHidden + (hiddenByFilter(hit) ? L", nascosta dal filtro" : L", in un gruppo chiuso"), true);
    }
    if (found) { selectAfter.clear(); renameAfter = false; noteIfHidden.clear(); }
    return found;
}

static void applyRefresh(Listing* l) {
    A.sortMs = l->sortMs;
    listReload(l, A.selectAfterRefresh, A.renameAfterRefresh, A.selectAfterNote, A.selectAfterQuiet);
    A.refreshCount++;
    A.refreshLatency = nowMs() - A.refreshStart;
    A.dirty = true;
}

// La voce attesa alla prossima rilettura (selectAfterRefresh: nuova cartella, Annulla, copia
// "nome (2)") era della cartella di prima: si dimentica quando ne arriva un'altra o si cambia scheda,
// o una rilettura più tardi metterebbe il cursore (o la rinomina, o un avviso) su una voce con lo
// stesso nome in un'altra cartella
static void selectAfterForget() {
    A.selectAfterRefresh.clear();
    A.renameAfterRefresh = false;
    A.selectAfterNote.clear();
}

static void onListing(Listing* l) {
    // La lettura di un riquadro non attivo (panes.cpp): gli si consegna rendendolo attivo per un
    // momento. Dentro il PaneScope dell'anteprima non si scambia: all'uscita
    int pane = paneOfListGen(l->gen);
    if (pane >= 0) {
        if (g_inPane) { g_paneAfter.push_back([l] { onListing(l); }); return; }
        PaneOn on(pane);
        onListing(l);
        return;
    }
    // Risposta superata: chi ha cambiato la generazione ha già sistemato refreshInFlight (navigazione,
    // cambio di scheda) o ha lanciato una ricarica nuova, che è quella in corso (cartella spostata)
    if (l->gen != A.gen) { delete l; return; }
    if (l->refresh) A.refreshInFlight = false;
    if (l->refresh) {
        if (l->err) {
            std::wstring p = l->path;
            DWORD e = l->err;
            delete l;
            // La condivisione non si apre (rete giù, credenziali): la cartella c'è ancora, la lista resta
            // com'è e F5 riprova. Gli altri errori: la cartella non esiste più
            // Il confronto si rifà sulle liste che restano: chi ha chiesto la rilettura può aver scartato il calcolo
            if (netBlocked(e)) { listErrNotice(p, e); cmpListingArrived(); }
            else folderGone(p);
            return;
        }
        sideNetResult(l->path, 0); // riletta (F5 dopo un errore di rete): la sua voce di rete è tornata
        std::wstring oldPath = A.cur ? A.cur->path : L"";
        const int seenAt = cursorSeenAt(); // con la lista a schermo, per l'ordine per Destinazione di Questo PC
        // Le destinazioni lette a scheda non attiva arrivano con la rilettura, già in ordine e senza resort. Lo
        // stesso quelle arrivate con un gesto in corso, se l'ordine le aspettava ancora (lnkResort, linksResort): la
        // lista di prima le ha già, ma non in ordine
        const bool byLink = A.sortCol == COL_LINK;
        const bool due = byLink && A.cur && A.cur->lnkResort;
        const std::vector<size_t> had = byLink ? linksKnown(A.cur) : std::vector<size_t>();
        applyRefresh(l);
        dirSizeForget(l->path); // è cambiato qualcosa qui dentro: il totale di qui e di sopra non vale più
        // Le sottocartelle già contate restano com'erano, anche scadute (F5 le fa scadere comunque)
        dirSizeQueueCurrent(true);
        linksDrivesFill(true, &seenAt); // riletta: la selezione resta, lo scorrimento segue il cursore solo se si vedeva
        if (byLink) {
            const std::vector<size_t> has = linksKnown(A.cur);
            // Solo se ha portato un ordine che a schermo non c'era (destinazioni che la lista di prima non aveva, o
            // non ancora ordinate): una rilettura di sole voci non sposta né la lista né il cursore mai mosso
            if (due || !std::includes(had.begin(), had.end(), has.begin(), has.end())) {
                // Come in resort: la riga del cursore mosso, se era in vista, resta in vista, e con una rinomina aperta
                // comunque, anche nel confronto (non se le righe non si devono muovere: un gesto, un file trascinato)
                if (!rowsHeld() && (A.renaming || (!cmpHere() && seenAt >= 0 && A.sel != seenAt && !cursorInView(A.scrollTarget, true))))
                    ensureVisible();
                cursorToViewNow();
            }
        }
        linksQueueCurrent(); // collegamenti nuovi o cambiati (gli altri sono già arrivati con la lettura)
        // L'osservatore partito senza una lettura (cambio di scheda, F5 dopo un osservatore perso,
        // cartella seguita dopo uno spostamento: onDirMoved) confronta la data con questa, senza
        // ripartire: riavviarlo scarterebbe le sue notifiche in coda, come un secondo spostamento
        if (watchingPath(l->path)) {
            if (!A.watchChecked) watchCheck(l);
        } else if (_wcsicmp(oldPath.c_str(), l->path.c_str()) != 0) {
            startWatch(l->path, l);
        }
        if (oldPath != l->path) updateTitle(); // cartella seguita dopo uno spostamento, anche di sole maiuscole
        if (A.refreshAgain) { A.refreshAgain = false; requestRefresh(); }
        cmpListingArrived(); // riletta: lo stato di ogni voce si rifà (confronto acceso)
        return;
    }
    // Un percorso da fuori che era un file (ListRequest::ask): la cartella che lo contiene, con la voce
    // selezionata, come per /select, o per un file locale (se quella cartella è già in un'altra scheda, ci si
    // passa). La generazione nuova di navigate scarta questa
    std::wstring parent, child;
    if (l->startFile && parentOf(l->path, parent, child) && !parent.empty()) {
        delete l;
        if (!openedElsewhere(parent, child)) navigate(parent, A.pendingHistory, child);
        return;
    }
    A.loading = false;
    if (l->err) {
        const bool noted = listErrNotice(l->path, l->err);
        if (errNoFolder(l->err))
            recentForget(l->path); // sparita: "Vai a" non la propone più (un'unità non pronta invece resta)
        bool first = !A.cur;
        // Non apriva proprio questa e la rete non risponde: rileggerla fallirebbe allo stesso modo,
        // con un secondo avviso. Gli altri errori sì: una cartella sparita porta a quella sopra (folderGone)
        bool same = A.cur && netBlocked(l->err) && _wcsicmp(A.cur->path.c_str(), l->path.c_str()) == 0;
        delete l;
        A.dirty = true;
        // Si resta nella cartella di prima, spostata intanto (onDirMoved): la si rilegge dove è
        // andata, come quando non si carica niente. Un avviso già lì (quello dell'errore, o l'esito di
        // un lavoro arrivato intanto) resta; se no (l'errore lo dice la voce di rete, listErrNotice),
        // "Cartella spostata"
        if (A.cur && !A.movedTo.empty()) {
            std::wstring to;
            to.swap(A.movedTo);
            A.refreshAgain = false;
            A.changeAt = 0;
            A.refreshStart = nowMs();
            if (A.note.text.empty() && _wcsicmp(to.c_str(), A.cur->path.c_str()) != 0) notice(L"Cartella spostata in " + to, true); // sole maiuscole: niente avviso (onDirMoved)
            watchTimerStop(); // la rilettura che parte ora copre le notifiche arrivate finora
            navigate(to, 0, L"", true);
        } else if (A.cur && A.refreshAgain) {
            // Si resta nella cartella di prima: i cambiamenti arrivati durante il caricamento
            // (navigate) (F12 misura la rilettura da qui, non dalla notifica di 20–45 s fa)
            A.refreshAgain = false;
            A.changeAt = 0;
            if (!same) { watchTimerStop(); requestRefresh(); }
        }
        // Non nella finestra del confronto: la cartella utente è fuori dalle due di partenza (navigate la fermerebbe) e il riquadro
        // resta vuoto con l'avviso dell'errore vero
        if (first && !A.fellBack && !A.cmpWin) { // il percorso iniziale non esiste: ripiego (una volta per riquadro) sulla cartella utente
            A.fellBack = true;
            // L'avviso dell'errore (rete che non risponde, percorso che non c'è) spiega proprio questo cambio
            // di cartella: senza, la lettura della cartella utente lo toglieva appena arrivata
            if (noted) A.noticeKeep = true; // non lo spegne: può essere già acceso da un avviso d'avvio
            std::wstring home = userHome();
            navigate(home.empty() ? L"C:\\" : home, 0, L"");
        }
        if (!A.loading) A.noticeKeep = false; // si resta dov'era: senza, l'avviso da tenere resterebbe per la prossima cartella
        cmpListingArrived(); // l'altro lato può aver aspettato questo (pairNavigated): senza, la colonna resterebbe vuota
        return;
    }
    // Dopo l'errore: se la cartella nuova non si apre si resta in quella di prima, con la sua voce
    // attesa. Riaperta la stessa cartella (clic sul suo preferito) la voce attesa resta: la
    // rilettura che l'aspettava è stata scartata dalla navigazione, e questa lettura la applica qui
    // sotto (se la contiene: altrimenti ne chiede un'altra).
    // Non se la navigazione chiede una voce sua (pendingSelect: la destinazione di un collegamento).
    // La voce ricordata da Indietro e Avanti invece cede: la Nuova cartella appena fatta, tornando
    // con Alt+← prima della rilettura, ha ancora la sua rinomina da far partire
    bool fromHistory = A.pendingHistory == 2 || A.pendingHistory == 3;
    // (una cartella che manca non ha voci da ritrovare: e requestRefresh la rileggerebbe senza fine)
    bool keepAfter = A.cur && !l->missing && !A.selectAfterRefresh.empty() && (A.pendingSelect.empty() || fromHistory) &&
                     _wcsicmp(A.cur->path.c_str(), l->path.c_str()) == 0;
    if (!keepAfter) selectAfterForget();
    // I cambiamenti segnati durante l'apertura (refreshAgain) e il timer dell'osservatore armato da
    // uno di loro (onDirChanged) valgono per la cartella di prima: scattando dopo questa lettura il
    // timer rileggerebbe quella appena arrivata, che è fresca. Non se una notifica è arrivata dopo
    // la partenza della lettura: può dire un cambiamento che la lettura non ha visto, nella stessa
    // cartella riaperta (Nuova cartella e subito il clic sul suo preferito), in quella spostata
    // (A.movedTo), in una sua sottocartella (la data della sottocartella cambia) o nella cartella
    // sopra. Allora nel dubbio si rilegge: il timer resta e, se è già scattato durante la lettura
    // (refreshAgain), dopo startWatch. Una cartella che non c'entra non si rilegge anche se quella
    // lasciata cambia di continuo (un download in corso). Nel ramo d'errore li usa invece la
    // rilettura della cartella in cui si resta
    // Spostata in un'altra cartella (A.movedTo) conta sia dove era sia dove è andata: la cartella
    // sopra di prima ha ancora il suo nome nella lettura
    bool late = false;
    if (A.cur && A.changeLast >= A.loadStart) {
        auto related = [&](const std::wstring& watched) {
            std::wstring up, name;
            return samePath(watched, l->path) || (parentOf(l->path, up, name) && samePath(up, watched)) ||
                   (parentOf(watched, up, name) && samePath(up, l->path));
        };
        late = related(A.cur->path) || (!A.movedTo.empty() && related(A.movedTo));
    }
    bool again = late && A.refreshAgain;
    A.refreshAgain = false;
    if (!late) {
        if (A.changePending) watchTimerStop();
        A.changeAt = 0; // altrimenti la prossima ricarica senza notifica (F12) partirebbe da qui
    }
    // Si apriva la cartella spostata intanto (onDirMoved, A.movedTo) o una cartella dentro di lei: la
    // lettura è riuscita perché è finita prima dello spostamento, ma il percorso non c'è più. Le voci
    // valgono ancora (è la stessa cartella, altrove): cambia solo il percorso, prima che la lettura
    // diventi A.cur, così titolo, "Vai a", F5 e le schede usano quello nuovo. I cambiamenti dopo la
    // lettura li dice l'osservatore col confronto della data (sotto). Se intanto al posto della
    // vecchia ne è nata una nuova con lo stesso nome (uno strumento che rinomina e ricrea) e la
    // lettura ha letto quella, si va comunque dove è andata la cartella seguita: caso raro, lasciato così
    std::wstring rebased;
    if (A.cur && !A.movedTo.empty()) {
        const std::wstring& was = A.cur->path;
        size_t n = was.size();
        while (n > 0 && was[n - 1] == L'\\') n--;
        if (samePath(l->path, was)) rebased = A.movedTo;
        else if (insidePath(l->path, was)) rebased = A.movedTo + l->path.substr(n);
    }
    if (A.cur) {
        // Spostata durante il caricamento (onDirMoved): Indietro porta dove è andata
        HistStep from{ A.movedTo.empty() ? A.cur->path : A.movedTo, cursorEntry(A), !A.cursorMoved };
        if (A.pendingHistory == 1) { A.back.push_back(std::move(from)); A.fwd.clear(); }
        else if (A.pendingHistory == 2) { A.fwd.push_back(std::move(from)); }
        else if (A.pendingHistory == 3) { A.back.push_back(std::move(from)); }
        delete A.cur;
    }
    A.movedTo.clear();
    const std::wstring readPath = l->path; // viste.txt ha la cartella col percorso di quando si è letta
    if (!rebased.empty()) {
        if (l->zipLen) l->zipLen = (uint32_t)(l->zipLen + rebased.size() - l->path.size()); // lo zip è dentro: si sposta con lei
        l->path = rebased;
    }
    A.cur = l;
    A.fellBack = false; // una cartella letta: la prossima scheda senza cartella (una in attesa che non si apre) può ripiegare di nuovo
    if (!l->missing) recentVisit(l->path); // una cartella che manca non è un posto dove si è stati
    sideNetResult(l->path, 0); // letta: la sua voce di rete, se era scollegata, è tornata
    A.order.swap(l->order);
    std::vector<uint32_t>().swap(l->order);
    A.sortMs = l->sortMs;
    A.listFade = 0; // la cartella nuova entra in dissolvenza
    A.rowFade = A.linkFade = HoverFade();
    A.linkHover = -1;
    if (A.noticeKeep) A.noticeKeep = false; // l'avviso spiega proprio questo cambio di cartella
    else if (A.noticeGen != l->gen) A.note.text.clear(); // non se è arrivato durante questo caricamento
    A.filter.clear();
    tableFilterForget(A); // un Ctrl+V o un taglio chiesti per la cartella di prima non entrano in questa (la casella resta)
    A.colFilter.clear(); // i filtri sono della cartella: cambiandola si tolgono tutti
    int zoomOf = viewZoomOf(readPath, &A.groupCol); // vista e gruppi sono della cartella (viste.txt)
    A.zoom = cmpHere() ? ZOOM_DETAILS : zoomOf; // col confronto la vista è fissa in Dettagli: quella della cartella torna spegnendolo
    A.groupClosed.clear(); // i gruppi chiusi sono della scheda finché resta nella cartella
    applyFilter();
    A.sel = 0;
    A.cursorMoved = false; // cartella nuova: il cursore nasce sulla prima voce, salvo una chiesta per nome
    A.selGestures = 0;     // i gesti di un'altra cartella non contano qui (selMark)
    A.scrollY = A.scrollTarget = 0;
    if (const int i = viewIndexOfName(A.pendingSelect); i >= 0) cursorSet(i);
    selReset();
    selOnly(A.sel);
    const bool renameLost = A.renaming; // la casella era sulla cartella che si lascia: l'avviso in fondo
    A.renaming = false;
    // Un menu aperto sulla lista di prima, mentre questa si leggeva, si chiude da sé, qualunque sia (come in
    // folderGone): un Invio o un Canc mandati per lui andrebbero alla lista nuova. La lettura di un riquadro non
    // attivo invece lo lascia: se cambia ciò su cui agirebbe (nel confronto, il lato di fronte) lo vede menuAimCheck
    if (A.menu.open && !g_paneOther) menuAimClose();
    layout();
    ensureVisible();
    // Sole maiuscole cambiate (onDirMoved segue anche quelle): niente avviso
    if (!rebased.empty() && A.note.text.empty() && _wcsicmp(rebased.c_str(), readPath.c_str()) != 0)
        notice(L"Cartella spostata in " + rebased, true);
    // Riaperta la cartella che l'osservatore guarda già (il clic sul suo preferito, una scheda
    // tornata attiva a metà apertura, la cartella spostata intanto e seguita da onDirMoved): resta,
    // perché riavviarlo scarterebbe una notifica arrivata dopo la lettura e prima di qui, e
    // riaprirebbe la cartella (in rete anche secondi). Se è partito senza una lettura confronta la
    // data con questa
    if (l->missing) stopWatch(); // niente da osservare: requestRefresh la rilegge dove può comparire
    else if (!watchingPath(l->path)) startWatch(l->path, l);
    else if (!A.watchChecked) watchCheck(l);
    updateTitle();
    dirSizeQueueCurrent();
    linksDrivesFill(true); // prima del primo disegno della lista nuova, senza aspettare il gesto che l'ha chiesta
    linksQueueCurrent();
    // Se manca, questa lettura è partita prima che la voce ci fosse (Nuova cartella e subito il clic sul
    // preferito): l'osservatore appena ripartito non ha visto il cambiamento, si rilegge. Lo stesso
    // con una notifica arrivata durante la lettura (again, sopra). Dopo startWatch: anche un
    // cambiamento di adesso arriva. Una sola rilettura per le due cose
    bool reread = again;
    if (keepAfter && !selectAfterApply(A.selectAfterRefresh, A.renameAfterRefresh, A.selectAfterNote, A.selectAfterQuiet, again))
        reread = true;
    const std::wstring pairSel = A.pendingSelect; // la rilettura qui sotto è una navigazione: azzera pendingSelect
    if (reread) {
        if (A.changePending) watchTimerStop(); // questa rilettura parte dopo la notifica: la copre
        requestRefresh();
    }
    A.dirty = true;
    pairNavigated(pairSel); // l'avviso di uno scioglimento resta, e l'altro riquadro parte da una lista a posto
    cmpListingArrived();    // il confronto vede l'altro lato già in lettura (pairNavigated), non la cartella di prima
    if (renameLost) renameLostNotice();
}

static std::wstring joinPath(const std::wstring& dir, const wchar_t* name) {
    if (dir.empty()) return name; // unità
    if (dir.back() == L'\\') return dir + name;
    return dir + L'\\' + name;
}

// La lettera dell'unità di p, anche nella forma \\?\C:\…; 0 se non ne ha
static wchar_t pathLetter(const std::wstring& p) {
    size_t i = p.compare(0, 4, L"\\\\?\\") == 0 ? 4 : 0;
    return p.size() >= i + 2 && p[i + 1] == L':' ? p[i] : 0;
}
// \\server\… o \\?\UNC\…: di rete senza lettera
static bool pathIsUnc(const std::wstring& p) { return !pathLetter(p) && p.size() >= 2 && p[0] == L'\\' && p[1] == L'\\'; }
// Tipo dell'unità che contiene p secondo l'elenco drives (A.drives sul thread UI, o quello appena
// letto dal thread della barra laterale): \\server\… conta come rete, una lettera che non c'è come
// DRIVE_UNKNOWN. Solo testo, niente disco.
static UINT pathDriveType(const std::wstring& p, const std::vector<SideItem>& drives) {
    const wchar_t c = pathLetter(p);
    if (!c) return pathIsUnc(p) ? DRIVE_REMOTE : DRIVE_UNKNOWN;
    for (const SideItem& d : drives)
        if (d.drive && towupper(d.path[0]) == towupper(c)) return d.driveType;
    return DRIVE_UNKNOWN;
}
static bool slowDriveType(UINT t) { return t == DRIVE_REMOTE || t == DRIVE_CDROM; }

// Percorso su un'unità lenta: di rete (anche \\server\…) o ottica. Lì non si legge niente in
// background senza che l'utente lo chieda (dimensione delle cartelle), e le letture vanno dopo
// quelle locali ("Vai a", miniature, barra laterale). Decide dal tipo delle unità già noto
// (A.drives, riempito dal caricamento veloce della barra laterale): niente disco, ma solo sul thread UI.
static bool slowPath(const std::wstring& p) { return slowDriveType(pathDriveType(p, A.drives)); }
static bool appSlowPath(const std::wstring& p) { return slowPath(p); } // per l'aggiornamento (core/update.cpp)

// File solo online (OneDrive e simili): leggerne il contenuto lo scaricherebbe. Tooltip, anteprima e
// miniature devono dare la stessa risposta. 0x00400000 = RECALL_ON_DATA_ACCESS, 0x00040000 =
// RECALL_ON_OPEN (mancano negli SDK vecchi).
static bool onlineOnly(DWORD attr) { return (attr & (FILE_ATTRIBUTE_OFFLINE | 0x00400000 | 0x00040000)) != 0; }

// \\server\condivisione: sopra c'è solo \\server, che non si può elencare (niente ↑)
static bool uncShareRoot(std::wstring p) {
    while (p.size() > 2 && p.back() == L'\\') p.pop_back();
    if (p.size() < 3 || p[0] != L'\\' || p[1] != L'\\') return false;
    size_t a = p.find(L'\\', 2);
    return a != std::wstring::npos && p.find(L'\\', a + 1) == std::wstring::npos;
}

// Cartella che contiene p e nome di p lì dentro: per salire di livello, per "Apri percorso file"
// (links.cpp), per capire se un cambiamento riguarda la cartella guardata (watch) e, tramite parentPath
// (fileops.cpp), per le operazioni sui file. La radice di un'unità sta in Questo PC (parent ""). Solo testo, niente disco.
static bool parentOf(std::wstring p, std::wstring& parent, std::wstring& child) {
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    if (p.size() <= 3 && p.size() >= 2 && p[1] == L':') { // radice di un'unità → Questo PC
        parent.clear();
        child = p.substr(0, 2) + L"\\";
        return true;
    }
    size_t k = p.find_last_of(L'\\');
    if (k == std::wstring::npos) return false;
    child = p.substr(k + 1);
    parent = p.substr(0, k);
    if (parent.size() == 2 && parent[1] == L':') parent += L'\\';
    return true;
}

static void goUp() {
    if (!A.cur || A.cur->path.empty() || uncShareRoot(A.cur->path)) return;
    std::wstring parent, child;
    if (!parentOf(A.cur->path, parent, child)) return;
    // Alle cartelle di partenza del confronto il pulsante ↑ è spento (chromeEnabled); i tasti (Alt+↑, Backspace) lo dicono con
    // lo stesso avviso di navigate, senza cambiare cartella
    if (A.cmpWin && !cmpWinStays(parent)) { notice(L"Il confronto resta nelle due cartelle di partenza", true); return; }
    navigate(parent, 1, child);
}

// La voce che Indietro e Avanti chiedono. Di un cursore mai mosso, in ordine per Destinazione nessuna: l'ordine della
// scheda può essere cambiato da quando si è lasciata la cartella, e il nome porterebbe la lista via dalla cima
static std::wstring stepName(const HistStep& s) { return s.untouched && A.sortCol == COL_LINK ? std::wstring() : s.sel; }

static void goBack() {
    if (A.back.empty() || renameRefuses(renameBlocks(A.back.back().path))) return; // la voce della cronologia resta
    HistStep s = std::move(A.back.back()); A.back.pop_back();
    navigate(s.path, 2, stepName(s));
}

static void goForward() {
    if (A.fwd.empty() || renameRefuses(renameBlocks(A.fwd.back().path))) return;
    HistStep s = std::move(A.fwd.back()); A.fwd.pop_back();
    navigate(s.path, 3, stepName(s));
}

// La voce si apre come una cartella: una cartella, o uno zip (dentro uno zip, uno zip è un file: si estrae)
static bool opensAsFolder(const Listing* l, const Entry& e) {
    if (e.attr & FILE_ATTRIBUTE_DIRECTORY) return true;
    std::wstring n(l->name(e), e.nameLen);
    return !l->zipLen && zipNameEnd(n, n.size());
}

static void openSelected() {
    if (!A.cur || !cursorActs()) return;
    cursorChoose(); // chi apre una voce ci stava sopra, anche se ce l'ha portato il filtro: Indietro la ritrova
    const Entry& e = A.cur->e[A.view[A.sel]];
    std::wstring full = joinPath(A.cur->path, A.cur->name(e));
    if (renameRefuses(renameBlocks(full))) return; // Invio di nuovo, o un clic, con la rinomina ancora in corso
    if (opensAsFolder(A.cur, e)) {
        navigate(full, 1, L""); // nell'anteprima in una nuova scheda (dal PaneScope)
    } else if (A.cur->zipLen) { // un file dentro uno zip: si estrae su un thread, poi si apre (zipout.cpp)
        zipJobStart(ZJ_OPEN, { A.view[A.sel] });
    } else {
        shellOpenStart(full);
    }
}

// Dentro uno zip niente si modifica: le operazioni che scriverebbero lo dicono e non fanno niente
static bool zipReadOnly() {
    if (!A.cur || !A.cur->zipLen) return false;
    notice(L"L'archivio zip è in sola lettura", false);
    return true;
}
// Comandi della shell (Proprietà, Apri con, menu di Windows, terminale): dentro uno zip non ci sono
static bool zipNoShell() {
    if (!A.cur || !A.cur->zipLen) return false;
    notice(L"Non disponibile dentro un archivio zip", false);
    return true;
}

// Il punto sulla riga del percorso del riquadro attivo (segmenti, "›", spazio vuoto): il clic e il doppio clic la riconoscono allo stesso modo
// La riga del percorso comincia a paneX, al bordo della barra laterale: anche nel primo riquadro (rowX0, che
// arriva al bordo della finestra, è della fila di schede, sopra la barra laterale). La fascia per afferrare
// il bordo della barra, che ora arriva fin qui, è del bordo: il cursore ↔ e il clic devono dire la stessa cosa
static bool onPathBar(int x, int y) {
    return y >= A.pathY && y < A.pathY + A.topH && x >= A.paneX && x < A.rowX1 && !sidebarEdgeAt(x, y);
}

// Percorso dentro lo zip aperto (o un altro, a vista: un componente che finisce in ".zip"). Per le
// destinazioni di un trascinamento: in uno zip non si rilascia.
static bool pathInZip(const std::wstring& p) {
    if (A.cur && A.cur->zipLen && p.size() >= A.cur->zipLen && !_wcsnicmp(p.c_str(), A.cur->path.c_str(), A.cur->zipLen) &&
        (p.size() == A.cur->zipLen || p[A.cur->zipLen] == L'\\'))
        return true;
    return zipPathLike(p);
}

// %USERPROFILE%, ecc.; il testo com'è se non c'è niente da espandere. Anche dai thread
static std::wstring expandEnvVars(const std::wstring& p) {
    std::wstring o;
    return p.find(L'%') != std::wstring::npos && envExpand(p, o) ? o : p; // envExpand è di lnk.cpp
}

static std::wstring normalizePath(std::wstring p) {
    // spazi e virgolette (tipico di "Copia come percorso")
    while (!p.empty() && (p.back() == L' ' || p.back() == L'"')) p.pop_back();
    size_t a = p.find_first_not_of(L" \"");
    p = (a == std::wstring::npos) ? L"" : p.substr(a);
    p = expandEnvVars(p);
    for (auto& c : p) if (c == L'/') c = L'\\';
    while (p.size() > 3 && p.back() == L'\\') p.pop_back();
    if (p.size() == 2 && p[1] == L':') p += L'\\';
    return p;
}

// Shift: estende dall'ancora · Ctrl: sposta solo il cursore · nessuno: seleziona solo la nuova voce
static void moveCursorTo(int vi, bool shift, bool ctrl) {
    if (A.view.empty()) return;
    vi = std::max(0, std::min((int)A.view.size() - 1, vi));
    if (shift) {
        int av = viewIndexOf(A.anchor);
        if (av < 0) { av = A.sel; A.anchor = (int)A.view[A.sel]; }
        if (!ctrl) selClear();
        selRange(av, vi);
    } else if (!ctrl) {
        selOnly(vi);
    }
    cursorSet(vi);
    ensureVisible();
    A.dirty = true;
}

static void moveSel(int delta) {
    moveCursorTo(A.sel + delta, GetKeyState(VK_SHIFT) < 0, GetKeyState(VK_CONTROL) < 0);
}

// Frecce e pagine per linee, attraverso i gruppi (DESIGN, "La tabella"): del motore (core/table-rows.cpp)
static int lineStep(int vi, int dir) { return tableLineStep(A, lines(), vi, dir); }
static int pageStep(int vi, int dir, float dist) { return tablePageStep(A, lines(), vi, dir, dist); }

// ---------------------------------------------------------------------------
// Formattazione
// ---------------------------------------------------------------------------

static int fmtDate(uint64_t ft64, wchar_t* buf) {
    FILETIME ft = { (DWORD)ft64, (DWORD)(ft64 >> 32) }, lt;
    SYSTEMTIME st;
    FileTimeToLocalFileTime(&ft, &lt);
    FileTimeToSystemTime(&lt, &st);
    return _snwprintf(buf, 31, L"%02u/%02u/%04u %02u:%02u", st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
}

static int fmtSize(uint64_t b, wchar_t* buf) {
    if (b < 1024) return _snwprintf(buf, 31, L"%llu B", (unsigned long long)b);
    const wchar_t* u[] = { L"KB", L"MB", L"GB", L"TB" };
    double v = (double)b / 1024.0;
    int i = 0;
    while (v >= 1024.0 && i < 3) { v /= 1024.0; i++; }
    int n = _snwprintf(buf, 31, v < 10 ? L"%.1f %s" : L"%.0f %s", v, u[i]);
    decimalComma(buf, n);
    return n;
}

// Tipo di unità (GetDriveTypeW) con le parole di Windows: lista di Questo PC, barra laterale e
// tooltip dicono la stessa cosa
static const wchar_t* driveKind(UINT t) {
    switch (t) {
    case DRIVE_FIXED:     return L"Disco locale";
    case DRIVE_REMOVABLE: return L"Unità rimovibile";
    case DRIVE_REMOTE:    return L"Unità di rete";
    case DRIVE_CDROM:     return L"Unità ottica";
    case DRIVE_RAMDISK:   return L"Disco RAM";
    case DRIVE_NETPLACE:  return L"Percorso di rete";
    default:              return L"Unità";
    }
}
