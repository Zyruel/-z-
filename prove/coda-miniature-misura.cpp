// Misura a parte di thQueuesTakeBack (thumbs.cpp) con le code miste: il tempo sotto THS.lock, cioè
// quanto i thread delle miniature aspettano mentre il thread UI si riprende le sue richieste.
// thSync lo chiama a ogni cambio delle voci visibili (ogni riga di scorrimento in Icone).
// Casi, tutti in una coda sola (il caso peggiore: di solito sono divise tra le code):
//  - una finestra sola, tutte da riprendere: lo scambio;
//  - due finestre in Icone, metà a testa: la coda si conta e si ricostruisce;
//  - una finestra con lista e anteprima in Icone, riprese quelle della lista;
//  - poche da riprendere tra molte delle altre finestre.
// ThumbReq e il ciclo sotto il lock sono copiati da thumbs.cpp (le chiavi lunghe come percorsi
// veri, oltre la stringa corta in linea). Per ogni caso: mediana e massimo di 200 giri, in µs.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\coda-miniature-misura.cpp'
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string>
#include <vector>
#include <deque>
#include <memory>
#include <algorithm>

static double freq;
static double nowMs() { LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1000.0 / freq; }

struct WinLive { volatile LONG64 thLatest[2] = {}; };

// --- da thumbs.cpp ----------------------------------------------------------------------------
struct ThumbReq {
    std::wstring key, dir, name;
    uint32_t attr = 0;
    int client = 0;
    int box = 0, src = 0;
    bool icon = false, image = false, local = true;
    bool drive = false;
    bool slowDrive = false;
    bool inZip = false;
    uint64_t gen = 0, sizeGen = 0;
    HWND hwnd = nullptr;
    std::shared_ptr<WinLive> live;
};

// Il corpo sotto il lock di thQueuesTakeBack, per una coda
static void takeBack(std::deque<ThumbReq>& q, std::deque<ThumbReq>& old, const WinLive* me, int client) {
    auto mine = [&](const ThumbReq& r) { return r.live.get() == me && (client < 0 || r.client == client); };
    size_t n = (size_t)std::count_if(q.begin(), q.end(), mine);
    if (n == 0) return;
    if (n == q.size()) { old.swap(q); return; }
    std::deque<ThumbReq> keep;
    for (ThumbReq& r : q) (mine(r) ? old : keep).push_back(std::move(r));
    q.swap(keep);
}
// ----------------------------------------------------------------------------------------------

// La proposta: le riprese in un vector riservato una volta, le altre compattate sul posto (solo
// spostamenti, nessuna allocazione per voce; la deque di MSVC ne fa una per elemento grande)
static void takeBack2(std::deque<ThumbReq>& q, std::deque<ThumbReq>& all, std::vector<ThumbReq>& some, const WinLive* me, int client) {
    auto mine = [&](const ThumbReq& r) { return r.live.get() == me && (client < 0 || r.client == client); };
    size_t n = (size_t)std::count_if(q.begin(), q.end(), mine);
    if (n == 0) return;
    if (n == q.size()) { all.swap(q); return; }
    some.reserve(n);
    size_t w = 0;
    for (size_t i = 0; i < q.size(); i++) {
        if (mine(q[i])) some.push_back(std::move(q[i]));
        else { if (w != i) q[w] = std::move(q[i]); w++; }
    }
    q.erase(q.begin() + (ptrdiff_t)w, q.end());
}

static ThumbReq req(int i, const std::shared_ptr<WinLive>& live, int client) {
    ThumbReq r;
    r.dir = L"C:\\Users\\utente\\Pictures\\Viaggio in montagna 2025";
    r.name = L"IMG_20250612_" + std::to_wstring(100000 + i) + L".jpg";
    r.key = r.dir + L"\\" + r.name + L"|96";
    r.client = client;
    r.box = 96;
    r.image = true;
    r.live = live;
    return r;
}

// liste: quante liste della stessa finestra si dividono le "altre" (con altraLista; i riquadri, prompt 042)
struct Caso { const char* nome; int mie, altre; bool altraLista; int liste = 1; };

int main() {
    LARGE_INTEGER f; QueryPerformanceFrequency(&f); freq = (double)f.QuadPart;
    auto me = std::make_shared<WinLive>(), other = std::make_shared<WinLive>();
    Caso casi[] = {
        { "una finestra, tutte sue (scambio)", 3000, 0, false },
        { "due finestre, 1000 + 1000", 1000, 1000, false },
        { "due finestre, 3000 + 3000", 3000, 3000, false },
        { "due finestre, 6000 + 6000", 6000, 6000, false },
        { "lista e anteprima, 3000 + 3000", 3000, 3000, true },
        { "4 riquadri, 1000 a lista", 1000, 3000, true, 3 },
        { "4 riquadri, 3000 a lista", 3000, 9000, true, 3 },
        { "poche sue: 50 tra 6000 altre", 50, 6000, false },
        { "nessuna sua: 6000 altre (solo il conto)", 0, 6000, false },
    };
    printf("%-44s %21s %21s\n", "caso", "com'era: med / max", "proposta: med / max");
    for (const Caso& c : casi) {
        std::vector<double> t, t2;
        for (int giro = 0; giro < 200; giro++) {
            std::deque<ThumbReq> q, old, q2, all;
            std::vector<ThumbReq> some;
            // Mescolate come arrivano: le due finestre (o liste) chiedono a turno, a blocchi di righe
            int a = 0, b = 0;
            while (a < c.mie || b < c.altre) {
                for (int k = 0; k < 40 && a < c.mie; k++, a++) q.push_back(req(a, me, 0));
                for (int k = 0; k < 40 && b < c.altre; k++, b++)
                    q.push_back(c.altraLista ? req(100000 + b, me, 1 + b % c.liste) : req(100000 + b, other, 0));
            }
            q2 = q;
            // Le due versioni a turno per prime: la seconda troverebbe i dati più caldi nella cache
            auto prima = [&] { double t0 = nowMs(); takeBack(q, old, me.get(), 0); t.push_back((nowMs() - t0) * 1000.0); };
            auto dopo = [&] { double t0 = nowMs(); takeBack2(q2, all, some, me.get(), 0); t2.push_back((nowMs() - t0) * 1000.0); };
            if (giro % 2) { prima(); dopo(); } else { dopo(); prima(); }
            // Stesse richieste, nello stesso ordine, da tutte e due le parti
            bool same = q.size() == q2.size() && old.size() == all.size() + some.size();
            for (size_t i = 0; same && i < q.size(); i++) same = q[i].key == q2[i].key;
            for (size_t i = 0; same && i < old.size(); i++) same = old[i].key == (all.empty() ? some[i].key : all[i].key);
            if (!same || (int)old.size() != c.mie || (int)q.size() != c.altre) { printf("conti sbagliati in \"%s\"\n", c.nome); return 1; }
        }
        std::sort(t.begin(), t.end());
        std::sort(t2.begin(), t2.end());
        printf("%-44s %8.0f / %6.0f µs %8.0f / %6.0f µs\n", c.nome, t[t.size() / 2], t.back(), t2[t2.size() / 2], t2.back());
    }
    return 0;
}
