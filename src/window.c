/*
 * This code is written by DeepSeek of @ahahashiren.
 * Email: ahahashiren@outlook.com
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app.h"

static HBRUSH g_brushField;
int g_hoverHit = HIT_NONE;
int g_pressedHit = HIT_NONE;
BOOL g_trackingMouse;


static void FocusNextEdit(HWND current, BOOL backwards)
{
    int idx = -1;
    int step;
    int i;

    for (i = 0; i < EDIT_FIELD_COUNT; ++i) {
        if (g_edit[i] == current) {
            idx = i;
            break;
        }
    }
    for (step = 1; step <= EDIT_FIELD_COUNT; ++step) {
        int j = (idx + (backwards ? -step : step) + EDIT_FIELD_COUNT * 2) % EDIT_FIELD_COUNT;

        if (IsWindowEnabled(g_edit[j])) {
            SetFocus(g_edit[j]);
            SendMessageW(g_edit[j], EM_SETSEL, 0, -1);
            return;
        }
    }
    SetFocus(g_hwnd);
}


static void FocusEdgeEdit(BOOL last)
{
    int i;

    for (i = 0; i < EDIT_FIELD_COUNT; ++i) {
        int j = last ? EDIT_FIELD_COUNT - 1 - i : i;

        if (IsWindowEnabled(g_edit[j])) {
            SetFocus(g_edit[j]);
            SendMessageW(g_edit[j], EM_SETSEL, 0, -1);
            return;
        }
    }
    SetFocus(g_hwnd);
}


LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                         UINT_PTR id, DWORD_PTR refData)
{
    int field = (int)id;

    (void)refData;
    switch (msg) {
    case WM_KEYDOWN:
        if (wParam == VK_TAB) {
            FocusNextEdit(hwnd, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
            return 0;
        }
        if (wParam == VK_RETURN || wParam == VK_F6) {
            PostMessageW(GetParent(hwnd), WM_APP_TOGGLE, 0, 0);
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            SetFocus(GetParent(hwnd));
            return 0;
        }
        if (wParam == 'A' && (GetKeyState(VK_CONTROL) & 0x8000) != 0) {
            SendMessageW(hwnd, EM_SETSEL, 0, -1);
            return 0;
        }
        break;
    case WM_CHAR:
        if (field == FIELD_X || field == FIELD_Y) {
            if (wParam >= 32) {
                if (wParam == L'-') {
                    WCHAR buf[16];
                    DWORD selStart = 0;

                    GetWindowTextW(hwnd, buf, ARRAYSIZE(buf));
                    if (wcschr(buf, L'-') != NULL) {
                        return 0;
                    }
                    SendMessageW(hwnd, EM_GETSEL, (WPARAM)&selStart, 0);
                    if (selStart != 0) {
                        return 0;
                    }
                } else if (!(wParam >= L'0' && wParam <= L'9')) {
                    return 0;
                }
            }
        }
        break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        if (g_captureIndex >= 0) {
            CancelCapture();
            SetFocus(GetParent(hwnd));
            return 0;
        }
        break;
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, EditSubclassProc, id);
        break;
    default:
        break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}


static void ApplyWindowAppearance(HWND hwnd)
{
    typedef HRESULT (WINAPI *DwmSetWindowAttributeFn)(HWND, DWORD, LPCVOID, DWORD);
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    DwmSetWindowAttributeFn setAttr;

    if (dwm == NULL) {
        return;
    }
    setAttr = (DwmSetWindowAttributeFn)(void (*)(void))GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (setAttr != NULL) {
        BOOL dark = TRUE;
        DWORD corner = DWMWCP_DONOTROUND;
        COLORREF border = COL_BORDER;

        setAttr(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
        setAttr(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));
        setAttr(hwnd, DWMWA_BORDER_COLOR, &border, sizeof(border));
    }
    FreeLibrary(dwm);
}


LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        g_hwnd = hwnd;
        g_hoverHit = HIT_NONE;
        g_pressedHit = HIT_NONE;
        g_brushField = CreateSolidBrush(COL_FIELD);
        DrawCreateFonts();
        DrawReloadLogoIcon();
        UiCreateControls(hwnd);
        EngineInit();
        HotkeysInstall();
        ApplyWindowAppearance(hwnd);
        RefreshControlStates();
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;

        GetClientRect(hwnd, &rc);
        if (dc != NULL && rc.right > 0 && rc.bottom > 0) {
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);

            if (mem != NULL && bmp != NULL) {
                HGDIOBJ old = SelectObject(mem, bmp);

                DrawUi(mem, &rc);
                BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
                SelectObject(mem, old);
            }
            if (bmp != NULL) {
                DeleteObject(bmp);
            }
            if (mem != NULL) {
                DeleteDC(mem);
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_SIZE:
        InvalidateAll();
        return 0;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND ctl = (HWND)lParam;
        BOOL enabled = ctl == NULL || IsWindowEnabled(ctl) != 0;

        SetTextColor(hdc, enabled ? COL_TEXT : COL_DIM);
        SetBkColor(hdc, COL_FIELD);
        SetBkMode(hdc, OPAQUE);
        return (LRESULT)g_brushField;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);

        if (id >= IDC_EDIT_BASE && id < IDC_EDIT_BASE + EDIT_FIELD_COUNT) {
            UiOnEditCommand(id, HIWORD(wParam));
            return 0;
        }
        break;
    }

    case WM_APP_TOGGLE:
        HandleToggle();
        return 0;

    case WM_APP_KEY_CAPTURED:
        HandleCapturedKey((UINT)wParam, (UINT)LOWORD(lParam), HIWORD(lParam) != 0);
        return 0;

    case WM_APP_CAPTURE_CANCEL:
        CancelCapture();
        return 0;

    case WM_APP_CAPTURE_REJECT:
        if (g_captureIndex >= 0) {
            g_captureReject = TRUE;
            InvalidateAll();
        }
        return 0;

    case WM_TIMER:
        if (wParam == TIMER_PICK) {
            UiOnPickTimer();
            return 0;
        }
        if (wParam == TIMER_ENGINE) {
            LONG s = CurrentState();

            if (s == ENG_FINISHED || s == ENG_STOPPED || s == ENG_FAILED) {
                CleanupFinishedWorkerIfDone();
                RefreshControlStates();
            } else {
                InvalidateAll();
            }
            return 0;
        }
        break;

    case WM_DPICHANGED: {
        UINT newDpi = HIWORD(wParam);
        RECT *suggested = (RECT *)lParam;

        if (newDpi == 0) {
            newDpi = LOWORD(wParam);
        }
        if (newDpi != 0 && newDpi != g_dpi) {
            g_dpi = newDpi;
            DrawCreateFonts();
            DrawReloadLogoIcon();
            LayoutEdits();
            g_hoverHit = HIT_NONE;
            g_pressedHit = HIT_NONE;
            g_trackingMouse = FALSE;
        }
        if (suggested != NULL) {
            SetWindowPos(hwnd, NULL, suggested->left, suggested->top,
                         suggested->right - suggested->left,
                         suggested->bottom - suggested->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        InvalidateAll();
        return 0;
    }

    case WM_MOUSEMOVE: {
        int hit;

        if (!g_trackingMouse) {
            TRACKMOUSEEVENT tme;
            ZeroMemory(&tme, sizeof(tme));
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            TrackMouseEvent(&tme);
            g_trackingMouse = TRUE;
        }
        hit = HitTest(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        if (hit != g_hoverHit) {
            g_hoverHit = hit;
            InvalidateAll();
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_trackingMouse = FALSE;
        if (g_hoverHit != HIT_NONE) {
            g_hoverHit = HIT_NONE;
            InvalidateAll();
        }
        return 0;

    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(lParam);
        int y = GET_Y_LPARAM(lParam);
        int hit;

        if (g_captureIndex >= 0) {
            CancelCapture();
            SetFocus(hwnd);
            return 0;
        }

        hit = HitTest(x, y);
        SetFocus(hwnd);
        if (hit == HIT_TITLE) {
            ReleaseCapture();
            SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            return 0;
        }
        if (IsClickableHit(hit)) {
            g_hoverHit = hit;
            g_pressedHit = hit;
            SetCapture(hwnd);
            InvalidateAll();
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        int pressed = g_pressedHit;

        if (pressed != HIT_NONE) {
            int hit;

            g_pressedHit = HIT_NONE;
            if (GetCapture() == hwnd) {
                ReleaseCapture();
            }
            hit = HitTest(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            g_hoverHit = hit;
            InvalidateAll();
            if (hit == pressed) {
                OnHit(pressed);
            }
        }
        return 0;
    }

    case WM_CAPTURECHANGED:
        g_pressedHit = HIT_NONE;
        InvalidateAll();
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) {
            HWND under = (HWND)wParam;

            if (under == hwnd) {
                POINT pt;
                int hit;

                GetCursorPos(&pt);
                ScreenToClient(hwnd, &pt);
                hit = HitTest(pt.x, pt.y);
                SetCursor(LoadCursorW(NULL, IsClickableHit(hit) ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
        }
        break;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (g_captureIndex >= 0) {
            UINT scan = (UINT)MapVirtualKeyW((UINT)wParam, MAPVK_VK_TO_VSC);
            BOOL ext = (HIWORD(lParam) & KF_EXTENDED) != 0;

            HandleCapturedKey((UINT)wParam, scan, ext);
            return 0;
        }
        if (msg == WM_KEYDOWN) {
            if (wParam == VK_F6) {
                HandleToggle();
                return 0;
            }
            if (wParam == VK_TAB) {
                FocusEdgeEdit((GetKeyState(VK_SHIFT) & 0x8000) != 0);
                return 0;
            }
            if (wParam == VK_RETURN) {
                HandleToggle();
                return 0;
            }
            if (wParam == VK_ESCAPE) {
                return 0;
            }
        }
        break;

    case WM_CHAR:
        return 0;

    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE && g_captureIndex >= 0) {
            CancelCapture();
        }
        break;

    case WM_KILLFOCUS:
        if (g_captureIndex >= 0) {
            CancelCapture();
        }
        break;

    case WM_CLOSE:
        StopEngineEx(FALSE);
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        StopEngineEx(FALSE);
        HotkeysUninstall();
        EngineShutdown();
        DrawDestroyFonts();
        if (g_brushField != NULL) {
            DeleteObject(g_brushField);
            g_brushField = NULL;
        }
        g_hwnd = NULL;
        PostQuitMessage(0);
        return 0;

    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
