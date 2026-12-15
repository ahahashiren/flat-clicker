/*
 * This code is written by DeepSeek of @ahahashiren.
 * Email: ahahashiren@outlook.com
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app.h"

HINSTANCE g_inst;
HWND g_hwnd;
UINT g_dpi = 96;


static void EnableDpiAwareness(void)
{
    typedef BOOL (WINAPI *SetProcessDpiAwarenessContextFn)(HANDLE);
    HMODULE user32 = GetModuleHandleW(L"user32.dll");

    if (user32 != NULL) {
        SetProcessDpiAwarenessContextFn setCtx =
            (SetProcessDpiAwarenessContextFn)(void (*)(void))GetProcAddress(
                user32, "SetProcessDpiAwarenessContext");

        if (setCtx != NULL) {
            /* DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 == (HANDLE)-4 */
            if (setCtx((HANDLE)-4)) {
                return;
            }
        }
    }
    SetProcessDPIAware();
}


static UINT QueryInitialDpi(void)
{
    typedef UINT (WINAPI *GetDpiForSystemFn)(void);
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    UINT dpi = 0;

    if (user32 != NULL) {
        GetDpiForSystemFn getDpi =
            (GetDpiForSystemFn)(void (*)(void))GetProcAddress(user32, "GetDpiForSystem");

        if (getDpi != NULL) {
            dpi = getDpi();
        }
    }
    if (dpi == 0) {
        HDC dc = GetDC(NULL);
        if (dc != NULL) {
            dpi = (UINT)GetDeviceCaps(dc, LOGPIXELSX);
            ReleaseDC(NULL, dc);
        }
    }
    if (dpi < 72 || dpi > 480) {
        dpi = 96;
    }
    return dpi;
}


int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR cmdLine, int nCmdShow)
{
    WNDCLASSEXW wc;
    HANDLE mutex;
    RECT work;
    int winW;
    int winH;
    int winX;
    int winY;
    HWND hwnd;
    MSG msg;
    INITCOMMONCONTROLSEX icc;

    (void)hPrevInstance;
    (void)cmdLine;

    g_inst = hInstance;
    EnableDpiAwareness();
    g_dpi = QueryInitialDpi();
    DrawPickFontFaces();

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);
    timeBeginPeriod(1);

    mutex = CreateMutexW(NULL, TRUE, L"Local\\FlatClicker.SingleInstance.v1");
    if (mutex != NULL && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(APP_CLASS, NULL);
        if (existing != NULL) {
            ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        CloseHandle(mutex);
        timeEndPeriod(1);
        return 0;
    }

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_DROPSHADOW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP));
    wc.hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                   GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
                                   LR_DEFAULTCOLOR);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = APP_CLASS;

    if (!RegisterClassExW(&wc)) {
        MessageBoxW(NULL, L"无法注册窗口类。", APP_TITLE, MB_ICONERROR | MB_OK);
        if (mutex != NULL) {
            CloseHandle(mutex);
        }
        timeEndPeriod(1);
        return 1;
    }

    winW = Px(APP_W);
    winH = Px(APP_H);
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    winX = work.left + (work.right - work.left - winW) / 2;
    winY = work.top + (work.bottom - work.top - winH) / 2;
    if (winX < work.left) {
        winX = work.left;
    }
    if (winY < work.top) {
        winY = work.top;
    }

    hwnd = CreateWindowExW(WS_EX_APPWINDOW, APP_CLASS, APP_TITLE,
                           WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU | WS_CLIPCHILDREN,
                           winX, winY, winW, winH, NULL, NULL, hInstance, NULL);
    if (hwnd == NULL) {
        MessageBoxW(NULL, L"无法创建程序窗口。", APP_TITLE, MB_ICONERROR | MB_OK);
        if (mutex != NULL) {
            CloseHandle(mutex);
        }
        timeEndPeriod(1);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow == SW_SHOWDEFAULT ? SW_SHOW : nCmdShow);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (mutex != NULL) {
        ReleaseMutex(mutex);
        CloseHandle(mutex);
    }
    timeEndPeriod(1);
    return (int)msg.wParam;
}
