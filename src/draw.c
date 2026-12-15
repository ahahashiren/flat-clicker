/*
 * This code is written by DeepSeek of @ahahashiren.
 * Email: ahahashiren@outlook.com
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app.h"

static HICON g_logoIcon;
static WCHAR g_faceZh[LF_FACESIZE];
static WCHAR g_faceNum[LF_FACESIZE];

static HFONT g_fTitle;
static HFONT g_fTabNum;
static HFONT g_fTab;
static HFONT g_fBody;
static HFONT g_fBold;
static HFONT g_fSmall;
static HFONT g_fTiny;
static HFONT g_fValue;
static HFONT g_fKey;
static HFONT g_fSeq;
static HFONT g_fChip;
static HFONT g_fStatus;
static HFONT g_fButton;
static HFONT g_fTagline;


int BorderPx(void)
{
    int v = Px(1);
    return v < 1 ? 1 : v;
}


int StrongBorderPx(void)
{
    int v = Px(1);
    if (v < 2) {
        v = 2;
    }
    return v;
}


static void FillBox(HDC dc, int l, int t, int r, int b, COLORREF c)
{
    RECT q;
    HBRUSH br;

    if (r <= l || b <= t) {
        return;
    }
    q.left = l;
    q.top = t;
    q.right = r;
    q.bottom = b;
    br = CreateSolidBrush(c);
    FillRect(dc, &q, br);
    DeleteObject(br);
}


static void FillR(HDC dc, const RECT *r, COLORREF c)
{
    FillBox(dc, r->left, r->top, r->right, r->bottom, c);
}


static void FrameR(HDC dc, const RECT *r, COLORREF c, int thickness)
{
    if (thickness <= 0) {
        return;
    }
    FillBox(dc, r->left, r->top, r->right, r->top + thickness, c);
    FillBox(dc, r->left, r->bottom - thickness, r->right, r->bottom, c);
    FillBox(dc, r->left, r->top, r->left + thickness, r->bottom, c);
    FillBox(dc, r->right - thickness, r->top, r->right, r->bottom, c);
}


static void DrawTxt(HDC dc, HFONT font, COLORREF color, const WCHAR *text, int len,
                    RECT rc, UINT flags)
{
    HGDIOBJ oldFont;
    int oldMode;
    COLORREF oldColor;

    if (font == NULL) {
        return;
    }
    oldFont = SelectObject(dc, font);
    oldMode = SetBkMode(dc, TRANSPARENT);
    oldColor = SetTextColor(dc, color);
    DrawTextW(dc, text, len, &rc, flags | DT_SINGLELINE | DT_NOPREFIX);
    SetTextColor(dc, oldColor);
    SetBkMode(dc, oldMode);
    SelectObject(dc, oldFont);
}


static HFONT MakeFont(const WCHAR *face, int px, int weight)
{
    return CreateFontW(-Px(px), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}


static int CALLBACK FontEnumProc(const LOGFONTW *lf, const TEXTMETRICW *tm, DWORD type, LPARAM data)
{
    BOOL *found = (BOOL *)data;
    (void)lf;
    (void)tm;
    (void)type;
    *found = TRUE;
    return 0;
}


static BOOL FontExists(const WCHAR *face)
{
    HDC dc = GetDC(NULL);
    LOGFONTW lf;
    BOOL found = FALSE;

    if (dc == NULL) {
        return FALSE;
    }
    ZeroMemory(&lf, sizeof(lf));
    lf.lfCharSet = DEFAULT_CHARSET;
    StringCchCopyW(lf.lfFaceName, LF_FACESIZE, face);
    EnumFontFamiliesExW(dc, &lf, FontEnumProc, (LPARAM)&found, 0);
    ReleaseDC(NULL, dc);
    return found;
}


void DrawPickFontFaces(void)
{
    if (FontExists(L"Microsoft YaHei UI")) {
        StringCchCopyW(g_faceZh, LF_FACESIZE, L"Microsoft YaHei UI");
    } else if (FontExists(L"Microsoft YaHei")) {
        StringCchCopyW(g_faceZh, LF_FACESIZE, L"Microsoft YaHei");
    } else if (FontExists(L"SimHei")) {
        StringCchCopyW(g_faceZh, LF_FACESIZE, L"SimHei");
    } else {
        StringCchCopyW(g_faceZh, LF_FACESIZE, L"Segoe UI");
    }

    if (FontExists(L"Bahnschrift SemiBold")) {
        StringCchCopyW(g_faceNum, LF_FACESIZE, L"Bahnschrift SemiBold");
    } else if (FontExists(L"Segoe UI Semibold")) {
        StringCchCopyW(g_faceNum, LF_FACESIZE, L"Segoe UI Semibold");
    } else {
        StringCchCopyW(g_faceNum, LF_FACESIZE, L"Segoe UI");
    }
}


void DrawDestroyFonts(void)
{
    HFONT *fonts[] = {
        &g_fTitle, &g_fTabNum, &g_fTab, &g_fBody, &g_fBold, &g_fSmall, &g_fTiny,
        &g_fValue, &g_fKey, &g_fSeq, &g_fChip, &g_fStatus, &g_fButton, &g_fTagline
    };
    size_t i;

    for (i = 0; i < ARRAYSIZE(fonts); ++i) {
        if (*fonts[i] != NULL) {
            DeleteObject(*fonts[i]);
            *fonts[i] = NULL;
        }
    }
    if (g_logoIcon != NULL) {
        DestroyIcon(g_logoIcon);
        g_logoIcon = NULL;
    }
}


void DrawApplyValueFontToEdits(void)
{
    int i;

    for (i = 0; i < EDIT_FIELD_COUNT; ++i) {
        if (g_edit[i] != NULL) {
            SendMessageW(g_edit[i], WM_SETFONT, (WPARAM)g_fValue, TRUE);
        }
    }
}


void DrawCreateFonts(void)
{
    DrawDestroyFonts();

    g_fTitle = MakeFont(g_faceZh, 15, FW_BOLD);
    g_fTabNum = MakeFont(g_faceNum, 13, FW_NORMAL);
    g_fTab = MakeFont(g_faceZh, 15, FW_BOLD);
    g_fBody = MakeFont(g_faceZh, 13, FW_NORMAL);
    g_fBold = MakeFont(g_faceZh, 13, FW_BOLD);
    g_fSmall = MakeFont(g_faceZh, 11, FW_NORMAL);
    g_fTiny = MakeFont(g_faceZh, 10, FW_NORMAL);
    g_fValue = MakeFont(g_faceNum, 21, FW_NORMAL);
    g_fKey = MakeFont(g_faceNum, 20, FW_NORMAL);
    g_fSeq = MakeFont(g_faceZh, 13, FW_BOLD);
    g_fChip = MakeFont(g_faceNum, 12, FW_NORMAL);
    g_fStatus = MakeFont(g_faceZh, 20, FW_BOLD);
    g_fButton = MakeFont(g_faceZh, 17, FW_BOLD);
    g_fTagline = MakeFont(g_faceNum, 9, FW_NORMAL);

    DrawApplyValueFontToEdits();
}


void DrawReloadLogoIcon(void)
{
    if (g_logoIcon != NULL) {
        DestroyIcon(g_logoIcon);
        g_logoIcon = NULL;
    }
    g_logoIcon = (HICON)LoadImageW(g_inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                   Px(28), Px(28), LR_DEFAULTCOLOR);
}


static void BuildStatusText(WCHAR *title, size_t tc, WCHAR *sub, size_t sc, COLORREF *dot)
{
    EngineState st = (EngineState)CurrentState();
    LONG done = CurrentDone();

    if (g_errorField >= 0) {
        StringCchCopyW(title, tc, L"请检查设置");
        StringCchCopyW(sub, sc, g_errorMsg);
        *dot = COL_ERROR;
        return;
    }
    if (g_pickActive) {
        ULONGLONG now = GetTickCount64();
        ULONGLONG rem = g_pickEnd > now ? g_pickEnd - now : 0;
        int secs = (int)((rem + 999) / 1000);

        if (secs < 1) {
            secs = 1;
        }
        StringCchPrintfW(title, tc, L"读取光标位置 · %d 秒", secs);
        StringCchCopyW(sub, sc, L"将光标移到目标位置，倒计时结束后自动填入 X / Y");
        *dot = COL_ACCENT;
        return;
    }

    switch (st) {
    case ENG_COUNTDOWN: {
        ULONGLONG now = GetTickCount64();
        ULONGLONG rem = g_engine.countdownEnd > now ? g_engine.countdownEnd - now : 0;
        int secs = (int)((rem + 999) / 1000);

        if (secs < 1) {
            secs = 1;
        }
        StringCchPrintfW(title, tc, L"即将开始 · %d 秒", secs);
        StringCchCopyW(sub, sc, L"将光标移到目标位置 · F6 或右侧按钮可取消");
        *dot = COL_ACCENT;
        break;
    }
    case ENG_RUNNING:
        if (g_engine.activeCfg.repeatCount == 0) {
            StringCchPrintfW(title, tc, L"运行中 · 已触发 %ld 次", done);
        } else {
            StringCchPrintfW(title, tc, L"运行中 · %ld / %d 次", done,
                             g_engine.activeCfg.repeatCount);
        }
        BuildActionSummary(&g_engine.activeCfg, sub, sc);
        *dot = COL_ACCENT;
        break;
    case ENG_FINISHED:
        StringCchPrintfW(title, tc, L"已完成 · %ld 次", done);
        StringCchPrintfW(sub, sc, L"用时 %.2f 秒 · 按 F6 可再次运行",
                         (double)g_engine.finishElapsed / 1000.0);
        *dot = COL_GREEN;
        break;
    case ENG_STOPPED:
        if (g_stoppedFromCountdown) {
            StringCchCopyW(title, tc, L"已取消启动");
        } else {
            StringCchPrintfW(title, tc, L"已停止 · 已完成 %ld 次", done);
        }
        StringCchCopyW(sub, sc, L"按 F6 或点击右侧按钮重新开始");
        *dot = COL_MUTED;
        break;
    case ENG_FAILED:
        StringCchCopyW(title, tc, L"运行失败");
        if (g_engine.failCode == ERROR_NOT_ENOUGH_MEMORY ||
            g_engine.failCode == ERROR_OUTOFMEMORY) {
            StringCchCopyW(sub, sc, L"无法创建连点线程，请释放内存后重试");
        } else {
            StringCchCopyW(sub, sc, L"系统拒绝了模拟输入，请以管理员身份运行后重试");
        }
        *dot = COL_ERROR;
        break;
    case ENG_IDLE:
    default:
        StringCchCopyW(title, tc, L"就绪");
        StringCchCopyW(sub, sc, L"选择模式并设置参数，按 F6 或点击右侧按钮开始");
        *dot = COL_MUTED;
        break;
    }
}


static void DrawSectionHeader(HDC dc, int cy, const WCHAR *label, const WCHAR *hint, BOOL dim)
{
    RECT bar = Rc(42, cy - 7, 3, 14);
    RECT lr = Rc(51, cy - 13, 240, 26);

    FillR(dc, &bar, dim ? COL_ACCENT_DIM_BAR : COL_ACCENT);
    DrawTxt(dc, g_fBold, dim ? COL_DIM : COL_TEXT, label, -1, lr,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    if (hint != NULL && hint[0] != L'\0') {
        RECT hr = Rc(300, cy - 13, 378, 26);
        DrawTxt(dc, g_fSmall, dim ? COL_DIM : COL_MUTED, hint, -1, hr,
                DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}


static void DrawChoice(HDC dc, const RECT *r, int hit, BOOL selected, BOOL enabled,
                       const WCHAR *text, HFONT font)
{
    BOOL hover = enabled && g_hoverHit == hit;
    BOOL press = hover && g_pressedHit == hit;
    COLORREF bg;
    COLORREF fg;
    COLORREF border;
    RECT tr = *r;

    if (enabled) {
        if (selected) {
            bg = press ? COL_ACCENT_TINT_PRESS
                       : (hover ? COL_ACCENT_TINT_HOVER : COL_ACCENT_TINT);
            fg = COL_ACCENT_TEXT;
            border = COL_ACCENT_TINT_BORDER;
        } else {
            bg = press ? COL_ELEV_PRESS : (hover ? COL_ELEV_HOVER : COL_ELEV);
            fg = hover ? COL_TEXT : COL_TEXT2;
            border = hover ? COL_BORDER_HI : COL_BORDER;
        }
    } else if (selected) {
        bg = COL_ACCENT_DIM_BG;
        fg = COL_ACCENT_DIM_TEXT;
        border = COL_ACCENT_DIM_BORDER;
    } else {
        bg = COL_DIM_BG;
        fg = COL_DIM;
        border = COL_DIM_BORDER;
    }

    FillR(dc, r, bg);
    FrameR(dc, r, border, BorderPx());
    if (selected) {
        FillBox(dc, r->left, r->top, r->left + Px(3), r->bottom,
                enabled ? COL_ACCENT : COL_ACCENT_DIM_BAR);
    }
    DrawTxt(dc, font, fg, text, -1, tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}


static void DrawTabs(HDC dc)
{
    static const WCHAR *const names[2] = { L"鼠标连点", L"键盘连点" };
    static const int hits[2] = { HIT_TAB_MOUSE, HIT_TAB_KEY };
    BOOL locked = ControlsLocked();
    int i;

    for (i = 0; i < 2; ++i) {
        RECT r = RectTab(i);
        BOOL selected = (int)g_cfg.mode == i;
        BOOL hover = !locked && g_hoverHit == hits[i];
        BOOL press = hover && g_pressedHit == hits[i];
        COLORREF bg;
        COLORREF fg;
        COLORREF num;
        COLORREF border;
        WCHAR numTxt[3];
        RECT nr;
        RECT lr;

        if (locked) {
            if (selected) {
                bg = COL_ACCENT_DIM_BG;
                fg = COL_ACCENT_DIM_TEXT;
                num = COL_ACCENT_DIM_NUM;
                border = COL_ACCENT_DIM_BORDER;
            } else {
                bg = COL_DIM_BG;
                fg = COL_DIM;
                num = COL_DIM;
                border = COL_DIM_BORDER;
            }
        } else if (selected) {
            bg = press ? COL_ACCENT_TINT_PRESS
                       : (hover ? COL_ACCENT_TINT_HOVER : COL_ACCENT_TINT);
            fg = COL_ACCENT_TEXT;
            num = COL_ACCENT;
            border = COL_ACCENT_TINT_BORDER;
        } else {
            bg = press ? COL_ELEV_PRESS : (hover ? COL_ELEV_HOVER : COL_ELEV);
            fg = hover ? COL_TEXT : COL_TEXT2;
            num = hover ? COL_ACCENT_TEXT : COL_MUTED;
            border = hover ? COL_BORDER_HI : COL_BORDER;
        }

        FillR(dc, &r, bg);
        FrameR(dc, &r, border, BorderPx());
        if (selected) {
            FillBox(dc, r.left, r.top, r.left + Px(3), r.bottom,
                    locked ? COL_ACCENT_DIM_BAR : COL_ACCENT);
        }

        StringCchPrintfW(numTxt, ARRAYSIZE(numTxt), L"%02d", i + 1);
        nr = r;
        nr.left += Px(20);
        nr.right = nr.left + Px(30);
        DrawTxt(dc, g_fTabNum, num, numTxt, -1, nr,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        lr = r;
        lr.left += Px(56);
        lr.right -= Px(12);
        DrawTxt(dc, g_fTab, fg, names[i], -1, lr,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
}


static void DrawCloseMark(HDC dc, const RECT *r, COLORREF color)
{
    int cx = (r->left + r->right) / 2;
    int cy = (r->top + r->bottom) / 2;
    int d = Px(5);
    HPEN pen = CreatePen(PS_SOLID, StrongBorderPx(), color);
    HGDIOBJ oldPen;

    if (pen == NULL) {
        return;
    }
    oldPen = SelectObject(dc, pen);
    MoveToEx(dc, cx - d, cy - d, NULL);
    LineTo(dc, cx + d + 1, cy + d + 1);
    MoveToEx(dc, cx + d, cy - d, NULL);
    LineTo(dc, cx - d - 1, cy + d + 1);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}


static void DrawTitlebar(HDC dc)
{
    RECT rMin = Rc(628, 0, 46, 52);
    RECT rClose = Rc(674, 0, 46, 52);
    BOOL hMin = g_hoverHit == HIT_MIN;
    BOOL hClose = g_hoverHit == HIT_CLOSE;
    RECT t;
    RECT s;
    RECT line;
    COLORREF minColor;
    COLORREF closeColor;

    if (g_logoIcon != NULL) {
        DrawIconEx(dc, Px(24), Px(12), g_logoIcon, Px(28), Px(28), 0, NULL, DI_NORMAL);
    }
    t = Rc(60, 8, 320, 22);
    DrawTxt(dc, g_fTitle, COL_TEXT, APP_TITLE, -1, t,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    s = Rc(61, 28, 320, 14);
    DrawTxt(dc, g_fTagline, COL_MUTED, L"AUTO CLICKER  /  v1.0", -1, s,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    line = Rc(0, 52, APP_W, 1);
    FillR(dc, &line, COL_TITLE_LINE);

    if (hMin) {
        FillR(dc, &rMin, g_pressedHit == HIT_MIN ? COL_ELEV_PRESS : COL_ELEV_HOVER);
    }
    minColor = hMin ? COL_TEXT : COL_MUTED;
    {
        int cx = (rMin.left + rMin.right) / 2;
        int cy = (rMin.top + rMin.bottom) / 2;
        FillBox(dc, cx - Px(6), cy - Px(1), cx + Px(6), cy - Px(1) + StrongBorderPx(), minColor);
    }

    if (hClose) {
        FillR(dc, &rClose, g_pressedHit == HIT_CLOSE ? COL_RED_PRESS : COL_RED);
    }
    closeColor = hClose ? COL_WHITE : COL_MUTED;
    DrawCloseMark(dc, &rClose, closeColor);
}


static void DrawMainField(HDC dc, int field, const WCHAR *label, const WCHAR *hint,
                          const WCHAR *unit)
{
    RECT box = RectFieldBox(field);
    BOOL enabled = FieldIsEnabled(field);
    BOOL focused = enabled && g_focusField == field;
    BOOL error = g_errorField == field;
    COLORREF border;
    RECT lr;
    RECT hr;
    RECT ur;

    border = error ? COL_ERROR : focused ? COL_ACCENT : enabled ? COL_BORDER : COL_DIM_BORDER;
    FillR(dc, &box, COL_FIELD);
    FrameR(dc, &box, border, (error || focused) ? StrongBorderPx() : BorderPx());

    lr.left = box.left + Px(13);
    lr.top = box.top + Px(8);
    lr.right = box.right - Px(13);
    lr.bottom = lr.top + Px(20);
    DrawTxt(dc, g_fBody, enabled ? COL_MUTED : COL_DIM, label, -1, lr,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    hr = lr;
    DrawTxt(dc, g_fTiny, enabled ? COL_MUTED : COL_DIM, hint, -1, hr,
            DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    ur = RectFieldUnit(field);
    DrawTxt(dc, g_fSmall, enabled ? COL_MUTED : COL_DIM, unit, -1, ur,
            DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
}


static void DrawCoordField(HDC dc, int field, const WCHAR *label)
{
    RECT box = RectFieldBox(field);
    BOOL enabled = FieldIsEnabled(field);
    BOOL focused = enabled && g_focusField == field;
    BOOL error = g_errorField == field;
    COLORREF border;
    RECT lr;

    border = error ? COL_ERROR : focused ? COL_ACCENT : enabled ? COL_BORDER : COL_DIM_BORDER;
    FillR(dc, &box, COL_FIELD);
    FrameR(dc, &box, border, (error || focused) ? StrongBorderPx() : BorderPx());

    lr = box;
    lr.left += Px(10);
    lr.right = lr.left + Px(12);
    DrawTxt(dc, g_fChip, enabled ? COL_MUTED : COL_DIM, label, -1, lr,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}


static void DrawMousePanel(HDC dc)
{
    static const WCHAR *const btnLabels[3] = { L"左键", L"右键", L"中键" };
    static const int btnHits[3] = { HIT_MOUSE_LEFT, HIT_MOUSE_RIGHT, HIT_MOUSE_MIDDLE };
    BOOL locked = ControlsLocked();
    RECT r;
    int i;

    DrawSectionHeader(dc, 151, L"鼠标按键", L"选择要模拟的鼠标按键", locked);
    for (i = 0; i < 3; ++i) {
        r = RectMouseBtn(i);
        DrawChoice(dc, &r, btnHits[i], g_cfg.mouseButton == i, !locked, btnLabels[i], g_fBold);
    }

    DrawSectionHeader(dc, 250, L"点击位置", L"固定位置会先把光标移到指定坐标", locked);
    r = RectPosBtn(0);
    DrawChoice(dc, &r, HIT_POS_FOLLOW, !g_cfg.fixedPos, !locked, L"跟随光标", g_fBold);
    r = RectPosBtn(1);
    DrawChoice(dc, &r, HIT_POS_FIXED, g_cfg.fixedPos, !locked, L"固定位置", g_fBold);

    DrawCoordField(dc, FIELD_X, L"X");
    DrawCoordField(dc, FIELD_Y, L"Y");

    r = RectReadPos();
    DrawChoice(dc, &r, HIT_READ_POS, g_pickActive, !locked && g_cfg.fixedPos,
               g_pickActive ? L"读取中…" : L"读取当前位置", g_fBold);
}


static void DrawKeyboardPanel(HDC dc)
{
    static const WCHAR *const cn[6] = { L"一", L"二", L"三", L"四", L"五", L"六" };
    BOOL locked = ControlsLocked();
    int i;
    RECT strip;
    RECT labelRect;
    RECT contentRect;

    DrawSectionHeader(dc, 151, L"按键序列", L"最多 6 个按键，按顺序循环", locked);

    for (i = 0; i < MAX_KEYS; ++i) {
        RECT s = RectKeyTile(i);

        if (i < g_cfg.keyCount) {
            BOOL capturing = g_captureIndex == i;
            BOOL hover = !locked && g_captureIndex < 0 && g_hoverHit == HIT_KEY_TILE(i);
            BOOL press = hover && g_pressedHit == HIT_KEY_TILE(i);
            COLORREF bg;
            COLORREF border;
            COLORREF labelColor;
            WCHAR label[64];
            WCHAR keyName[32];
            RECT lr;
            RECT kr;

            if (locked) {
                bg = COL_DIM_BG;
                border = COL_DIM_BORDER;
            } else if (capturing) {
                bg = COL_TINT;
                border = COL_ACCENT;
            } else if (press) {
                bg = COL_ELEV_PRESS;
                border = COL_BORDER_HI;
            } else if (hover) {
                bg = COL_ELEV_HOVER;
                border = COL_BORDER_HI;
            } else {
                bg = COL_ELEV;
                border = COL_BORDER;
            }

            FillR(dc, &s, bg);
            FrameR(dc, &s, border, capturing ? StrongBorderPx() : BorderPx());
            if (capturing) {
                FillBox(dc, s.left, s.top, s.left + Px(3), s.bottom, COL_ACCENT);
            }

            if (capturing) {
                StringCchPrintfW(label, ARRAYSIZE(label), L"按键%s · 录制中", cn[i]);
                labelColor = COL_ACCENT;
            } else {
                StringCchPrintfW(label, ARRAYSIZE(label), L"按键%s", cn[i]);
                labelColor = locked ? COL_DIM : COL_MUTED;
            }
            lr = s;
            lr.left += Px(12);
            lr.top += Px(6);
            lr.right -= Px(48);
            lr.bottom = lr.top + Px(18);
            DrawTxt(dc, g_fSmall, labelColor, label, -1, lr,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            if (!locked && g_captureIndex < 0) {
                RECT cr = RectKeyClearAt(i);
                DrawTxt(dc, g_fSmall,
                        g_hoverHit == HIT_KEY_CLEAR(i) ? COL_ACCENT : COL_MUTED,
                        L"清除", -1, cr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            }

            kr = s;
            kr.left += Px(12);
            kr.top += Px(25);
            kr.right -= Px(12);
            kr.bottom -= Px(5);
            if (capturing) {
                DrawTxt(dc, g_fTab, COL_ACCENT, L"请按下按键…", -1, kr,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else {
                KeyNameOf(g_cfg.keys[i].vk, keyName, ARRAYSIZE(keyName));
                DrawTxt(dc, g_fKey, locked ? COL_DIM : COL_TEXT, keyName, -1, kr,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }
        } else if (i == g_cfg.keyCount) {
            BOOL capturing = g_captureIndex == i;
            BOOL error = g_errorField == FIELD_KEYS;
            BOOL hover = !locked && g_captureIndex < 0 && g_hoverHit == HIT_KEY_ADD;
            BOOL press = hover && g_pressedHit == HIT_KEY_ADD;
            COLORREF bg;
            COLORREF border;
            COLORREF labelColor;
            WCHAR label[64];
            RECT lr;
            RECT kr;

            if (locked) {
                bg = COL_DIM_BG;
                border = COL_DIM_BORDER;
            } else if (capturing) {
                bg = COL_TINT;
                border = COL_ACCENT;
            } else if (press) {
                bg = COL_ELEV_PRESS;
                border = COL_ACCENT_TINT_BORDER;
            } else if (hover) {
                bg = COL_ELEV_HOVER;
                border = COL_ACCENT_TINT_BORDER;
            } else {
                bg = COL_FIELD;
                border = COL_BORDER_HI;
            }
            if (error) {
                border = COL_ERROR;
            }

            FillR(dc, &s, bg);
            FrameR(dc, &s, border, (capturing || error) ? StrongBorderPx() : BorderPx());
            if (capturing) {
                FillBox(dc, s.left, s.top, s.left + Px(3), s.bottom, COL_ACCENT);
            }

            if (capturing) {
                StringCchPrintfW(label, ARRAYSIZE(label), L"按键%s · 录制中", cn[i]);
                labelColor = COL_ACCENT;
            } else if (error) {
                StringCchCopyW(label, ARRAYSIZE(label), L"至少添加一个按键");
                labelColor = COL_ERROR;
            } else {
                StringCchCopyW(label, ARRAYSIZE(label), L"下一个按键");
                labelColor = locked ? COL_DIM : COL_MUTED;
            }
            lr = s;
            lr.left += Px(12);
            lr.top += Px(6);
            lr.right -= Px(12);
            lr.bottom = lr.top + Px(18);
            DrawTxt(dc, g_fSmall, labelColor, label, -1, lr,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            kr = s;
            kr.left += Px(12);
            kr.top += Px(25);
            kr.right -= Px(12);
            kr.bottom -= Px(5);
            if (capturing) {
                DrawTxt(dc, g_fTab, COL_ACCENT, L"请按下按键…", -1, kr,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else {
                DrawTxt(dc, g_fTab, locked ? COL_DIM : COL_ACCENT, L"+  添加按键", -1, kr,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }
        } else {
            int cy = (s.top + s.bottom) / 2;
            int cx = (s.left + s.right) / 2;

            FillR(dc, &s, COL_FIELD);
            FrameR(dc, &s, COL_DIM_BORDER, BorderPx());
            FillBox(dc, cx - Px(7), cy - Px(1), cx + Px(7), cy - Px(1) + BorderPx(),
                    COL_DIM_BORDER);
        }
    }

    strip = RectSeqStrip();
    FillR(dc, &strip, COL_STRIP);
    FrameR(dc, &strip, locked ? COL_DIM_BORDER : COL_BORDER, BorderPx());

    labelRect = Rc(56, 298, 64, 42);
    DrawTxt(dc, g_fSmall, locked ? COL_DIM : COL_MUTED, L"执行顺序", -1, labelRect,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    contentRect = Rc(126, 298, 552, 42);
    if (g_captureIndex >= 0) {
        const WCHAR *msg = g_captureReject ? L"F6 已用于启停，请换一个按键"
                                           : L"录制中 · 请按下目标按键";
        DrawTxt(dc, g_fSeq, g_captureReject ? COL_ERROR : COL_ACCENT, msg, -1, contentRect,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    } else if (g_cfg.keyCount == 0) {
        DrawTxt(dc, g_fSeq, locked ? COL_DIM : COL_MUTED, L"等待添加按键", -1, contentRect,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    } else {
        WCHAR seq[192];
        BuildSequencePreview(seq, ARRAYSIZE(seq));
        DrawTxt(dc, g_fSeq, locked ? COL_DIM : COL_TEXT, seq, -1, contentRect,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}


static void DrawParamsPanel(HDC dc)
{
    static const WCHAR *const labels[3] = { L"重复次数", L"间隔时间", L"启动延迟" };
    static const WCHAR *const hints[3] = { L"0 = 无限", L"1 ms 起", L"0 = 立即" };
    static const WCHAR *const units[3] = { L"次", L"ms", L"秒" };
    BOOL locked = ControlsLocked();
    RECT bar = Rc(42, 383, 3, 14);
    RECT lr = Rc(51, 377, 220, 26);
    RECT pr = Rc(340, 377, 138, 26);
    int i;

    FillR(dc, &bar, locked ? COL_ACCENT_DIM_BAR : COL_ACCENT);
    DrawTxt(dc, g_fBold, locked ? COL_DIM : COL_TEXT, L"运行参数", -1, lr,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawTxt(dc, g_fSmall, locked ? COL_DIM : COL_MUTED, L"快捷间隔", -1, pr,
            DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    for (i = 0; i < 4; ++i) {
        RECT cr = RectChip(i);
        DrawChoice(dc, &cr, kPresetHits[i], IntervalEquals(kPresetValues[i]), !locked,
                   kPresetLabels[i], g_fChip);
    }

    for (i = 0; i < 3; ++i) {
        DrawMainField(dc, i, labels[i], hints[i], units[i]);
    }
}


static void DrawActionBar(HDC dc)
{
    EngineState st = (EngineState)CurrentState();
    BOOL active = IsActiveState(st);
    BOOL countdown = st == ENG_COUNTDOWN;
    BOOL error = g_errorField >= 0 || st == ENG_FAILED;
    WCHAR title[160];
    WCHAR sub[224];
    COLORREF dot;
    RECT dotRect = Rc(24, 536, 10, 10);
    RECT titleRect = Rc(50, 525, 420, 32);
    RECT subRect = Rc(50, 559, 420, 20);
    RECT btn = RectStartBtn();
    BOOL hover = g_hoverHit == HIT_START;
    BOOL press = hover && g_pressedHit == HIT_START;
    COLORREF bg;
    COLORREF fg;
    const WCHAR *label;
    RECT labelRect;
    RECT tagRect;
    int cy;

    BuildStatusText(title, ARRAYSIZE(title), sub, ARRAYSIZE(sub), &dot);
    if (st == ENG_RUNNING && g_errorField < 0) {
        dot = ((GetTickCount64() / 450) & 1) ? COL_DOT_DIM : COL_ACCENT;
    }

    FillR(dc, &dotRect, dot);
    DrawTxt(dc, g_fStatus, error ? COL_ERROR : COL_TEXT, title, -1, titleRect,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    DrawTxt(dc, g_fSmall, g_errorField >= 0 ? COL_TEXT2 : COL_MUTED, sub, -1, subRect,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    if (active) {
        bg = press ? COL_RED_PRESS : (hover ? COL_RED_HOVER : COL_RED);
        fg = COL_WHITE;
    } else {
        bg = press ? COL_ACCENT_PRESS : (hover ? COL_ACCENT_HOVER : COL_ACCENT);
        fg = COL_ON_ACCENT;
    }
    FillR(dc, &btn, bg);

    cy = (btn.top + btn.bottom) / 2;
    if (active) {
        int side = Px(14);
        int x0 = btn.left + Px(23);
        FillBox(dc, x0, cy - side / 2 - Px(1), x0 + side, cy - side / 2 - Px(1) + side, fg);
    } else {
        POINT pts[3];
        int x0 = btn.left + Px(23);
        int pw = Px(14);
        int ph = Px(18);
        HBRUSH br = CreateSolidBrush(fg);
        HPEN pen = CreatePen(PS_SOLID, 1, fg);
        HGDIOBJ oldBr = SelectObject(dc, br);
        HGDIOBJ oldPen = SelectObject(dc, pen);

        pts[0].x = x0;
        pts[0].y = cy - ph / 2;
        pts[1].x = x0;
        pts[1].y = cy + ph / 2;
        pts[2].x = x0 + pw;
        pts[2].y = cy;
        Polygon(dc, pts, 3);
        SelectObject(dc, oldPen);
        SelectObject(dc, oldBr);
        DeleteObject(pen);
        DeleteObject(br);
    }

    if (countdown) {
        label = L"取消启动";
    } else if (active) {
        label = L"停止运行";
    } else {
        label = L"开始连点";
    }
    labelRect = btn;
    labelRect.left += Px(50);
    labelRect.right = btn.right - Px(64);
    DrawTxt(dc, g_fButton, fg, label, -1, labelRect,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    tagRect.right = btn.right - Px(18);
    tagRect.left = tagRect.right - Px(40);
    tagRect.top = cy - Px(13);
    tagRect.bottom = tagRect.top + Px(26);
    FrameR(dc, &tagRect, fg, BorderPx());
    DrawTxt(dc, g_fChip, fg, L"F6", -1, tagRect,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}


void DrawUi(HDC dc, const RECT *client)
{
    RECT modePanel = RectModePanel();
    RECT paramsPanel = RectParamsPanel();

    FillR(dc, client, COL_BG);
    DrawTitlebar(dc);
    DrawTabs(dc);

    FillR(dc, &modePanel, COL_PANEL);
    FrameR(dc, &modePanel, COL_BORDER, BorderPx());
    if (g_cfg.mode == MODE_MOUSE) {
        DrawMousePanel(dc);
    } else {
        DrawKeyboardPanel(dc);
    }

    FillR(dc, &paramsPanel, COL_PANEL);
    FrameR(dc, &paramsPanel, COL_BORDER, BorderPx());
    DrawParamsPanel(dc);

    DrawActionBar(dc);

    /* Crisp square outline around the whole window. */
    FrameR(dc, client, COL_BORDER, BorderPx());
}
