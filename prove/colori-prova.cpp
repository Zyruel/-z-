// Prova dei colori e delle misure della finestra scelti dall'app (core/theme.h, prompt 121): stampa
// tutti i C_* nel tema scuro e nel chiaro, e WINDOW_*, NOTICE_*, con l'id.h di un'app. Si confrontano
// le stampe di prima e di dopo la modifica: con l'id.h di [z]f e di [z]t devono essere uguali.
// Con -DPROVA_APP (un'app fuori dalla suite) l'id.h di prova cambia accento, selezione, errore, la
// finestra e l'avviso d'errore: le righe che cambiano sono quelle dell'app e i tre derivati
// (C_MARQUEE, C_SEL_EDGE_PARENT, C_ACCENT_60) la seguono.
// Compilare (da PowerShell o Bash, nella cartella del progetto; l'exe va in build\). L'id.h dell'app si
// trova con /I sulla sua cartella:
//   cmd //c '.\build.bat prova prove\colori-prova.cpp /Iapp\z-f'
//   cmd //c '.\build.bat prova prove\colori-prova.cpp /DPROVA_APP'  (l'id.h di prova è qui sotto)
// Uso: build\colori-prova.exe   (stampa su stdout, una riga per colore: nome, scuro, chiaro)
// Per il prima, la stessa prova in una copia di core/ al commit precedente (git archive).
#ifdef PROVA_APP
#define ZF_VERSION L"0.0.0"
#define ZF_NAME L"[z] prova colori"
#define ZF_FILE L"z-colori-prova"
#define ZF_REPO L"Zyruel/-z-"
#define ZF_TAG L"z-colori-prova-v"
#define ZF_TAG_OLD ZF_TAG
#define ZF_TAG_RELEASE ZF_TAG
#define ZF_ID L"z-colori-prova"
#define ZF_LOG_NAME L"z-colori-prova-log.txt"
// (Uguale per metà a quella di motore-minimo.cpp con /DPROVA_COLORI_APP, che ha in più C_SEL_HOVER per
// la riga sotto il mouse: due programmi di prova indipendenti, il minimo non include questo file.)
// Un'altra identità: accento verde, selezione verdastra, errore arancione; finestra più larga,
// minima più grande, avviso d'errore di 6 s
#define ZF_COLORS_APP(X) \
    X(C_ACCENT,   rgba(0x3d, 0xd6, 0x8c),        rgba(0x0a, 0x7d, 0x4c)) \
    X(C_SEL,      rgba(0x1c, 0x4a, 0x38),        rgba(0xcc, 0xf0, 0xdf)) \
    X(C_SEL_EDGE, rgba(0x3d, 0xd6, 0x8c),        rgba(0x0a, 0x7d, 0x4c)) \
    X(C_ERR,      rgba(0xff, 0x9a, 0x3c),        rgba(0xb3, 0x5a, 0x00))
#define ZF_WINDOW_W 1280
#define ZF_WINDOW_H 760
#define ZF_WINDOW_MIN_W 560
#define ZF_WINDOW_MIN_H 320
#define ZF_NOTICE_ERROR 6000
#else
#include "id.h"
#endif

#include "../core/base.h"
#include "../core/theme.h"

static void stampa(const char* nome, uint32_t scuro, uint32_t chiaro) {
    printf("%-18s %08x %08x\n", nome, scuro, chiaro);
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    // I valori dei due temi, uno dopo l'altro; i nomi dalla tabella del motore
    struct Riga { const char* nome; uint32_t* c; uint32_t v[2]; };
    std::vector<Riga> righe;
#define X(name, dark, light) righe.push_back({#name, &name, {0, 0}});
    ZF_COLORS(X)
#undef X
    // I derivati: nel motore di prima stavano nella tabella, in quello di dopo sono calcolati
    bool inTabella = false;
    for (auto& r : righe) if (!strcmp(r.nome, "C_MARQUEE")) inTabella = true;
    if (!inTabella) {
        righe.push_back({"C_MARQUEE", &C_MARQUEE, {0, 0}});
        righe.push_back({"C_SEL_EDGE_PARENT", &C_SEL_EDGE_PARENT, {0, 0}});
        righe.push_back({"C_ACCENT_60", &C_ACCENT_60, {0, 0}});
    }
    for (int t = 0; t < 2; t++) {
        themeColors(t == 1);
        for (auto& r : righe) r.v[t] = *r.c;
    }
    for (auto& r : righe) stampa(r.nome, r.v[0], r.v[1]);
    printf("WINDOW %g %g min %g %g\n", ui::WINDOW_W, ui::WINDOW_H, ui::WINDOW_MIN_W, ui::WINDOW_MIN_H);
    printf("NOTICE info %d errore %d\n", ui::NOTICE_INFO, ui::NOTICE_ERROR);
    return 0;
}
