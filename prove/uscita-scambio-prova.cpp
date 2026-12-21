// Prova (prompt 158): chiudere l'ultima finestra durante lo scambio dell'exe di un aggiornamento (fileops.cpp: closeDeferred,
// closeIfIdle, appUpdateSwapEnded), col codice vero di [z]f e il motore vero (updSwapRunning, lo stato U). Lo scambio vero
// vuole il consenso di Windows, che nessuno clicca qui: lo stato di uno scambio in corso lo mette la prova (U.st = UP_ADMIN e
// U.running, con il lock, come updAdminStart) e lo finisce come updFinish (U.running falso), poi chiama il richiamo che il
// motore manda a ogni finestra (appUpdateSwapEnded). La finestra è una vera (nascosta, di una classe di sistema): si vede se
// closeDeferred la nasconde e se closeIfIdle la distrugge. Verifica:
//   1. nessuno scambio, niente in corso: WM_CLOSE passa (closeDeferred falso), la finestra non è in attesa;
//   2. scambio in corso, ultima finestra: closeDeferred vero, la finestra è nascosta e in attesa (closePending), non distrutta;
//      closeIfIdle durante lo scambio non la distrugge; a scambio finito il richiamo la distrugge;
//   3. un controllo in corso (U.running con UP_CHECKING) non è uno scambio: non si aspetta;
//   4. scambio in corso ma non l'ultima finestra (due finestre aperte): la finestra si chiude subito;
//   5. scambio finito con UI.restartOnExit vero (un riavvio ha trovato la finestra in attesa): il richiamo la distrugge lo stesso,
//      e senza finestra in attesa (restartOnExit senza closePending) non fa niente;
//   6. operazioni sui file e scambio insieme: a scambio finito resta in attesa finché le operazioni non finiscono;
//   7. uno scambio che finisce prima del WM_CLOSE (richiamo senza finestra in attesa): niente;
//   8. due finestre che chiudono insieme con lo scambio in corso (due finestre aperte, le due decisioni una dopo l'altra, come
//      due thread): esce una sola, l'altra aspetta; con una nascosta in attesa e una che chiude, esce la seconda; a
//      prenotazione finita (winsLeft) il conto torna a zero.
// Esce con 0 se tutto torna.
//
// Compilare e eseguire (da Bash, nella cartella del progetto; da una cartella sua, per il registro dei rallentamenti):
//   cmd //c '.\build.bat prova prove\uscita-scambio-prova.cpp /Ibuild'
//   mkdir -p build/misura && cp build/uscita-scambio-prova.exe build/misura/ && build/misura/uscita-scambio-prova.exe

#define ZF_NO_MAIN
#include "../app/z-f/z-f.cpp"
#include <cstdio>

static int g_fail = 0;
static void check(bool ok, const char* what) {
    printf("%s  %s\n", ok ? "ok    " : "FALLITA", what);
    if (!ok) g_fail++;
}

// Lo scambio in corso, come lo mette updAdminStart: UP_ADMIN con U.running (e finito: running falso, l'esito è altro)
static void swapSet(bool running, UpdState st = UP_ADMIN) {
    AcquireSRWLockExclusive(&g_updLock);
    U.st = st;
    U.running = running;
    ReleaseSRWLockExclusive(&g_updLock);
}

// Una finestra nuova per ogni caso: nascosta (WS_POPUP senza WS_VISIBLE) ma viva, con lo stato di [z]f già creato
static HWND newWindow() {
    HWND h = CreateWindowExW(0, L"STATIC", L"prova", WS_POPUP | WS_VISIBLE, 0, 0, 10, 10, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    A.hwnd = h;
    A.closePending = false;
    A.leaving = false;
    InterlockedExchange(&g_winsLeaving, 0);
    UI.restartOnExit = false;
    return h;
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    wchar_t exe[MAX_PATH];
    DWORD en = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    while (en && exe[en - 1] != L'\\') en--;
    SetEnvironmentVariableW(L"APPDATA", (std::wstring(exe, en) + L"non-c-e").c_str()); // niente scritture nei dati veri
    winStateNew();
    UH.running = false;
    UH.busy = false;
    InterlockedExchange64(&g_winsState, 1);

    // 1. Niente in corso
    swapSet(false, UP_IDLE);
    HWND h = newWindow();
    check(!updSwapRunning(), "1. nessuno scambio: updSwapRunning falso");
    check(!closeDeferred(), "1. WM_CLOSE passa (closeDeferred falso)");
    check(!A.closePending && IsWindowVisible(h), "1. la finestra non è in attesa e si vede");
    DestroyWindow(h);

    // 2. Scambio in corso, ultima finestra
    swapSet(true);
    h = newWindow();
    check(updSwapRunning(), "2. scambio in corso: updSwapRunning vero");
    check(closeDeferred(), "2. WM_CLOSE con lo scambio in corso: closeDeferred vero (la finestra aspetta)");
    check(A.closePending && !IsWindowVisible(h) && IsWindow(h), "2. la finestra è nascosta e in attesa, non distrutta");
    closeIfIdle();
    check(IsWindow(h), "2. closeIfIdle durante lo scambio non la distrugge");
    swapSet(false); // lo scambio è finito (riuscito o no): U.running falso, poi il richiamo
    appUpdateSwapEnded();
    check(!IsWindow(h), "2. a scambio finito il richiamo (appUpdateSwapEnded) la distrugge");
    if (IsWindow(h)) DestroyWindow(h);
    winHidden(false);

    // 3. Un controllo in corso non è uno scambio
    swapSet(true, UP_CHECKING);
    h = newWindow();
    check(!updSwapRunning(), "3. un controllo (UP_CHECKING con running) non è uno scambio");
    check(!closeDeferred(), "3. WM_CLOSE passa durante un controllo");
    DestroyWindow(h);

    // 4. Scambio in corso, ma ci sono altre finestre: questa si chiude subito (il processo resta)
    swapSet(true);
    InterlockedExchange64(&g_winsState, 2);
    h = newWindow();
    check(!closeDeferred(), "4. con un'altra finestra aperta WM_CLOSE passa anche con lo scambio in corso");
    check(!A.closePending && IsWindowVisible(h), "4. la finestra non è in attesa");
    DestroyWindow(h);
    InterlockedExchange64(&g_winsState, 1);

    // 5. Scambio finito con UI.restartOnExit: la finestra in attesa si richiude lo stesso
    swapSet(true);
    h = newWindow();
    check(closeDeferred() && A.closePending, "5. la finestra aspetta lo scambio");
    UI.restartOnExit = true; // intanto un riavvio l'ha trovata in attesa
    swapSet(false);
    appUpdateSwapEnded();
    check(!IsWindow(h), "5. con UI.restartOnExit la finestra in attesa si richiude a scambio finito");
    UI.restartOnExit = false;
    if (IsWindow(h)) DestroyWindow(h);
    winHidden(false);
    h = newWindow(); // restartOnExit senza finestra in attesa: il richiamo non fa niente
    UI.restartOnExit = true;
    appUpdateSwapEnded();
    check(IsWindow(h) && IsWindowVisible(h), "5. senza finestra in attesa il richiamo non la tocca");
    UI.restartOnExit = false;
    DestroyWindow(h);

    // 6. Operazioni sui file e scambio insieme
    swapSet(true);
    UH.busy = true;
    h = newWindow();
    check(closeDeferred(), "6. operazioni e scambio: la finestra aspetta");
    swapSet(false);
    appUpdateSwapEnded();
    check(IsWindow(h), "6. scambio finito ma le operazioni no: resta in attesa");
    UH.busy = false;
    closeIfIdle();
    check(!IsWindow(h), "6. finite anche le operazioni: closeIfIdle la distrugge");
    if (IsWindow(h)) DestroyWindow(h);
    winHidden(false);

    // 7. Il richiamo senza una finestra in attesa non fa niente
    swapSet(false);
    h = newWindow();
    appUpdateSwapEnded();
    check(IsWindow(h) && IsWindowVisible(h) && !A.closePending, "7. richiamo con la finestra aperta e non in attesa: niente");
    DestroyWindow(h);

    // 8. Due finestre che chiudono insieme, scambio in corso: il primo WM_CLOSE prenota l'uscita, il secondo vede che
    // resterebbe senza compagne e aspetta. Le due finestre sono simulate in sequenza (un solo A, un solo thread): la
    // prova dice che la seconda vede la prenotazione della prima, non la concorrenza vera (da provare a mano, da-verificare.md)
    swapSet(true);
    InterlockedExchange64(&g_winsState, 2);
    HWND h1 = newWindow();
    check(!closeDeferred() && A.leaving && g_winsLeaving == 1, "8. la prima finestra che chiude esce e prenota l'uscita");
    bool leaving1 = A.leaving;                      // lo stato della prima finestra (qui un thread solo: A è uno)
    A.leaving = false;                              // la seconda finestra, un altro thread con il suo A
    HWND h2 = CreateWindowExW(0, L"STATIC", L"prova2", WS_POPUP | WS_VISIBLE, 0, 0, 10, 10, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    A.hwnd = h2;
    A.closePending = false;
    check(closeDeferred() && A.closePending && !A.leaving, "8. la seconda, con la prima già in uscita, aspetta lo scambio");
    check(g_winsLeaving == 1, "8. e non lascia una prenotazione");
    // La prima comincia a chiudere (WM_DESTROY): winsClosingState e winsLeft, come fa input.cpp
    bool shown = false;
    A.hwnd = h1;
    A.leaving = leaving1;
    check(!winsClosingState(false, shown), "8. winsClosing: la prima non è l'ultima (l'altra aspetta)");
    winsLeft();
    check(g_winsLeaving == 0 && !A.leaving, "8. winsLeft: la prenotazione finisce con la chiusura");
    DestroyWindow(h1);
    // Lo scambio finisce: la seconda, ora unica, si richiude
    A.hwnd = h2;
    A.closePending = true;
    swapSet(false);
    appUpdateSwapEnded();
    check(!IsWindow(h2), "8. a scambio finito la seconda si richiude");
    if (IsWindow(h2)) DestroyWindow(h2);
    winHidden(false);
    InterlockedExchange64(&g_winsState, 1);
    // Una nascosta in attesa (conta come aperta) e una che chiude: quella che chiude esce, la nascosta tiene il processo
    swapSet(true);
    InterlockedExchange64(&g_winsState, 2 + WINS_HID);
    h = newWindow();
    check(!closeDeferred() && A.leaving, "8. con una nascosta in attesa la finestra che chiude esce");
    DestroyWindow(h);
    A.leaving = false;
    InterlockedExchange(&g_winsLeaving, 0);
    InterlockedExchange64(&g_winsState, 1);
    swapSet(false);

    // 9. Una nascosta in attesa e una visibile che finiscono insieme: chi esce vede il conto dopo la sua uscita, in un'operazione
    // sola (g_winsState: se fossero due contatori letti uno dopo l'altro, il secondo vedrebbe il conto sfasato)
    InterlockedExchange64(&g_winsState, 2 + WINS_HID);
    check(!winsClosingState(true, shown) && !shown, "9. la nascosta esce per prima: resta la visibile, non è l'ultima né l'ultima visibile");
    check(winsClosingState(false, shown) && shown, "9. poi la visibile: ultima del processo e ultima visibile");
    InterlockedExchange64(&g_winsState, 2 + WINS_HID);
    check(!winsClosingState(false, shown) && shown, "9. la visibile esce per prima: resta la nascosta, nessuna visibile");
    check(winsClosingState(true, shown) && shown, "9. poi la nascosta: ultima del processo");
    InterlockedExchange64(&g_winsState, 1);

    printf("%s\n", g_fail ? "QUALCOSA NON VA" : "tutto bene");
    ExitProcess(g_fail ? 1 : 0);
}
