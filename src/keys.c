/*
 * This code is written by DeepSeek of @ahahashiren.
 * Email: ahahashiren@outlook.com
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app.h"


void KeyNameOf(int vk, WCHAR *out, size_t cch)
{
    static const struct {
        int vk;
        const WCHAR *name;
    } names[] = {
        { VK_LBUTTON, L"Mouse L" }, { VK_RBUTTON, L"Mouse R" }, { VK_MBUTTON, L"Mouse M" },
        { VK_BACK, L"Backspace" }, { VK_TAB, L"Tab" }, { VK_CLEAR, L"Clear" },
        { VK_RETURN, L"Enter" }, { VK_SHIFT, L"Shift" }, { VK_CONTROL, L"Ctrl" },
        { VK_MENU, L"Alt" }, { VK_PAUSE, L"Pause" }, { VK_CAPITAL, L"CapsLock" },
        { VK_ESCAPE, L"Esc" }, { VK_SPACE, L"Space" }, { VK_PRIOR, L"PgUp" },
        { VK_NEXT, L"PgDn" }, { VK_END, L"End" }, { VK_HOME, L"Home" },
        { VK_LEFT, L"Left" }, { VK_UP, L"Up" }, { VK_RIGHT, L"Right" },
        { VK_DOWN, L"Down" }, { VK_SELECT, L"Select" }, { VK_PRINT, L"Print" },
        { VK_EXECUTE, L"Execute" }, { VK_SNAPSHOT, L"PrintScreen" }, { VK_INSERT, L"Insert" },
        { VK_DELETE, L"Delete" }, { VK_HELP, L"Help" }, { VK_LWIN, L"L-Win" },
        { VK_RWIN, L"R-Win" }, { VK_APPS, L"Menu" }, { VK_SLEEP, L"Sleep" },
        { VK_NUMPAD0, L"Num 0" }, { VK_NUMPAD1, L"Num 1" }, { VK_NUMPAD2, L"Num 2" },
        { VK_NUMPAD3, L"Num 3" }, { VK_NUMPAD4, L"Num 4" }, { VK_NUMPAD5, L"Num 5" },
        { VK_NUMPAD6, L"Num 6" }, { VK_NUMPAD7, L"Num 7" }, { VK_NUMPAD8, L"Num 8" },
        { VK_NUMPAD9, L"Num 9" }, { VK_MULTIPLY, L"Num *" }, { VK_ADD, L"Num +" },
        { VK_SEPARATOR, L"Num ," }, { VK_SUBTRACT, L"Num -" }, { VK_DECIMAL, L"Num ." },
        { VK_DIVIDE, L"Num /" }, { VK_NUMLOCK, L"NumLock" }, { VK_SCROLL, L"ScrollLock" },
        { VK_LSHIFT, L"L-Shift" }, { VK_RSHIFT, L"R-Shift" }, { VK_LCONTROL, L"L-Ctrl" },
        { VK_RCONTROL, L"R-Ctrl" }, { VK_LMENU, L"L-Alt" }, { VK_RMENU, L"R-Alt" },
        { VK_BROWSER_BACK, L"BrowserBack" }, { VK_BROWSER_FORWARD, L"BrowserFwd" },
        { VK_BROWSER_REFRESH, L"BrowserRef" }, { VK_BROWSER_STOP, L"BrowserStop" },
        { VK_BROWSER_SEARCH, L"BrowserFind" }, { VK_BROWSER_FAVORITES, L"BrowserFav" },
        { VK_BROWSER_HOME, L"BrowserHome" }, { VK_VOLUME_MUTE, L"VolumeMute" },
        { VK_VOLUME_DOWN, L"VolumeDown" }, { VK_VOLUME_UP, L"VolumeUp" },
        { VK_MEDIA_NEXT_TRACK, L"NextTrack" }, { VK_MEDIA_PREV_TRACK, L"PrevTrack" },
        { VK_MEDIA_STOP, L"MediaStop" }, { VK_MEDIA_PLAY_PAUSE, L"PlayPause" },
        { VK_LAUNCH_MAIL, L"Mail" }, { VK_LAUNCH_MEDIA_SELECT, L"MediaSelect" },
        { VK_LAUNCH_APP1, L"App1" }, { VK_LAUNCH_APP2, L"App2" },
        { VK_OEM_1, L";" }, { VK_OEM_PLUS, L"=" }, { VK_OEM_COMMA, L"," },
        { VK_OEM_MINUS, L"-" }, { VK_OEM_PERIOD, L"." }, { VK_OEM_2, L"/" },
        { VK_OEM_3, L"`" }, { VK_OEM_4, L"[" }, { VK_OEM_5, L"\\" },
        { VK_OEM_6, L"]" }, { VK_OEM_7, L"'" }
    };
    size_t i;

    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        StringCchPrintfW(out, cch, L"%c", (WCHAR)vk);
        return;
    }
    if (vk >= VK_F1 && vk <= VK_F24) {
        StringCchPrintfW(out, cch, L"F%d", vk - VK_F1 + 1);
        return;
    }
    for (i = 0; i < ARRAYSIZE(names); ++i) {
        if (names[i].vk == vk) {
            StringCchCopyW(out, cch, names[i].name);
            return;
        }
    }
    StringCchPrintfW(out, cch, L"VK %02X", vk & 0xFF);
}


void BuildActionSummary(const Config *c, WCHAR *buf, size_t cch)
{
    WCHAR keyName[32];
    WCHAR seq[192];

    if (c->mode == MODE_MOUSE) {
        const WCHAR *btn = L"左键";
        if (c->mouseButton == MOUSE_BUTTON_RIGHT) {
            btn = L"右键";
        } else if (c->mouseButton == MOUSE_BUTTON_MIDDLE) {
            btn = L"中键";
        }
        if (c->fixedPos) {
            StringCchPrintfW(buf, cch, L"鼠标%s · 固定 (%d, %d) · 间隔 %d ms",
                             btn, c->x, c->y, c->intervalMs);
        } else {
            StringCchPrintfW(buf, cch, L"鼠标%s · 跟随光标 · 间隔 %d ms",
                             btn, c->intervalMs);
        }
        return;
    }

    seq[0] = L'\0';
    for (int i = 0; i < c->keyCount && i < MAX_KEYS; ++i) {
        KeyNameOf(c->keys[i].vk, keyName, ARRAYSIZE(keyName));
        if (i > 0) {
            StringCchCatW(seq, ARRAYSIZE(seq), L" → ");
        }
        StringCchCatW(seq, ARRAYSIZE(seq), keyName);
    }
    if (c->keyCount == 1) {
        StringCchPrintfW(buf, cch, L"键盘 %s 连发 · 间隔 %d ms", seq, c->intervalMs);
    } else {
        StringCchPrintfW(buf, cch, L"键盘 %s 循环 · 间隔 %d ms", seq, c->intervalMs);
    }
}


void BuildSequencePreview(WCHAR *buf, size_t cch)
{
    WCHAR keyName[32];
    int tokens;
    int i;

    if (g_cfg.keyCount <= 0) {
        StringCchCopyW(buf, cch, L"等待添加按键");
        return;
    }
    buf[0] = L'\0';
    tokens = g_cfg.keyCount + 2; /* one full cycle, then the first two keys again */
    for (i = 0; i < tokens; ++i) {
        KeyNameOf(g_cfg.keys[i % g_cfg.keyCount].vk, keyName, ARRAYSIZE(keyName));
        if (i > 0) {
            StringCchCatW(buf, cch, L"  →  ");
        }
        StringCchCatW(buf, cch, keyName);
    }
    StringCchCatW(buf, cch, L"  →  …");
}
