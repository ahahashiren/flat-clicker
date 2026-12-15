/*
 * This code is written by DeepSeek of @ahahashiren.
 * Email: ahahashiren@outlook.com
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app.h"

int g_captureIndex = -1;
BOOL g_captureReject;
static BOOL g_captureKeyDown;
static BOOL g_f6Down;
static UINT g_swallowUpVk;
static HHOOK g_kbdHook;


void CancelCapture(void)
{
    if (g_captureIndex < 0 && !g_captureReject) {
        return;
    }
    g_captureIndex = -1;
    g_captureReject = FALSE;
    g_captureKeyDown = FALSE;
    InvalidateAll();
}


void EnterCapture(int index)
{
    if (ControlsLocked() || index < 0 || index > g_cfg.keyCount || index >= MAX_KEYS) {
        return;
    }
    g_captureIndex = index;
    g_captureReject = FALSE;
    g_captureKeyDown = FALSE;
    ClearError();
    SetFocus(g_hwnd);
    InvalidateAll();
}


void HandleCapturedKey(UINT vk, UINT scan, BOOL ext)
{
    KeyDef k;

    if (g_captureIndex < 0) {
        return;
    }
    if (vk == VK_ESCAPE) {
        CancelCapture();
        return;
    }
    if (vk == VK_F6) {
        g_captureReject = TRUE;
        InvalidateAll();
        return;
    }

    k.vk = (int)vk;
    k.scan = (int)(scan & 0xFF);
    k.ext = ext ? 1 : 0;
    if (g_captureIndex >= g_cfg.keyCount) {
        if (g_cfg.keyCount < MAX_KEYS) {
            g_cfg.keys[g_cfg.keyCount] = k;
            ++g_cfg.keyCount;
        }
    } else {
        g_cfg.keys[g_captureIndex] = k;
    }
    g_captureIndex = -1;
    g_captureReject = FALSE;
    g_captureKeyDown = FALSE;
    if (g_swallowUpVk == 0) {
        g_swallowUpVk = vk;
    }
    ClearError();
    InvalidateAll();
}


static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION) {
        const KBDLLHOOKSTRUCT *k = (const KBDLLHOOKSTRUCT *)lParam;
        BOOL down = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
        BOOL up = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);

        /* Always release the hotkey latch on key-up, even if capture mode or a
           focus change swallowed the corresponding key-down path. */
        if (up && k->vkCode == VK_F6) {
            g_f6Down = FALSE;
        }

        if (g_captureIndex >= 0 && g_hwnd != NULL && GetForegroundWindow() == g_hwnd) {
            if (k->vkCode == VK_ESCAPE) {
                if (down && !g_captureKeyDown) {
                    g_captureKeyDown = TRUE;
                    PostMessageW(g_hwnd, WM_APP_CAPTURE_CANCEL, 0, 0);
                }
            } else if (k->vkCode == VK_F6) {
                if (down && !g_captureKeyDown) {
                    g_captureKeyDown = TRUE;
                    PostMessageW(g_hwnd, WM_APP_CAPTURE_REJECT, 0, 0);
                }
            } else if (down) {
                if (!g_captureKeyDown) {
                    g_captureKeyDown = TRUE;
                    g_swallowUpVk = (UINT)k->vkCode;
                    PostMessageW(g_hwnd, WM_APP_KEY_CAPTURED, (WPARAM)k->vkCode,
                                 MAKELPARAM((WORD)k->scanCode,
                                            (k->flags & LLKHF_EXTENDED) ? 1 : 0));
                }
            } else if (up) {
                g_captureKeyDown = FALSE;
            }
            return 1;
        }

        if (up && (UINT)k->vkCode == g_swallowUpVk) {
            g_swallowUpVk = 0;
            return 1;
        }

        if (k->vkCode == VK_F6) {
            if (down) {
                if (!g_f6Down) {
                    g_f6Down = TRUE;
                    if (g_hwnd != NULL) {
                        PostMessageW(g_hwnd, WM_APP_TOGGLE, 0, 0);
                    }
                }
            } else if (up) {
                g_f6Down = FALSE;
            }
            return 1;
        }
    }
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

void HotkeysInstall(void)
{
    g_kbdHook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, g_inst, 0);
}

void HotkeysUninstall(void)
{
    if (g_kbdHook != NULL) {
        UnhookWindowsHookEx(g_kbdHook);
        g_kbdHook = NULL;
    }
}
