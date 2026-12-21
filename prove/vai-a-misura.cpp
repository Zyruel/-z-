// Misura a parte della ricerca di "Vai a" (goto.cpp) nel caso peggiore, con il codice vero: la unity
// build intera di [z]f senza wWinMain (ZF_NO_MAIN, come tabella-misura.cpp) e `gotoSearchFuzzy` di
// goto.cpp, che gira sullo stato della finestra (GT) riempito qui con le cartelle da cercare (quelle vere
// le legge `readSubfolders`, con le nascoste, come la lettura dell'app).
// Domanda: ogni cartella che arriva dal thread rifà tutta la ricerca (onGotoDir → gotoSearch):
// conviene raggrupparle?
//  - sintetico: 30 cartelle attive con 3000 sottocartelle ciascuna (DIR_MAX), 90.000 nomi;
//  - reale: le cartelle che "Vai a" leggerebbe ora (preferiti e 20 recenti di %APPDATA%\z-f, che si
//    leggono soltanto: la prova non scrive niente).
// Per ogni ricerca: il tempo con tutte le cartelle, e la somma delle ricerche rifatte mentre le
// cartelle arrivano una alla volta (come onGotoDir).
// Non misura il resto di gotoSearch (la verifica «file o comando», le voci in memoria): è la parte che
// cresce con le sottocartelle, e l'unica che il thread dell'interfaccia rifà a ogni cartella arrivata.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\vai-a-misura.cpp /Ibuild'
// Eseguire da una cartella sua, perché il registro dei rallentamenti va accanto all'exe e non deve
// finire in build\z-f-log.txt:
//   mkdir -p build/misura && cp build/vai-a-misura.exe build/misura/ && build/misura/vai-a-misura.exe
// Prima e dopo un cambio a goto.cpp: l'exe di prima in build/misura/vai-a-misura-prima.exe.
// Il rumore di questo PC è a due livelli: lo stesso exe dà 0,35 o 0,7 ms nel caso reale (24 cartelle, 3337
// nomi) da una esecuzione all'altra, e un exe contro l'altro si confronta solo con più esecuzioni di ognuno
// (19/12/2026: la copia del 26/11 e il codice vero davano entrambi 0,35 e 0,7 ms, in esecuzioni diverse).
#define ZF_NO_MAIN
#include "../app/z-f/z-f.cpp"
#include <cstdio>
#include <random>

static std::vector<GoActive> g_vmAll; // le cartelle da cercare, nell'ordine in cui "arrivano"

// Una cartella con queste sottocartelle, come la lascia onGotoDir: piegate, al massimo DIR_MAX; hidden
// (come lo dà readSubfolders) vuoto: nessuna nascosta
static void vmAddDir(const std::wstring& path, std::vector<std::wstring> names, std::vector<uint8_t> hidden = {}) {
    GoDir d;
    d.path = path;
    foldText(path, d.fold);
    if ((int)names.size() > gotolim::DIR_MAX) names.resize(gotolim::DIR_MAX);
    hidden.resize(names.size(), 0);
    for (size_t i = 0; i < names.size(); i++) {
        d.folds.emplace_back();
        foldText(names[i], d.folds.back());
        d.hidden.push_back(hidden[i]);
        d.names.push_back(std::move(names[i]));
    }
    d.ok = true;
    GT.dirs.push_back(std::move(d));
    g_vmAll.push_back({ (int)GT.dirs.size() - 1, 0 });
}

static void vmClear() {
    GT.dirs.clear();
    g_vmAll.clear();
}

static std::vector<std::wstring> vmReadLines(const wchar_t* file, size_t max) {
    std::vector<std::wstring> out;
    wchar_t p[MAX_PATH];
    GetEnvironmentVariableW(L"APPDATA", p, MAX_PATH);
    std::wstring f = std::wstring(p) + L"\\z-f\\" + file;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, f.c_str(), L"rb") || !fp) return out;
    std::string s;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) s.append(buf, n);
    fclose(fp);
    size_t a = 0;
    while (a < s.size() && out.size() < max) {
        size_t b = s.find('\n', a);
        if (b == std::string::npos) b = s.size();
        std::string l = s.substr(a, b - a);
        a = b + 1;
        size_t t = l.find('\t');
        if (t != std::string::npos) l.resize(t);
        while (!l.empty() && (l.back() == '\r')) l.pop_back();
        if (l.empty()) continue;
        int wn = MultiByteToWideChar(CP_UTF8, 0, l.c_str(), (int)l.size(), nullptr, 0);
        std::wstring w(wn, 0);
        MultiByteToWideChar(CP_UTF8, 0, l.c_str(), (int)l.size(), &w[0], wn);
        out.push_back(w);
    }
    return out;
}

// La ricerca del testo sulle prime `active` cartelle: il codice vero, senza il resto di gotoSearch
static void vmSearch(const std::wstring& text, int active) {
    GT.res.clear();
    GT.active.assign(g_vmAll.begin(), g_vmAll.begin() + active);
    gotoSearchFuzzy(text);
}

static void vmRun(const wchar_t* title, const std::vector<const wchar_t*>& queries) {
    size_t total = 0;
    for (const GoActive& a : g_vmAll) total += GT.dirs[a.dir].names.size();
    wprintf(L"%s: %d cartelle, %zu nomi\n", title, (int)g_vmAll.size(), total);
    for (const wchar_t* qq : queries) {
        double best = 1e9, worst = 0;
        for (int rep = 0; rep < 5; rep++) {
            double t0 = nowMs();
            vmSearch(qq, (int)g_vmAll.size());
            double d = nowMs() - t0;
            best = std::min(best, d);
            worst = std::max(worst, d);
        }
        double sum = 0, maxStep = 0;
        for (int k = 1; k <= (int)g_vmAll.size(); k++) { // le cartelle arrivano una alla volta
            double t0 = nowMs();
            vmSearch(qq, k);
            double d = nowMs() - t0;
            sum += d;
            maxStep = std::max(maxStep, d);
        }
        wprintf(L"  \"%s\": tutte %.2f ms (peggiore %.2f), %zu risultati; arrivo una alla volta: somma %.1f ms, passo peggiore %.2f ms\n",
                qq, best, worst, GT.res.size(), sum, maxStep);
    }
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0); // ExitProcess non svuota il buffer
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpcFreq = (double)f.QuadPart;
    winStateNew(); // lo stato della finestra senza la finestra: GT è del thread
    std::vector<const wchar_t*> queries = { L"a", L"e", L"foto", L"users", L"utente", L"users\\utente", L"progetti 2024", L"zzqx" };

    // Sintetico: nomi plausibili da parole comuni, percorsi sotto C:\Users\utente (le lettere di
    // "users" e "utente" sono tutte nel percorso: ogni sottocartella passa al confronto col percorso)
    const wchar_t* words[] = { L"Foto", L"Documenti", L"Progetti", L"lavoro", L"vacanze", L"2024", L"2025", L"backup",
                               L"Musica", L"video", L"archivio", L"clienti", L"Fatture", L"src", L"build", L"test",
                               L"Nuova cartella", L"old", L"copia", L"bozze", L"scansioni", L"Mare", L"Roma", L"progetto" };
    std::mt19937 rng(7);
    for (int d = 0; d < 30; d++) {
        std::vector<std::wstring> names;
        for (int i = 0; i < gotolim::DIR_MAX; i++) {
            std::wstring n = words[rng() % 24];
            n += L' ';
            n += words[rng() % 24];
            n += L' ';
            n += std::to_wstring(rng() % 10000);
            names.push_back(n);
        }
        vmAddDir(L"C:\\Users\\utente\\Documents\\Archivio\\cartella " + std::to_wstring(d), std::move(names));
    }
    vmRun(L"sintetico (caso peggiore)", queries);

    vmClear();
    std::vector<std::wstring> paths = vmReadLines(L"preferiti.txt", 1000);
    for (const std::wstring& p : vmReadLines(L"recenti.txt", 20)) paths.push_back(p); // già in ordine di rango
    for (const std::wstring& p : paths) {
        std::vector<std::wstring> names;
        std::vector<uint8_t> hidden;
        readSubfolders(p, names, hidden); // una cartella che non si legge resta senza voci
        vmAddDir(p, std::move(names), std::move(hidden));
    }
    vmRun(L"reale (preferiti e 20 recenti di questo PC)", queries);
    // L'uscita senza distruttori: lo stato della finestra è del thread e il runtime lo distruggerebbe
    // in un ordine che [z]f non prevede (come tabella-misura.cpp)
    ExitProcess(0);
}
