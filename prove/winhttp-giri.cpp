// Un GET WinHTTP ripetuto contro il server di prova degli aggiornamenti (prove\aggiornamenti-prova.py), con
// la stessa sequenza di httpGet (core/update.cpp): per ogni giro dice quale chiamata fallisce e con che
// codice (12030 = ERROR_WINHTTP_CONNECTION_ERROR). Serve a capire se il 12030 viene dal server di prova o dal
// client, senza z-f-dev. Le varianti: proxy come il sistema (come l'app) o nessuno; una sessione WinHTTP nuova
// a ogni giro (come l'app) o una sola per tutti.
//
// Compilare (da Bash, nella cartella del progetto; l'exe va in build\):
//   cmd //c '.\build.bat prova prove\winhttp-giri.cpp winhttp.lib'
// Uso: build\winhttp-giri.exe <url> [giri, predefinito 100] [proxy|senza] [nuova|unica] [riprova]
// "riprova": un 12030 prima della risposta si ripete una volta con una connessione nuova (come httpGet)
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <winhttp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <map>

static const wchar_t* kStep[] = { L"ok", L"WinHttpOpen", L"WinHttpConnect", L"WinHttpSendRequest", L"WinHttpReceiveResponse",
                                  L"WinHttpQueryHeaders", L"WinHttpQueryDataAvailable", L"WinHttpReadData", L"stato non 200" };

// 0 se è andata, altrimenti il numero della chiamata (kStep); code è GetLastError
static int once(HINTERNET s, const std::wstring& host, INTERNET_PORT port, const std::wstring& path, bool secure, DWORD* code) {
    *code = 0;
    HINTERNET c = WinHttpConnect(s, host.c_str(), port, 0);
    if (!c) { *code = GetLastError(); return 2; }
    HINTERNET r = WinHttpOpenRequest(c, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
    int step = 0;
    DWORD status = 0, sz = sizeof(status);
    if (!r) { *code = GetLastError(); step = 2; }
    else if (!WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) { *code = GetLastError(); step = 3; }
    else if (!WinHttpReceiveResponse(r, nullptr)) { *code = GetLastError(); step = 4; }
    else if (!WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX)) { *code = GetLastError(); step = 5; }
    else if (status != 200) { *code = status; step = 8; }
    else for (;;) {
        DWORD avail = 0, got = 0;
        if (!WinHttpQueryDataAvailable(r, &avail)) { *code = GetLastError(); step = 6; break; }
        if (!avail) break;
        std::string buf(avail, 0);
        if (!WinHttpReadData(r, &buf[0], avail, &got)) { *code = GetLastError(); step = 7; break; }
    }
    if (r) WinHttpCloseHandle(r);
    WinHttpCloseHandle(c);
    return step;
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) { wprintf(L"Uso: winhttp-giri <url> [giri] [proxy|senza] [nuova|unica] [riprova]\n"); return 1; }
    std::wstring url = argv[1];
    int n = argc > 2 ? _wtoi(argv[2]) : 100;
    bool proxy = !(argc > 3 && !wcscmp(argv[3], L"senza"));
    bool nuova = !(argc > 4 && !wcscmp(argv[4], L"unica"));
    bool riprova = argc > 5 && !wcscmp(argv[5], L"riprova");
    int ripetuti = 0;
    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);
    uc.dwSchemeLength = uc.dwHostNameLength = uc.dwUrlPathLength = uc.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) { wprintf(L"indirizzo non valido\n"); return 1; }
    bool secure = uc.nScheme == INTERNET_SCHEME_HTTPS;
    std::wstring host(uc.lpszHostName, uc.dwHostNameLength);
    std::wstring path = std::wstring(uc.lpszUrlPath, uc.dwUrlPathLength) + std::wstring(uc.lpszExtraInfo, uc.dwExtraInfoLength);
    DWORD access = proxy ? WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY : WINHTTP_ACCESS_TYPE_NO_PROXY;
    auto open = [&]() {
        HINTERNET s = WinHttpOpen(L"winhttp-giri", access, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (s) WinHttpSetTimeouts(s, 10000, 10000, 10000, 10000);
        return s;
    };
    HINTERNET shared = nuova ? nullptr : open();
    std::map<std::pair<int, DWORD>, int> fails;
    double slowest = 0;
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    for (int i = 0; i < n; i++) {
        HINTERNET s = nuova ? open() : shared;
        if (!s) { fails[{ 1, GetLastError() }]++; continue; }
        DWORD code = 0;
        QueryPerformanceCounter(&a);
        int step = once(s, host, uc.nPort, path, secure, &code);
        if (riprova && step >= 3 && step <= 5 && code == ERROR_WINHTTP_CONNECTION_ERROR) { ripetuti++; step = once(s, host, uc.nPort, path, secure, &code); }
        QueryPerformanceCounter(&b);
        double ms = (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart;
        if (ms > slowest) slowest = ms;
        if (step) { fails[{ step, code }]++; wprintf(L"giro %d: %s, codice %lu, %.1f ms\n", i + 1, kStep[step], (unsigned long)code, ms); }
        if (nuova) WinHttpCloseHandle(s);
    }
    int bad = 0;
    for (auto& kv : fails) bad += kv.second;
    wprintf(L"%d giri (%s, sessione %s%s): %d falliti, %d ripetuti, il più lento %.1f ms\n", n, proxy ? L"proxy di sistema" : L"senza proxy",
            nuova ? L"nuova a ogni giro" : L"unica", riprova ? L", con una ripetizione" : L"", bad, ripetuti, slowest);
    for (auto& kv : fails) wprintf(L"  %s, codice %lu: %d volte\n", kStep[kv.first.first], (unsigned long)kv.first.second, kv.second);
    return bad ? 2 : 0;
}
