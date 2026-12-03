// Quanto costa un oggetto thread_local con costruttore, come sarebbe App (prompt 032, passo 6).
// Compilare (MSVC):  cmd //c '.\build.bat prova prove\tls-prova.cpp'
//   e con /DSOLO_PUNTATORE per la variante che tiene in thread_local solo un puntatore.
// Compilare (zig):   zig c++ -target x86_64-windows-gnu -O2 -std=c++17 prove/tls-prova.cpp -o build/tls-prova-zig.exe
// Uso: build\tls-prova.exe
// Stampa quante volte l'oggetto è costruito e distrutto da 64 thread che non lo usano e da 64 che
// lo usano, e il tempo medio per creare e chiudere un thread (2000 thread, uno alla volta). Con MSVC
// l'inizializzazione dinamica dei thread_local potrebbe girare all'avvio di ogni thread (callback
// TLS), compresi i thread della shell e di COM; con clang/zig al primo uso. Qui si vede quale.
#include <windows.h>
#include <cstdio>
#include <string>
#include <vector>
#include <unordered_map>

static volatile LONG g_ctors = 0, g_dtors = 0;

// Simile ad App: vettori, stringhe, una mappa e qualche KB di numeri
struct Big {
    std::vector<int> v = std::vector<int>(1);
    std::wstring s;
    std::unordered_map<std::wstring, int> m;
    double nums[512] = {};
    Big() { InterlockedIncrement(&g_ctors); }
    ~Big() { InterlockedIncrement(&g_dtors); }
};

#ifdef SOLO_PUNTATORE
static thread_local Big* t_big = nullptr; // inizializzazione costante: niente costruttore per thread
static Big& big() { if (!t_big) t_big = new Big; return *t_big; }
#else
static thread_local Big t_big;
static Big& big() { return t_big; }
#endif

static DWORD WINAPI idle(void*) { return 0; }
static DWORD WINAPI touch(void*) { big().nums[0] += 1; return 0; }

static void run(LPTHREAD_START_ROUTINE f, int n) {
    for (int i = 0; i < n; i++) {
        HANDLE h = CreateThread(nullptr, 0, f, nullptr, 0, nullptr);
        WaitForSingleObject(h, INFINITE);
        CloseHandle(h);
    }
}

int main() {
#ifdef SOLO_PUNTATORE
    const char* kind = "puntatore thread_local";
#else
    const char* kind = "oggetto thread_local";
#endif
    printf("%s, sizeof(Big) = %zu\n", kind, sizeof(Big));
    LONG c0 = g_ctors, d0 = g_dtors;
    run(idle, 64);
    printf("64 thread che non lo usano: costruito %ld, distrutto %ld\n", g_ctors - c0, g_dtors - d0);
    c0 = g_ctors; d0 = g_dtors;
    run(touch, 64);
    printf("64 thread che lo usano:     costruito %ld, distrutto %ld\n", g_ctors - c0, g_dtors - d0);
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    run(idle, 200); // riscaldamento
    QueryPerformanceCounter(&a);
    run(idle, 2000);
    QueryPerformanceCounter(&b);
    printf("creare e chiudere un thread che non lo usa: %.1f us\n", (double)(b.QuadPart - a.QuadPart) * 1e6 / f.QuadPart / 2000);
    return 0;
}
