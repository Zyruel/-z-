// Prova dello scambio dell'exe in una cartella protetta (prompt 141): IFileOperation della shell, in
// un lotto, con il consenso di Windows (FOFX_REQUIREELEVATION), da un processo senza diritti.
//   diritti-prova riposa                       resta lì 120 s (la copia che fa da "exe in uso")
//   diritti-prova scambia <exe> <nuovo> <cartella della copia di prima> [senza-diritti]
// scambia: sposta <exe> nella cartella data con il nome "<nome dell'exe>.old.exe", poi copia <nuovo>
// al posto di <exe>, nello stesso lotto. Scrive su stdout i codici (HRESULT) di ogni passo e lo stato
// finale dei file. Con "senza-diritti" non chiede l'elevazione: serve a vedere cosa fa la shell da sola.
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\diritti-prova.cpp ole32.lib shell32.lib user32.lib'
#include <windows.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <stdio.h>
#include <string>

#ifndef FOFX_REQUIREELEVATION
#define FOFX_REQUIREELEVATION 0x10000000
#endif

// Un passo del lotto dopo l'altro: il codice di ognuno, che PerformOperations da solo non dice
struct Sink : IFileOperationProgressSink {
    LONG n = 1;
    STDMETHODIMP QueryInterface(REFIID r, void** o) override {
        if (r == IID_IUnknown || r == IID_IFileOperationProgressSink) { *o = this; return S_OK; }
        *o = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return 2; }
    STDMETHODIMP_(ULONG) Release() override { return 1; }
    STDMETHODIMP StartOperations() override { return S_OK; }
    STDMETHODIMP FinishOperations(HRESULT hr) override { wprintf(L"  fine del lotto: 0x%08lx\n", (unsigned long)hr); return S_OK; }
    STDMETHODIMP PreRenameItem(DWORD, IShellItem*, LPCWSTR) override { return S_OK; }
    STDMETHODIMP PostRenameItem(DWORD, IShellItem*, LPCWSTR, HRESULT hr, IShellItem*) override { wprintf(L"  rinomina: 0x%08lx\n", (unsigned long)hr); return S_OK; }
    STDMETHODIMP PreMoveItem(DWORD, IShellItem*, IShellItem*, LPCWSTR) override { return S_OK; }
    STDMETHODIMP PostMoveItem(DWORD, IShellItem*, IShellItem*, LPCWSTR, HRESULT hr, IShellItem*) override { wprintf(L"  sposta: 0x%08lx\n", (unsigned long)hr); return S_OK; }
    STDMETHODIMP PreCopyItem(DWORD, IShellItem*, IShellItem*, LPCWSTR) override { return S_OK; }
    STDMETHODIMP PostCopyItem(DWORD, IShellItem*, IShellItem*, LPCWSTR, HRESULT hr, IShellItem*) override { wprintf(L"  copia: 0x%08lx\n", (unsigned long)hr); return S_OK; }
    STDMETHODIMP PreDeleteItem(DWORD, IShellItem*) override { return S_OK; }
    STDMETHODIMP PostDeleteItem(DWORD, IShellItem*, HRESULT, IShellItem*) override { return S_OK; }
    STDMETHODIMP PreNewItem(DWORD, IShellItem*, LPCWSTR) override { return S_OK; }
    STDMETHODIMP PostNewItem(DWORD, IShellItem*, LPCWSTR, LPCWSTR, DWORD, HRESULT, IShellItem*) override { return S_OK; }
    STDMETHODIMP UpdateProgress(UINT, UINT) override { return S_OK; }
    STDMETHODIMP ResetTimer() override { return S_OK; }
    STDMETHODIMP PauseTimer() override { return S_OK; }
    STDMETHODIMP ResumeTimer() override { return S_OK; }
};

static std::wstring parent(const std::wstring& p) { return p.substr(0, p.find_last_of(L'\\')); }
static std::wstring leaf(const std::wstring& p) { return p.substr(p.find_last_of(L'\\') + 1); }

static void state(const wchar_t* what, const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d))
        wprintf(L"  %-10s esiste, %lu byte: %s\n", what, d.nFileSizeLow, p.c_str());
    else
        wprintf(L"  %-10s non c'è: %s\n", what, p.c_str());
}

int wmain(int argc, wchar_t** argv) {
    if (argc >= 2 && !wcscmp(argv[1], L"riposa")) { Sleep(120000); return 0; }
    if (argc < 5 || wcscmp(argv[1], L"scambia")) { wprintf(L"Uso: vedi il commento in cima a prove\\diritti-prova.cpp\n"); return 2; }
    std::wstring exe = argv[2], nuovo = argv[3], vecchiaDir = argv[4];
    bool senza = argc > 5 && !wcscmp(argv[5], L"senza-diritti");
    std::wstring oldName = leaf(exe);
    oldName = oldName.substr(0, oldName.find_last_of(L'.')) + L".old.exe";

    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    wprintf(L"CoInitializeEx: 0x%08lx\n", (unsigned long)hr);
    IFileOperation* fo = nullptr;
    hr = CoCreateInstance(CLSID_FileOperation, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&fo));
    wprintf(L"CoCreateInstance(FileOperation): 0x%08lx\n", (unsigned long)hr);
    if (FAILED(hr)) return 1;
    // Il consenso di Windows e basta: niente conferme, niente finestre d'errore della shell
    DWORD flags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT | FOFX_NOCOPYHOOKS | (senza ? 0 : FOFX_REQUIREELEVATION);
    if (argc > 6) flags = (DWORD)wcstoul(argv[6], nullptr, 16); // i flag a mano, per provare le combinazioni
    wprintf(L"flag: 0x%08lx\n", (unsigned long)flags);
    if (argc > 7) fo->SetOwnerWindow(GetDesktopWindow());
    hr = fo->SetOperationFlags(flags);
    wprintf(L"SetOperationFlags: 0x%08lx\n", (unsigned long)hr);

    IShellItem *iExe = nullptr, *iNuovo = nullptr, *iVecchia = nullptr, *iExeDir = nullptr;
    hr = SHCreateItemFromParsingName(exe.c_str(), nullptr, IID_PPV_ARGS(&iExe));
    wprintf(L"item exe: 0x%08lx\n", (unsigned long)hr);
    if (SUCCEEDED(hr)) hr = SHCreateItemFromParsingName(nuovo.c_str(), nullptr, IID_PPV_ARGS(&iNuovo));
    if (SUCCEEDED(hr)) hr = SHCreateItemFromParsingName(vecchiaDir.c_str(), nullptr, IID_PPV_ARGS(&iVecchia));
    if (SUCCEEDED(hr)) hr = SHCreateItemFromParsingName(parent(exe).c_str(), nullptr, IID_PPV_ARGS(&iExeDir));
    wprintf(L"altri item: 0x%08lx\n", (unsigned long)hr);
    if (FAILED(hr)) return 1;

    hr = fo->MoveItem(iExe, iVecchia, oldName.c_str(), nullptr);
    wprintf(L"MoveItem (in coda): 0x%08lx\n", (unsigned long)hr);
    hr = fo->CopyItem(iNuovo, iExeDir, leaf(exe).c_str(), nullptr);
    wprintf(L"CopyItem (in coda): 0x%08lx\n", (unsigned long)hr);

    Sink sink;
    DWORD cookie = 0;
    hr = fo->Advise(&sink, &cookie);
    wprintf(L"Advise: 0x%08lx\n", (unsigned long)hr);
    DWORD t0 = GetTickCount();
    hr = fo->PerformOperations();
    wprintf(L"PerformOperations: 0x%08lx dopo %lu ms%s\n", (unsigned long)hr, GetTickCount() - t0,
            hr == HRESULT_FROM_WIN32(ERROR_CANCELLED) ? L" (consenso rifiutato)" : L"");
    BOOL aborted = FALSE;
    fo->GetAnyOperationsAborted(&aborted);
    wprintf(L"operazioni interrotte: %d\n", (int)aborted);
    state(L"exe", exe);
    state(L"copia old", vecchiaDir + L"\\" + oldName);
    state(L"nuovo", nuovo);
    fo->Release();
    CoUninitialize();
    return 0;
}
