/*
 * This code is written by DeepSeek of @ahahashiren.
 * Email: ahahashiren@outlook.com
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FLAT_CLICKER_APP_H
#define FLAT_CLICKER_APP_H

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef WINVER
#define WINVER 0x0A00
#endif

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <timeapi.h>
#include <strsafe.h>
#include <stdint.h>
#include <wchar.h>
#include <stdlib.h>

#include "resource.h"

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

/* DWM attributes (loaded dynamically so the program also starts on older Windows). */
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#define DWMWA_BORDER_COLOR 34
#define DWMWCP_DONOTROUND 1

#define APP_TITLE L"极速连点器"
#define APP_CLASS L"FlatClickerWindow"

/* Logical (96-DPI) window size. */
#define APP_W 720
#define APP_H 618

#define TIMER_ENGINE 1
#define TIMER_PICK 2
#define IDC_EDIT_BASE 1001
#define PICK_DELAY_MS 3000

#define WM_APP_TOGGLE (WM_APP + 1)
#define WM_APP_KEY_CAPTURED (WM_APP + 2)
#define WM_APP_CAPTURE_CANCEL (WM_APP + 3)
#define WM_APP_CAPTURE_REJECT (WM_APP + 4)

#define MAX_COUNT 999999999
#define MAX_INTERVAL_MS 3600000
#define MAX_DELAY_SEC 3600
#define MAX_KEYS 6

#define RGBX(v) RGB((BYTE)(((v) >> 16) & 0xFF), (BYTE)(((v) >> 8) & 0xFF), (BYTE)((v) & 0xFF))

/* Flat palette: low-contrast warm graphite with a muted clay accent. */
#define COL_BG RGBX(0x1E2126)
#define COL_PANEL RGBX(0x252930)
#define COL_ELEV RGBX(0x2D323A)
#define COL_ELEV_HOVER RGBX(0x353B44)
#define COL_ELEV_PRESS RGBX(0x282C33)
#define COL_FIELD RGBX(0x20242A)
#define COL_STRIP RGBX(0x1D2025)
#define COL_BORDER RGBX(0x343A43)
#define COL_BORDER_HI RGBX(0x464D58)
#define COL_TEXT RGBX(0xD7DCE3)
#define COL_TEXT2 RGBX(0xB4BCC7)
#define COL_MUTED RGBX(0x8D96A3)
#define COL_DIM RGBX(0x636C79)
#define COL_TITLE_LINE RGBX(0x2A2E35)
#define COL_ACCENT RGBX(0xC28C6D)
#define COL_ACCENT_HOVER RGBX(0xCD9A7D)
#define COL_ACCENT_PRESS RGBX(0xAE7B5D)
#define COL_ON_ACCENT RGBX(0x261D18)
#define COL_ACCENT_TINT RGBX(0x43362D)
#define COL_ACCENT_TINT_HOVER RGBX(0x4C3D33)
#define COL_ACCENT_TINT_PRESS RGBX(0x3A2E26)
#define COL_ACCENT_TINT_BORDER RGBX(0x5A463A)
#define COL_ACCENT_TEXT RGBX(0xE3C8B5)
#define COL_ACCENT_DIM_BG RGBX(0x352B25)
#define COL_ACCENT_DIM_BORDER RGBX(0x45372E)
#define COL_ACCENT_DIM_TEXT RGBX(0xB79A87)
#define COL_ACCENT_DIM_NUM RGBX(0x8A6C59)
#define COL_ACCENT_DIM_BAR RGBX(0x6B4F3E)
#define COL_RED RGBX(0xB65F5F)
#define COL_RED_HOVER RGBX(0xC26B6B)
#define COL_RED_PRESS RGBX(0xA35252)
#define COL_WHITE RGBX(0xF1E9E6)
#define COL_GREEN RGBX(0x86B394)
#define COL_ERROR RGBX(0xC96B6B)
#define COL_DIM_BG RGBX(0x22262C)
#define COL_DIM_BORDER RGBX(0x2D3139)
#define COL_TINT RGBX(0x3E332C)
#define COL_DOT_DIM RGBX(0x6E5849)

enum {
    HIT_NONE = 0,
    HIT_TITLE, HIT_MIN, HIT_CLOSE,
    HIT_TAB_MOUSE, HIT_TAB_KEY,
    HIT_MOUSE_LEFT, HIT_MOUSE_RIGHT, HIT_MOUSE_MIDDLE,
    HIT_POS_FOLLOW, HIT_POS_FIXED, HIT_READ_POS,
    HIT_KEY_TILE_BASE,
    HIT_KEY_CLEAR_BASE = HIT_KEY_TILE_BASE + MAX_KEYS,
    HIT_KEY_ADD = HIT_KEY_CLEAR_BASE + MAX_KEYS,
    HIT_PRESET_10, HIT_PRESET_50, HIT_PRESET_100, HIT_PRESET_500,
    HIT_START
};

#define HIT_KEY_TILE(i) (HIT_KEY_TILE_BASE + (i))
#define HIT_KEY_CLEAR(i) (HIT_KEY_CLEAR_BASE + (i))

enum {
    FIELD_COUNT = 0,
    FIELD_INTERVAL,
    FIELD_DELAY,
    FIELD_X,
    FIELD_Y,
    FIELD_KEYS,
    FIELD_TOTAL
};

#define EDIT_FIELD_COUNT 5

typedef enum {
    MODE_MOUSE = 0,
    MODE_KEYBOARD = 1
} InputMode;

enum {
    MOUSE_BUTTON_LEFT = 0,
    MOUSE_BUTTON_RIGHT = 1,
    MOUSE_BUTTON_MIDDLE = 2
};

typedef enum {
    ENG_IDLE = 0,
    ENG_COUNTDOWN,
    ENG_RUNNING,
    ENG_FINISHED,
    ENG_STOPPED,
    ENG_FAILED
} EngineState;

typedef struct {
    int vk;
    int scan;
    int ext;
} KeyDef;

typedef struct {
    InputMode mode;
    int mouseButton;
    BOOL fixedPos;
    int x;
    int y;
    KeyDef keys[MAX_KEYS];
    int keyCount;
    int repeatCount;
    int intervalMs;
    int delaySec;
} Config;

typedef struct {
    HANDLE thread;
    HANDLE stopEvent;
    volatile LONG state;
    volatile LONG done;
    volatile LONG stopReq;
    volatile LONG failCode;
    ULONGLONG countdownEnd;
    ULONGLONG runStartTick;
    ULONGLONG finishElapsed;
    Config activeCfg;
    LARGE_INTEGER qpcFreq;
} Engine;

/* Application-wide state shared between the modules. */
extern HINSTANCE g_inst;
extern HWND g_hwnd;
extern UINT g_dpi;

extern HWND g_edit[EDIT_FIELD_COUNT];
extern Config g_cfg;
extern int g_errorField;
extern WCHAR g_errorMsg[192];
extern int g_focusField;
extern BOOL g_pickActive;
extern ULONGLONG g_pickEnd;

extern int g_hoverHit;
extern int g_pressedHit;
extern BOOL g_trackingMouse;

extern int g_captureIndex;
extern BOOL g_captureReject;

extern Engine g_engine;
extern BOOL g_stoppedFromCountdown;

extern const int kPresetValues[4];
extern const int kPresetHits[4];
extern const WCHAR *const kPresetLabels[4];

/* keys.c */
void KeyNameOf(int vk, WCHAR *out, size_t cch);
void BuildActionSummary(const Config *c, WCHAR *buf, size_t cch);
void BuildSequencePreview(WCHAR *buf, size_t cch);

/* ui.c: geometry, layout, fields, actions and status timers */
int Px(int v);
RECT Rc(int x, int y, int w, int h);
BOOL InRect(const RECT *r, int x, int y);
RECT RectTab(int index);
RECT RectModePanel(void);
RECT RectParamsPanel(void);
RECT RectMouseBtn(int index);
RECT RectPosBtn(int index);
RECT RectReadPos(void);
RECT RectKeyTile(int index);
RECT RectKeyClearAt(int index);
RECT RectSeqStrip(void);
RECT RectChip(int index);
RECT RectStartBtn(void);
RECT RectFieldBox(int field);
RECT RectFieldEdit(int field);
RECT RectFieldUnit(int field);
BOOL ControlsLocked(void);
BOOL FieldIsEnabled(int field);
BOOL IntervalEquals(int value);
void InvalidateAll(void);
void ClearError(void);
void CancelPick(BOOL redraw);
void RefreshControlStates(void);
int HitTest(int x, int y);
BOOL IsClickableHit(int hit);
void OnHit(int hit);
BOOL ValidateConfig(void);
void LayoutEdits(void);
void UiCreateControls(HWND hwnd);
void UiOnEditCommand(int id, int code);
void UiOnPickTimer(void);

/* draw.c */
int BorderPx(void);
int StrongBorderPx(void);
void DrawPickFontFaces(void);
void DrawCreateFonts(void);
void DrawDestroyFonts(void);
void DrawApplyValueFontToEdits(void);
void DrawReloadLogoIcon(void);
void DrawUi(HDC dc, const RECT *client);

/* engine.c */
BOOL IsActiveState(LONG state);
LONG CurrentState(void);
LONG CurrentDone(void);
void EngineInit(void);
void EngineShutdown(void);
void CleanupFinishedWorkerIfDone(void);
void StopEngineEx(BOOL updateUi);
void StartEngine(void);
void HandleToggle(void);

/* hotkeys.c */
void HotkeysInstall(void);
void HotkeysUninstall(void);
void CancelCapture(void);
void EnterCapture(int index);
void HandleCapturedKey(UINT vk, UINT scan, BOOL ext);

/* window.c */
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                  UINT_PTR id, DWORD_PTR refData);

#endif /* FLAT_CLICKER_APP_H */
