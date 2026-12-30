// Quanto costa, per il menu a comparsa, avere la nostra ombra invece di quella di Windows (prompt 139),
// e che cosa si vede davvero intorno alla finestra. Quattro modi, ognuno in un processo nuovo come
// --menu=:
//   classe  com'era il menu prima del prompt 139: CS_DROPSHADOW e gli angoli di DWM
//   niente  senza CS_DROPSHADOW (resta ciò che DWM mette da sé)
//   strati  come "niente", più una finestrella sotto (WS_EX_LAYERED, UpdateLayeredWindow) con l'ombra
//   comp    una finestra sola, più grande del margine dell'ombra, con la swapchain trasparente
//           (DirectComposition: carica dcomp.dll)
// Misure: dalla creazione del processo al primo frame a schermo (Present e DwmFlush), la memoria privata
// e i pixel a destra e sotto il pannello, su un fondo bianco fatto da qui (si legge solo quello).
// La finestra di fondo compare in basso a destra per circa un secondo, senza prendere il fuoco.
//
// Compilare (da Bash, nella cartella del progetto):
//   cmd //c '.\build.bat prova prove\ombra-menu-misura.cpp user32.lib gdi32.lib d3d11.lib dxgi.lib'
// Uso: build\ombra-menu-misura.exe classe|niente|strati|comp [pixel] [warp|hw]
//   senza "pixel" solo tempo e memoria, con la finestra fuori dallo schermo (niente da vedere)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <psapi.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

static double sinceProc() {
    FILETIME cr, ex, kr, us, now;
    GetProcessTimes(GetCurrentProcess(), &cr, &ex, &kr, &us);
    GetSystemTimePreciseAsFileTime(&now);
    return (((ULARGE_INTEGER&)now).QuadPart - ((ULARGE_INTEGER&)cr).QuadPart) / 10000.0;
}

static HMODULE g_dwm;
typedef HRESULT(WINAPI* PFN_Attr)(HWND, DWORD, LPCVOID, DWORD);
typedef HRESULT(WINAPI* PFN_Flush)();

static void corners(HWND h, DWORD pref) {
    PFN_Attr set = (PFN_Attr)GetProcAddress(g_dwm, "DwmSetWindowAttribute");
    set(h, 33, &pref, sizeof(pref));
    DWORD none = 0xFFFFFFFE;
    set(h, 34, &none, sizeof(none));
}

// L'ombra di drawPanel: un rettangolo arrotondato nero con l'alfa di C_SHADOW (tema scuro), 1 px di antialiasing
static void shadowWindow(HWND hwnd, int x, int y, int w, int h, float r) {
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(mem, bmp);
    DWORD* p = (DWORD*)bits;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            float qx = fabsf(i + 0.5f - w * 0.5f) - w * 0.5f + r, qy = fabsf(j + 0.5f - h * 0.5f) - h * 0.5f + r;
            float d = hypotf(qx > 0 ? qx : 0, qy > 0 ? qy : 0) + (qx > qy ? (qx < 0 ? qx : 0) : (qy < 0 ? qy : 0)) - r;
            float a = 0.5f - d;
            a = a < 0 ? 0 : a > 1 ? 1 : a;
            p[(size_t)j * w + i] = (DWORD)(a * 90 + 0.5f) << 24; // nero premoltiplicato
        }
    POINT dst = { x, y }, src = { 0, 0 };
    SIZE sz = { w, h };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(hwnd, screen, &dst, &sz, mem, &src, 0, &bf, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

int wmain(int argc, wchar_t** argv) {
    const wchar_t* mode = argc >= 2 ? argv[1] : L"classe";
    bool pixel = false, hw = false;
    for (int i = 2; i < argc; i++) {
        if (!wcscmp(argv[i], L"pixel")) pixel = true;
        if (!wcscmp(argv[i], L"hw")) hw = true;
    }
    bool classe = !wcscmp(mode, L"classe"), strati = !wcsncmp(mode, L"strati", 6), comp = !wcscmp(mode, L"comp");
    // Come togliere l'ombra di DWM sotto la nostra: "-nc" spegne il suo disegno del bordo, "-quadri" gli angoli
    bool nc = !!wcsstr(mode, L"-nc"), quadri = !!wcsstr(mode, L"-quadri");
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (pixel) { // a schermo solo se non c'è niente a tutto schermo
        typedef HRESULT(WINAPI* PFN)(int*);
        HMODULE sh = LoadLibraryW(L"shell32.dll");
        PFN state = (PFN)GetProcAddress(sh, "SHQueryUserNotificationState");
        int s = 0;
        if (state && SUCCEEDED(state(&s)) && (s == 2 || s == 3 || s == 4)) { printf("schermo occupato (%d), niente pixel\n", s); return 2; }
    }
    g_dwm = LoadLibraryW(L"dwmapi.dll");
    PFN_Flush flush = (PFN_Flush)GetProcAddress(g_dwm, "DwmFlush");

    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = inst;
    wc.lpszClassName = L"z-ombra-fondo";
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    RegisterClassW(&wc);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"z-ombra-menu";
    wc.style = classe ? CS_DROPSHADOW : 0;
    RegisterClassW(&wc);
    wc.style = 0;
    wc.lpszClassName = L"z-ombra-sotto";
    RegisterClassW(&wc);

    const int W = 280, H = 420, PAD = 80;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = pixel ? wa.right - W - PAD : -32000, y = pixel ? wa.bottom - H - PAD : -32000;
    HWND back = nullptr;
    if (pixel) {
        back = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"z-ombra-fondo", L"", WS_POPUP,
                               x - PAD, y - PAD, W + PAD * 2, H + PAD * 2, nullptr, nullptr, inst, nullptr);
        ShowWindow(back, SW_SHOWNA);
        UpdateWindow(back);
        flush();
    }
    double tStart = sinceProc();
    PROCESS_MEMORY_COUNTERS_EX m0 = { sizeof(m0) };
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&m0, sizeof(m0));

    float scale = GetDpiForSystem() / 96.0f;
    int sx = (int)lroundf(2 * scale), sy = (int)lroundf(3 * scale); // ui::SHADOW_X, SHADOW_Y
    float r = 8 * scale;                                            // ui::R_M
    int ww = comp ? W + sx : W, wh = comp ? H + sy : H;
    HWND hwnd = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | (comp ? WS_EX_NOREDIRECTIONBITMAP : 0),
                                L"z-ombra-menu", L"", WS_POPUP, x, y, ww, wh, nullptr, nullptr, inst, nullptr);
    corners(hwnd, comp || quadri ? 1 : 2); // 1: non arrotondare (gli angoli li disegna il pannello), 2: arrotonda
    if (nc) {
        DWORD off = 1; // DWMWA_NCRENDERING_POLICY = DWMNCRP_DISABLED
        ((PFN_Attr)GetProcAddress(g_dwm, "DwmSetWindowAttribute"))(hwnd, 2, &off, sizeof(off));
    }

    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    if (FAILED(D3D11CreateDevice(nullptr, hw ? D3D_DRIVER_TYPE_HARDWARE : D3D_DRIVER_TYPE_WARP, nullptr,
                                 D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &dev, nullptr, &ctx))) return 1;
    IDXGIDevice* dxdev = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIFactory2* factory = nullptr;
    dev->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxdev);
    dxdev->GetAdapter(&adapter);
    adapter->GetParent(__uuidof(IDXGIFactory2), (void**)&factory);
    DXGI_SWAP_CHAIN_DESC1 sd = {};
    sd.Width = ww;
    sd.Height = wh;
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* sc = nullptr;
    if (comp) {
        sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        sd.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        if (FAILED(factory->CreateSwapChainForComposition(dev, &sd, nullptr, &sc))) return 1;
        HMODULE dc = LoadLibraryW(L"dcomp.dll");
        typedef HRESULT(WINAPI* PFN)(IDXGIDevice*, REFIID, void**);
        PFN create = (PFN)GetProcAddress(dc, "DCompositionCreateDevice");
        IDCompositionDevice* dcd = nullptr;
        IDCompositionTarget* target = nullptr;
        IDCompositionVisual* visual = nullptr;
        if (!create || FAILED(create(dxdev, __uuidof(IDCompositionDevice), (void**)&dcd))) return 1;
        dcd->CreateTargetForHwnd(hwnd, TRUE, &target);
        dcd->CreateVisual(&visual);
        visual->SetContent(sc);
        target->SetRoot(visual);
        dcd->Commit();
    } else if (FAILED(factory->CreateSwapChainForHwnd(dev, hwnd, &sd, nullptr, nullptr, &sc))) return 1;

    ID3D11Texture2D* bb = nullptr;
    sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    ID3D11RenderTargetView* rtv = nullptr;
    dev->CreateRenderTargetView(bb, nullptr, &rtv);
    float panel[4] = { 0.17f, 0.18f, 0.20f, 1 };
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    if (comp) {
        // Il pannello e la sua ombra con gli angoli vivi: qui contano costo e posto, non la forma
        ID3D11DeviceContext1* ctx1 = nullptr;
        ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), (void**)&ctx1);
        float clear[4] = { 0, 0, 0, 0 }, shade[4] = { 0, 0, 0, 90 / 255.0f };
        ctx->ClearRenderTargetView(rtv, clear);
        D3D11_RECT rs = { sx, sy, sx + W, sy + H }, rp = { 0, 0, W, H };
        ctx1->ClearView(rtv, shade, &rs, 1);
        ctx1->ClearView(rtv, panel, &rp, 1);
        ctx1->Release();
    } else ctx->ClearRenderTargetView(rtv, panel);
    sc->Present(0, 0);

    HWND under = nullptr;
    if (strati) {
        under = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
                                L"z-ombra-sotto", L"", WS_POPUP, x + sx, y + sy, W, H, nullptr, nullptr, inst, nullptr);
        shadowWindow(under, x + sx, y + sy, W, H, r);
    }
    ShowWindow(hwnd, SW_SHOWNA);
    if (under) SetWindowPos(under, hwnd, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    flush();
    double tShown = sinceProc();
    PROCESS_MEMORY_COUNTERS_EX m1 = { sizeof(m1) };
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&m1, sizeof(m1));
    printf("%ls %s  primo frame %.1f ms (dal processo), %.1f dalla finestra  memoria privata %.1f MB (+%.1f)\n",
           mode, hw ? "hw" : "warp", tShown, tShown - tStart, m1.PrivateUsage / 1048576.0, (m1.PrivateUsage - m0.PrivateUsage) / 1048576.0);

    if (pixel) {
        for (double end = sinceProc() + 700; sinceProc() < end;) { // lasciare a DWM l'ombra e gli angoli
            MSG q;
            while (PeekMessageW(&q, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&q);
            Sleep(10);
        }
        HDC screen = GetDC(nullptr);
        // Il grigio (0-255, il bianco del fondo è 255) appena fuori dal pannello: a destra a metà altezza, sotto a metà larghezza
        printf("  destra:");
        for (int d = 0; d < 12; d++) printf(" %d", GetRValue(GetPixel(screen, x + W + d, y + H / 2)));
        printf("\n  sotto: ");
        for (int d = 0; d < 12; d++) printf(" %d", GetRValue(GetPixel(screen, x + W / 2, y + H + d)));
        printf("\n  sinistra:");
        for (int d = 1; d <= 6; d++) printf(" %d", GetRValue(GetPixel(screen, x - d, y + H / 2)));
        // La diagonale dall'angolo in alto a sinistra: se è arrotondato, i primi pixel non sono del pannello
        printf("\n  angolo:");
        for (int d = 0; d < 8; d++) printf(" %d", GetRValue(GetPixel(screen, x + d, y + d)));
        printf("\n");
        ReleaseDC(nullptr, screen);
    }
    return 0; // il processo finisce: le finestre e il device se ne vanno con lui
}
