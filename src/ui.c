/*
 * This code is written by DeepSeek of @ahahashiren.
 * Email: ahahashiren@outlook.com
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app.h"

static const int kEditLimits[EDIT_FIELD_COUNT] = { 9, 7, 4, 6, 6 };
const int kPresetValues[4] = { 10, 50, 100, 500 };
const int kPresetHits[4] = { HIT_PRESET_10, HIT_PRESET_50, HIT_PRESET_100, HIT_PRESET_500 };
const WCHAR *const kPresetLabels[4] = { L"10", L"50", L"100", L"500" };

HWND g_edit[EDIT_FIELD_COUNT];
Config g_cfg;
int g_errorField = -1;
WCHAR g_errorMsg[192];
int g_focusField = -1;
BOOL g_pickActive;
ULONGLONG g_pickEnd;


int Px(int v)
{
    return MulDiv(v, (int)g_dpi, 96);
}


RECT Rc(int x, int y, int w, int h)
{
    RECT r;
    r.left = Px(x);
    r.top = Px(y);
    r.right = Px(x + w);
    r.bottom = Px(y + h);
    return r;
}


BOOL InRect(const RECT *r, int x, int y)
{
    return x >= r->left && x < r->right && y >= r->top && y < r->bottom;
}


void InvalidateAll(void)
{
    if (g_hwnd != NULL) {
        InvalidateRect(g_hwnd, NULL, FALSE);
    }
}


void ClearError(void)
{
    g_errorField = -1;
    g_errorMsg[0] = L'\0';
}


void CancelPick(BOOL redraw)
{
    if (!g_pickActive) {
        return;
    }
    g_pickActive = FALSE;
    if (g_hwnd != NULL) {
        KillTimer(g_hwnd, TIMER_PICK);
        if (redraw) {
            InvalidateAll();
        }
    }
}


static void SetError(int field, const WCHAR *msg)
{
    g_errorField = field;
    StringCchCopyW(g_errorMsg, ARRAYSIZE(g_errorMsg), msg);

    if (field >= 0 && field < EDIT_FIELD_COUNT && g_edit[field] != NULL &&
        IsWindowEnabled(g_edit[field])) {
        SetFocus(g_edit[field]);
        SendMessageW(g_edit[field], EM_SETSEL, 0, -1);
    } else if (g_hwnd != NULL) {
        SetFocus(g_hwnd);
    }
    InvalidateAll();
}


RECT RectTab(int index)
{
    return Rc(24 + index * 340, 68, 332, 46);
}


RECT RectModePanel(void)
{
    return Rc(24, 126, 672, 230);
}


RECT RectParamsPanel(void)
{
    return Rc(24, 368, 672, 140);
}


RECT RectMouseBtn(int index)
{
    return Rc(42 + index * 215, 168, 206, 50);
}


RECT RectPosBtn(int index)
{
    return Rc(42 + index * 154, 272, 146, 50);
}


RECT RectReadPos(void)
{
    return Rc(556, 272, 122, 50);
}


RECT RectKeyTile(int index)
{
    int col = index % 3;
    int row = index / 3;
    return Rc(42 + col * (204 + 12), 168 + row * (56 + 8), 204, 56);
}


RECT RectKeyClearAt(int index)
{
    RECT s = RectKeyTile(index);
    RECT r;
    r.right = s.right - Px(9);
    r.left = r.right - Px(36);
    r.top = s.top + Px(5);
    r.bottom = r.top + Px(18);
    return r;
}


RECT RectSeqStrip(void)
{
    return Rc(42, 298, 636, 42);
}


RECT RectChip(int index)
{
    return Rc(484 + index * 50, 378, 44, 24);
}


RECT RectStartBtn(void)
{
    return Rc(484, 528, 212, 68);
}


RECT RectFieldBox(int field)
{
    RECT empty;
    SetRectEmpty(&empty);
    if (field >= FIELD_COUNT && field <= FIELD_DELAY) {
        return Rc(42 + field * (204 + 12), 412, 204, 82);
    }
    if (field == FIELD_X) {
        return Rc(356, 272, 92, 50);
    }
    if (field == FIELD_Y) {
        return Rc(456, 272, 92, 50);
    }
    return empty;
}


RECT RectFieldEdit(int field)
{
    RECT b = RectFieldBox(field);
    RECT r;

    if (field >= FIELD_COUNT && field <= FIELD_DELAY) {
        r.left = b.left + Px(12);
        r.top = b.top + Px(36);
        r.right = b.right - Px(64);
        r.bottom = b.bottom - Px(10);
    } else {
        r.left = b.left + Px(24);
        r.top = b.top + Px(8);
        r.right = b.right - Px(8);
        r.bottom = b.bottom - Px(8);
    }
    return r;
}


RECT RectFieldUnit(int field)
{
    RECT b = RectFieldBox(field);
    RECT r;
    r.left = b.right - Px(62);
    r.right = b.right - Px(12);
    r.top = b.top + Px(34);
    r.bottom = b.bottom - Px(10);
    return r;
}


BOOL ControlsLocked(void)
{
    return IsActiveState(CurrentState());
}


BOOL FieldIsEnabled(int field)
{
    if (ControlsLocked()) {
        return FALSE;
    }
    if (field == FIELD_X || field == FIELD_Y) {
        return g_cfg.mode == MODE_MOUSE && g_cfg.fixedPos;
    }
    return TRUE;
}


static BOOL ParseIntText(const WCHAR *s, int *out)
{
    BOOL neg = FALSE;
    BOOL haveDigit = FALSE;
    LONGLONG acc = 0;

    while (*s == L' ' || *s == L'\t') {
        ++s;
    }
    if (*s == L'-' || *s == L'+') {
        neg = (*s == L'-');
        ++s;
    }
    while (*s >= L'0' && *s <= L'9') {
        haveDigit = TRUE;
        acc = acc * 10 + (*s - L'0');
        if (acc > 2147483648LL) {
            return FALSE;
        }
        ++s;
    }
    while (*s == L' ' || *s == L'\t') {
        ++s;
    }
    if (!haveDigit || *s != L'\0') {
        return FALSE;
    }
    if (neg) {
        acc = -acc;
    }
    if (acc < -2147483647LL - 1 || acc > 2147483647LL) {
        return FALSE;
    }
    *out = (int)acc;
    return TRUE;
}


static BOOL FieldInt(int field, int *out)
{
    WCHAR buf[32];

    if (g_edit[field] == NULL) {
        return FALSE;
    }
    GetWindowTextW(g_edit[field], buf, ARRAYSIZE(buf));
    return ParseIntText(buf, out);
}


static void SetFieldInt(int field, int value)
{
    WCHAR buf[32];

    if (g_edit[field] == NULL) {
        return;
    }
    StringCchPrintfW(buf, ARRAYSIZE(buf), L"%d", value);
    SetWindowTextW(g_edit[field], buf);
}


BOOL IntervalEquals(int value)
{
    WCHAR buf[32];
    WCHAR want[16];

    if (g_edit[FIELD_INTERVAL] == NULL) {
        return FALSE;
    }
    GetWindowTextW(g_edit[FIELD_INTERVAL], buf, ARRAYSIZE(buf));
    StringCchPrintfW(want, ARRAYSIZE(want), L"%d", value);
    return wcscmp(buf, want) == 0;
}


void RefreshControlStates(void)
{
    int i;

    for (i = 0; i < EDIT_FIELD_COUNT; ++i) {
        BOOL want;

        if (g_edit[i] == NULL) {
            continue;
        }
        if (i == FIELD_X || i == FIELD_Y) {
            /* The coordinate edits share screen space with the keyboard
               panel, so they must be hidden completely in keyboard mode. */
            ShowWindow(g_edit[i], g_cfg.mode == MODE_MOUSE ? SW_SHOW : SW_HIDE);
        }
        want = FieldIsEnabled(i);
        if ((IsWindowEnabled(g_edit[i]) != 0) != want) {
            EnableWindow(g_edit[i], want);
        }
        InvalidateRect(g_edit[i], NULL, TRUE);
    }
    if (ControlsLocked()) {
        g_hoverHit = HIT_NONE;
        g_pressedHit = HIT_NONE;
        g_focusField = -1;
    }
    InvalidateAll();
}


int HitTest(int x, int y)
{
    RECT r;
    int i;

    r = Rc(674, 0, 46, 52);
    if (InRect(&r, x, y)) {
        return HIT_CLOSE;
    }
    r = Rc(628, 0, 46, 52);
    if (InRect(&r, x, y)) {
        return HIT_MIN;
    }
    r = Rc(0, 0, APP_W, 52);
    if (InRect(&r, x, y)) {
        return HIT_TITLE;
    }

    r = RectStartBtn();
    if (InRect(&r, x, y)) {
        return HIT_START;
    }

    if (ControlsLocked()) {
        return HIT_NONE;
    }

    r = RectTab(0);
    if (InRect(&r, x, y)) {
        return HIT_TAB_MOUSE;
    }
    r = RectTab(1);
    if (InRect(&r, x, y)) {
        return HIT_TAB_KEY;
    }

    if (g_cfg.mode == MODE_MOUSE) {
        static const int mouseHits[3] = { HIT_MOUSE_LEFT, HIT_MOUSE_RIGHT, HIT_MOUSE_MIDDLE };

        for (i = 0; i < 3; ++i) {
            r = RectMouseBtn(i);
            if (InRect(&r, x, y)) {
                return mouseHits[i];
            }
        }
        r = RectPosBtn(0);
        if (InRect(&r, x, y)) {
            return HIT_POS_FOLLOW;
        }
        r = RectPosBtn(1);
        if (InRect(&r, x, y)) {
            return HIT_POS_FIXED;
        }
        if (g_cfg.fixedPos) {
            r = RectReadPos();
            if (InRect(&r, x, y)) {
                return HIT_READ_POS;
            }
        }
    } else {
        for (i = 0; i < MAX_KEYS; ++i) {
            if (i < g_cfg.keyCount) {
                if (g_captureIndex < 0) {
                    r = RectKeyClearAt(i);
                    if (InRect(&r, x, y)) {
                        return HIT_KEY_CLEAR(i);
                    }
                }
                r = RectKeyTile(i);
                if (InRect(&r, x, y)) {
                    return HIT_KEY_TILE(i);
                }
            } else if (i == g_cfg.keyCount) {
                r = RectKeyTile(i);
                if (InRect(&r, x, y)) {
                    return HIT_KEY_ADD;
                }
                break;
            } else {
                break;
            }
        }
    }

    for (i = 0; i < 4; ++i) {
        r = RectChip(i);
        if (InRect(&r, x, y)) {
            return kPresetHits[i];
        }
    }
    return HIT_NONE;
}


BOOL IsClickableHit(int hit)
{
    return hit != HIT_NONE && hit != HIT_TITLE;
}


static void GetVirtualScreenRect(RECT *vr)
{
    vr->left = GetSystemMetrics(SM_XVIRTUALSCREEN);
    vr->top = GetSystemMetrics(SM_YVIRTUALSCREEN);
    vr->right = vr->left + GetSystemMetrics(SM_CXVIRTUALSCREEN);
    vr->bottom = vr->top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
}


void LayoutEdits(void)
{
    int i;

    for (i = 0; i < EDIT_FIELD_COUNT; ++i) {
        RECT r;

        if (g_edit[i] == NULL) {
            continue;
        }
        r = RectFieldEdit(i);
        SetWindowPos(g_edit[i], NULL, r.left, r.top, r.right - r.left, r.bottom - r.top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    }
}


BOOL ValidateConfig(void)
{
    int v;
    int x;
    int y;
    RECT vr;

    if (!FieldInt(FIELD_COUNT, &v) || v < 0 || v > MAX_COUNT) {
        SetError(FIELD_COUNT, L"重复次数需为 0 – 999,999,999 的整数（0 表示无限）");
        return FALSE;
    }
    g_cfg.repeatCount = v;

    if (!FieldInt(FIELD_INTERVAL, &v) || v < 1 || v > MAX_INTERVAL_MS) {
        SetError(FIELD_INTERVAL, L"间隔时间需为 1 – 3,600,000 毫秒之间的整数");
        return FALSE;
    }
    g_cfg.intervalMs = v;

    if (!FieldInt(FIELD_DELAY, &v) || v < 0 || v > MAX_DELAY_SEC) {
        SetError(FIELD_DELAY, L"启动延迟需为 0 – 3600 秒之间的整数");
        return FALSE;
    }
    g_cfg.delaySec = v;

    if (g_cfg.mode == MODE_MOUSE && g_cfg.fixedPos) {
        GetVirtualScreenRect(&vr);
        if (!FieldInt(FIELD_X, &x)) {
            SetError(FIELD_X, L"X 坐标需为整数，请点击“读取当前位置”");
            return FALSE;
        }
        if (x < vr.left || x >= vr.right) {
            SetError(FIELD_X, L"X 坐标超出当前屏幕范围，请点击“读取当前位置”");
            return FALSE;
        }
        if (!FieldInt(FIELD_Y, &y)) {
            SetError(FIELD_Y, L"Y 坐标需为整数，请点击“读取当前位置”");
            return FALSE;
        }
        if (y < vr.top || y >= vr.bottom) {
            SetError(FIELD_Y, L"Y 坐标超出当前屏幕范围，请点击“读取当前位置”");
            return FALSE;
        }
        g_cfg.x = x;
        g_cfg.y = y;
    }

    if (g_cfg.mode == MODE_KEYBOARD && g_cfg.keyCount <= 0) {
        SetError(FIELD_KEYS, L"请先添加至少一个按键，再开始键盘连点");
        return FALSE;
    }
    return TRUE;
}


void OnHit(int hit)
{
    int i;

    /* Any deliberate click on a control ends a pending position pick.  The
       read button arms a fresh pick below. */
    CancelPick(FALSE);

    switch (hit) {
    case HIT_MIN:
        ShowWindow(g_hwnd, SW_MINIMIZE);
        return;
    case HIT_CLOSE:
        PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
        return;
    case HIT_START:
        HandleToggle();
        return;
    default:
        break;
    }

    if (ControlsLocked()) {
        return;
    }

    if (hit == HIT_TAB_MOUSE || hit == HIT_TAB_KEY) {
        g_cfg.mode = hit == HIT_TAB_MOUSE ? MODE_MOUSE : MODE_KEYBOARD;
        ClearError();
        CancelCapture();
        RefreshControlStates();
        return;
    }

    ClearError();
    {
        int index = hit - HIT_KEY_TILE_BASE;
        int j;

        if (hit >= HIT_KEY_TILE_BASE && hit < HIT_KEY_TILE_BASE + g_cfg.keyCount &&
            index >= 0 && index < MAX_KEYS) {
            EnterCapture(index);
            return;
        }
        if (hit == HIT_KEY_ADD && g_cfg.keyCount < MAX_KEYS) {
            EnterCapture(g_cfg.keyCount);
            return;
        }
        if (hit >= HIT_KEY_CLEAR_BASE && hit < HIT_KEY_CLEAR_BASE + g_cfg.keyCount) {
            index = hit - HIT_KEY_CLEAR_BASE;
            if (index >= 0 && index < g_cfg.keyCount) {
                for (j = index; j + 1 < g_cfg.keyCount; ++j) {
                    g_cfg.keys[j] = g_cfg.keys[j + 1];
                }
                --g_cfg.keyCount;
                ZeroMemory(&g_cfg.keys[g_cfg.keyCount], sizeof(g_cfg.keys[g_cfg.keyCount]));
            }
            InvalidateAll();
            return;
        }
    }
    switch (hit) {
    case HIT_MOUSE_LEFT:
        g_cfg.mouseButton = MOUSE_BUTTON_LEFT;
        InvalidateAll();
        break;
    case HIT_MOUSE_RIGHT:
        g_cfg.mouseButton = MOUSE_BUTTON_RIGHT;
        InvalidateAll();
        break;
    case HIT_MOUSE_MIDDLE:
        g_cfg.mouseButton = MOUSE_BUTTON_MIDDLE;
        InvalidateAll();
        break;
    case HIT_POS_FOLLOW:
    case HIT_POS_FIXED:
        g_cfg.fixedPos = hit == HIT_POS_FIXED;
        RefreshControlStates();
        break;
    case HIT_READ_POS:
        if (g_cfg.mode == MODE_MOUSE && g_cfg.fixedPos) {
            g_pickActive = TRUE;
            g_pickEnd = GetTickCount64() + PICK_DELAY_MS;
            SetTimer(g_hwnd, TIMER_PICK, 50, NULL);
        }
        InvalidateAll();
        break;
    case HIT_PRESET_10:
    case HIT_PRESET_50:
    case HIT_PRESET_100:
    case HIT_PRESET_500:
        for (i = 0; i < 4; ++i) {
            if (hit == kPresetHits[i]) {
                SetFieldInt(FIELD_INTERVAL, kPresetValues[i]);
                break;
            }
        }
        InvalidateAll();
        break;
    default:
        break;
    }
}

void UiCreateControls(HWND hwnd)
{
    POINT pt;
    int i;

    g_errorField = -1;
    g_focusField = -1;
    g_pickActive = FALSE;
    g_pickEnd = 0;
    GetCursorPos(&pt);

    g_cfg.mode = MODE_MOUSE;
    g_cfg.mouseButton = MOUSE_BUTTON_LEFT;
    g_cfg.fixedPos = FALSE;
    g_cfg.x = pt.x;
    g_cfg.y = pt.y;
    ZeroMemory(g_cfg.keys, sizeof(g_cfg.keys));
    g_cfg.keyCount = 0;
    g_cfg.repeatCount = 50;
    g_cfg.intervalMs = 100;
    g_cfg.delaySec = 3;

    for (i = 0; i < EDIT_FIELD_COUNT; ++i) {
        DWORD extraStyle = (i <= FIELD_DELAY) ? ES_NUMBER : 0;

        g_edit[i] = CreateWindowExW(0, L"EDIT", L"",
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                                        ES_LEFT | ES_AUTOHSCROLL | extraStyle,
                                    0, 0, 10, 10, hwnd,
                                    (HMENU)(INT_PTR)(IDC_EDIT_BASE + i), g_inst, NULL);
        if (g_edit[i] != NULL) {
            SendMessageW(g_edit[i], EM_SETLIMITTEXT, (WPARAM)kEditLimits[i], 0);
            SendMessageW(g_edit[i], EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                         MAKELPARAM(0, 0));
            SetWindowSubclass(g_edit[i], EditSubclassProc, (UINT_PTR)i, 0);
        }
    }

    SetFieldInt(FIELD_COUNT, g_cfg.repeatCount);
    SetFieldInt(FIELD_INTERVAL, g_cfg.intervalMs);
    SetFieldInt(FIELD_DELAY, g_cfg.delaySec);
    SetFieldInt(FIELD_X, g_cfg.x);
    SetFieldInt(FIELD_Y, g_cfg.y);
    LayoutEdits();
    DrawApplyValueFontToEdits();
}

void UiOnEditCommand(int id, int code)
{
    int field = id - IDC_EDIT_BASE;

    if (field < 0 || field >= EDIT_FIELD_COUNT) {
        return;
    }

    if (code == EN_CHANGE) {
        if (g_pickActive) {
            CancelPick(FALSE);
        }
        if (g_errorField >= 0) {
            ClearError();
        }
        InvalidateAll();
    } else if (code == EN_SETFOCUS) {
        if (g_captureIndex >= 0) {
            CancelCapture();
        }
        g_focusField = field;
        InvalidateAll();
    } else if (code == EN_KILLFOCUS) {
        if (g_focusField == field) {
            g_focusField = -1;
        }
        InvalidateAll();
    }
}

void UiOnPickTimer(void)
{
    if (g_pickActive) {
        ULONGLONG now = GetTickCount64();

        if (now >= g_pickEnd) {
            POINT pt;
            RECT vr;

            g_pickActive = FALSE;
            KillTimer(g_hwnd, TIMER_PICK);
            GetCursorPos(&pt);
            GetVirtualScreenRect(&vr);
            if (pt.x < vr.left) {
                pt.x = vr.left;
            }
            if (pt.x >= vr.right) {
                pt.x = vr.right - 1;
            }
            if (pt.y < vr.top) {
                pt.y = vr.top;
            }
            if (pt.y >= vr.bottom) {
                pt.y = vr.bottom - 1;
            }
            SetFieldInt(FIELD_X, pt.x);
            SetFieldInt(FIELD_Y, pt.y);
            ClearError();
        }
        InvalidateAll();
    } else {
        KillTimer(g_hwnd, TIMER_PICK);
    }
}
