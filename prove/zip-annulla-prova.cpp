// Prova dell'annullamento dell'estrazione da uno zip (app/z-f/zip.cpp, zInflate), senza interfaccia: un file
// scritto da certi compressori veloci è un blocco Deflate solo (lo zlib-ng di Python 3.14 con compresslevel=1), e il
// controllo di annullamento tra un blocco e l'altro non scattava mai: Esc non fermava l'estrazione, che andava fino
// in fondo. Il programma estrae il file con zipReadMem, come l'anteprima, con un annullamento che dice sì dopo il
// primo megabyte, e dice se si è fermato.
//
// Uso (da Bash, nella cartella del progetto): python -I -X utf8 prove/zip-annulla-prova.py
//   (scrive lo zip di prova, compila questo programma e lo lancia; esce con 1 se non si ferma)
// A mano: build\zip-annulla-prova.exe <zip> <voce>
#include "../app/z-f/id.h"
#include "../core/base.h"
#include "../app/z-f/messaggi.h"
#include "../core/work.h"
#include "../core/theme.h"
#include "../app/z-f/theme.h" // LOG_ZIP, ZIP_TEMP_KEEP (zip.cpp)
#include "../app/z-f/listing.cpp"
static void dirSizeFill(Listing*) {}
static void linksFind(Listing*) {}
static std::vector<NetPlace> netPlacesRead() { return {}; } // quella vera è in lnk.cpp: qui non servono i percorsi di rete
static void sortListing(const Listing*, std::vector<uint32_t>&, int, bool) {} // quella vera è in columns.cpp: qui non si ordina
#include "../app/z-f/zip.cpp"

static uint64_t g_visti = 0;    // i byte che l'annullamento ha visto passare
static bool annulla(void*) { return g_visti >= (1u << 20); }

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) { wprintf(L"Uso: zip-annulla-prova <zip> <voce>\n"); return 2; }
    const std::wstring zip = argv[1], path = zip + L"\\" + argv[2];
    std::string mem;
    uint64_t size = 0;
    // L'annullamento è chiamato a ogni controllo: i byte già estratti sono quelli di mem
    struct Ctx { std::string* m; } c{ &mem };
    auto thunk = [](void* p) { g_visti = ((Ctx*)p)->m->size(); return annulla(nullptr); };
    const ULONGLONG t0 = GetTickCount64();
    const int e = zipReadMem(path, zip.size(), (size_t)1 << 31, mem, &size, thunk, &c);
    const ULONGLONG ms = GetTickCount64() - t0;
    wprintf(L"esito %d (ZE_OK 0, ZE_CANCEL %d), estratti %llu di %llu byte in %llu ms\n", e, (int)ZE_CANCEL,
            (unsigned long long)mem.size(), (unsigned long long)size, (unsigned long long)ms);
    const bool fermato = e == ZE_CANCEL && mem.size() < size;
    wprintf(L"%s: l'estrazione di un blocco Deflate solo si ferma all'annullamento\n", fermato ? L"ok" : L"NO");
    return fermato ? 0 : 1;
}
