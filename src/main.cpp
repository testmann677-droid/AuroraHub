// Infinity — entry point, window, main loop. Window class "InfiniteMacro", title "Infinity".
#include "app.h"
#include "desktop_test.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include <windowsx.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <string>
#include <thread>
#include <functional>
#include <cstdio>

static App g_app;

static bool g_lightPump = false;
void desk_set_light_pump(bool on) { g_lightPump = on; }
bool desk_light_pump() { return g_lightPump; }

void app_begin_capture(App& app, int bindIdx) {
    app.capturing = bindIdx;
    app.captureCode = -2;
    app.openDropdown = -1;
}

void app_save_profile(App& app) {
    profiles_save(app, app.activeProfile);
    config_save(app);
}

void app_apply_hud_window(App& app) {
    HWND hwnd = app.hwnd;
    if (!hwnd) return;
    if (app.menuOpen) {
        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        ex &= ~(LONG_PTR)(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE);
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
        int w = app.cfg.winW > 0 ? app.cfg.winW : 1280;
        int h = app.cfg.winH > 0 ? app.cfg.winH : 820;
        int x = app.cfg.winX >= 0 ? (int)app.cfg.winX : (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
        int y = app.cfg.winY >= 0 ? (int)app.cfg.winY : (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
        SetWindowPos(hwnd, HWND_NOTOPMOST, x, y, w, h, SWP_SHOWWINDOW);
        SetForegroundWindow(hwnd);
        SetFocus(hwnd);
        if (app.gfx) gfx_resize(app.gfx, w, h);
    } else {
        if (app.gfx && gfx_composed(app.gfx)) {
            int vx = GetSystemMetrics(SM_XVIRTUALSCREEN), vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
            int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN), vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
            LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
            ex |= WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_LAYERED | WS_EX_TOPMOST;
            SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
            SetWindowPos(hwnd, HWND_TOPMOST, vx, vy, vw, vh, SWP_NOACTIVATE | SWP_SHOWWINDOW);
            if (app.gfx) gfx_resize(app.gfx, vw, vh);
        } else {
            ShowWindow(hwnd, SW_HIDE);
        }
        app.capturing = -1;
        app.openDropdown = -1;
    }
    app.search.clear();
    app.focusSearch = false;
}

void app_set_menu_open(App& app, bool open) {
    if (app.menuOpen == open) return;
    app.menuOpen = open;
    app.menuPopupOpen = false;
    app_apply_hud_window(app);
    if (open) config_save(app);
}

void app_toggle_menu(App& app) { app_set_menu_open(app, !app.menuOpen); }

static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    App& app = g_app;
    switch (msg) {
    case WM_NCHITTEST: {
        if (!app.menuOpen) return HTTRANSPARENT;
        POINT p{ GET_X_LPARAM(l), GET_Y_LPARAM(l) };
        ScreenToClient(hwnd, &p);
        RECT rc; GetClientRect(hwnd, &rc);
        const int b = 6;
        bool left = p.x < b, right = p.x >= rc.right - b, top = p.y < b, bottom = p.y >= rc.bottom - b;
        if (top && left) return HTTOPLEFT;
        if (top && right) return HTTOPRIGHT;
        if (bottom && left) return HTBOTTOMLEFT;
        if (bottom && right) return HTBOTTOMRIGHT;
        if (left) return HTLEFT;
        if (right) return HTRIGHT;
        if (top) return HTTOP;
        if (bottom) return HTBOTTOM;
        return HTCLIENT;
    }
    case WM_SIZE:
        if (app.menuOpen && w != SIZE_MINIMIZED) { app.cfg.winW = LOWORD(l); app.cfg.winH = HIWORD(l); }
        return 0;
    case WM_MOVE:
        if (app.menuOpen) {
            RECT rc; GetWindowRect(hwnd, &rc);
            app.cfg.winX = rc.left; app.cfg.winY = rc.top;
        }
        return 0;
    case WM_APP_TOGGLE: engine_toggle_running(app); return 0;
    case WM_APP_MENU: app_toggle_menu(app); return 0;
    case WM_APP_PANIC: engine_set_running(app, false); return 0;
    case 0x8002: // second instance asked us to come back
        if (!app.menuOpen) app_set_menu_open(app, true);
        ShowWindow(hwnd, SW_SHOW);
        SetForegroundWindow(hwnd);
        return 0;
    case WM_CLOSE: DestroyWindow(hwnd); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    default: break;
    }
    return DefWindowProcW(hwnd, msg, w, l);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    bool desktopTest = false;
    std::wstring desktopDir = L"desktop_test";
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv) {
        for (int i = 1; i < argc; ++i) {
            if (wcscmp(argv[i], L"--selftest") == 0) { LocalFree(argv); return selftest_run(); }
            if (wcscmp(argv[i], L"--screenshots") == 0) {
                std::wstring dir = (i + 1 < argc) ? argv[i + 1] : L"screenshots";
                LocalFree(argv);
                return capture_run(dir);
            }
            if (wcscmp(argv[i], L"--desktop-test") == 0) {
                desktopTest = true;
                if (i + 1 < argc) desktopDir = argv[++i];
            }
        }
        LocalFree(argv);
    }

    ImGui_ImplWin32_EnableDpiAwareness();

    HANDLE mutex = CreateMutexW(nullptr, FALSE, L"Local\\MacrosImGui");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND old = FindWindowW(L"InfiniteMacro", nullptr);
        if (old) PostMessageW(old, 0x8002, 0, 0);
        CloseHandle(mutex);
        return 0;
    }

    App& app = g_app;
    config_defaults(app.cfg, app.feats, app.binds, app.menuKey);
    engine_init(app.eng, &app, false);
    if (desktopTest) {
        // Real-window test: clean defaults, normal window centered with the desktop visible around it.
        app.cfg.tutorial = -1; app.cfg.gate = 1; app.cfg.sound = false; app.cfg.hideCapture = false;
        app.cfg.hud.watermark = app.cfg.hud.list = app.cfg.hud.keys = app.cfg.hud.mouse = app.cfg.hud.ribbon = true;
        int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
        int dw = sw - 80, dh = sh - 120;
        if (dw > 1280) dw = 1280;
        if (dh > 900) dh = 900;
        if (dw < 640) dw = sw;
        if (dh < 480) dh = sh;
        app.cfg.winW = dw; app.cfg.winH = dh;
        app.cfg.winX = (sw - dw) / 2; app.cfg.winY = (sh - dh) / 2;
    } else {
        config_load(app);
    }
    sound_build();
    app.startMs = engine_now_ms();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
    if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = L"InfiniteMacro";
    if (!RegisterClassExW(&wc)) {
        MessageBoxW(nullptr, L"Could not create the window.", L"Infinity", MB_ICONERROR);
        return 1;
    }

    int w = app.cfg.winW > 0 ? app.cfg.winW : 1280;
    int h = app.cfg.winH > 0 ? app.cfg.winH : 820;
    int x = app.cfg.winX >= 0 ? (int)app.cfg.winX : (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = app.cfg.winY >= 0 ? (int)app.cfg.winY : (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hwnd = CreateWindowExW(WS_EX_APPWINDOW | WS_EX_NOREDIRECTIONBITMAP, L"InfiniteMacro", L"Infinity",
                                WS_POPUP | WS_THICKFRAME, x, y, w, h, nullptr, nullptr, hInst, nullptr);
    if (!hwnd) {
        MessageBoxW(nullptr, L"Could not create the window.", L"Infinity", MB_ICONERROR);
        return 1;
    }
    app.hwnd = hwnd;

    Gfx* g = nullptr;
    std::string err;
    if (!gfx_init(g, hwnd, w, h, false, &err)) {
        std::wstring werr(err.begin(), err.end());
        MessageBoxW(hwnd, werr.c_str(), L"Infinity", MB_ICONERROR);
        return 1;
    }
    app.gfx = g;
    app.width = w; app.height = h;

    ui_init(app);

    if (!engine_install_hooks(app)) {
        MessageBoxW(hwnd, L"Windows refused the keyboard and mouse hooks.", L"Infinity", MB_ICONWARNING);
    }
    engine_start_thread(app.eng);
    assist_start(app);

    if (app.cfg.tutorial >= 0 && app.cfg.tutorial <= 5) app.tutorialStep = app.cfg.tutorial;

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    if (desktopTest) {
        std::thread(desktop_test_run, std::ref(app), desktopDir).detach();
    }

    MSG msg{};
    bool quit = false;
    while (!quit) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { quit = true; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (quit) break;
        // Real-desktop test: while test input is injected, do not draw the HUD so hook callbacks are answered at once.
        // The first time the menu opens again (screenshots), normal drawing resumes.
        if (desktopTest && g_lightPump) {
            if (app.menuOpen) g_lightPump = false;
            else { Sleep(2); continue; }
        }
        RECT rc; GetClientRect(hwnd, &rc);
        int cw = rc.right - rc.left, ch = rc.bottom - rc.top;
        if (cw <= 0 || ch <= 0) { Sleep(8); continue; }
        gfx_resize(g, cw, ch);
        app.width = cw; app.height = ch;
        app.now = engine_now_ms() - app.startMs;

        gfx_ui_frame_begin(g, cw, ch);
        if (!app.menuOpen) {
            hud_draw(app, (float)cw, (float)ch);
            gfx_frame(g, app, false, 0.0f);
        } else {
            ui_draw(app);
            gfx_frame(g, app, true, 1.0f);
        }
        gfx_present(g);
        Sleep(0);
    }

    assist_stop();
    engine_remove_hooks();
    engine_shutdown(app.eng);
    config_save(app);
    gfx_shutdown(g);
    if (IsWindow(hwnd)) DestroyWindow(hwnd);
    if (mutex) CloseHandle(mutex);
    return desktopTest ? desktop_test_exit_code() : 0;
}
