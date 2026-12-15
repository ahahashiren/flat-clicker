/*
 * This code is written by DeepSeek of @ahahashiren.
 * Email: ahahashiren@outlook.com
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app.h"

Engine g_engine;
BOOL g_stoppedFromCountdown;

void EngineInit(void)
{
    g_engine.stopEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    QueryPerformanceFrequency(&g_engine.qpcFreq);
}

void EngineShutdown(void)
{
    if (g_engine.stopEvent != NULL) {
        CloseHandle(g_engine.stopEvent);
        g_engine.stopEvent = NULL;
    }
}


BOOL IsActiveState(LONG s)
{
    return s == ENG_COUNTDOWN || s == ENG_RUNNING;
}


LONG CurrentState(void)
{
    return InterlockedCompareExchange(&g_engine.state, 0, 0);
}


LONG CurrentDone(void)
{
    return InterlockedCompareExchange(&g_engine.done, 0, 0);
}


static int HoldMsFor(int intervalMs)
{
    int hold = intervalMs / 2;
    if (hold < 1) {
        hold = 1;
    }
    if (hold > 15) {
        hold = 15;
    }
    return hold;
}


static LONGLONG QpcNow(void)
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}


static LONGLONG QpcAfterMs(int ms)
{
    return QpcNow() + (LONGLONG)ms * g_engine.qpcFreq.QuadPart / 1000;
}


static void DelayUntilQpc(LONGLONG target)
{
    LARGE_INTEGER now;
    LONGLONG rem;
    LONGLONG remMs;

    for (;;) {
        QueryPerformanceCounter(&now);
        rem = target - now.QuadPart;
        if (rem <= 0) {
            break;
        }
        remMs = rem * 1000 / g_engine.qpcFreq.QuadPart;
        if (remMs >= 3) {
            Sleep((DWORD)(remMs - 2));
        } else {
            YieldProcessor();
        }
    }
}


static BOOL WaitUntilOrStop(LONGLONG target)
{
    LARGE_INTEGER now;
    LONGLONG rem;
    LONGLONG remMs;

    for (;;) {
        if (g_engine.stopReq) {
            return FALSE;
        }
        QueryPerformanceCounter(&now);
        rem = target - now.QuadPart;
        if (rem <= 0) {
            return TRUE;
        }
        remMs = rem * 1000 / g_engine.qpcFreq.QuadPart;
        if (remMs >= 3) {
            DWORD wr = WaitForSingleObject(g_engine.stopEvent, (DWORD)(remMs - 2));
            if (wr == WAIT_OBJECT_0) {
                return FALSE;
            }
        } else {
            YieldProcessor();
        }
    }
}


static LONG NormalizeCoord(int pos, int origin, int size)
{
    LONG v;

    if (size <= 1) {
        return 0;
    }
    v = MulDiv(pos - origin, 65535, size - 1);
    if (v < 0) {
        v = 0;
    } else if (v > 65535) {
        v = 65535;
    }
    return v;
}


static DWORD MouseButtonFlag(int button, BOOL up)
{
    if (button == MOUSE_BUTTON_RIGHT) {
        return up ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_RIGHTDOWN;
    }
    if (button == MOUSE_BUTTON_MIDDLE) {
        return up ? MOUSEEVENTF_MIDDLEUP : MOUSEEVENTF_MIDDLEDOWN;
    }
    return up ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_LEFTDOWN;
}


static BOOL SendMouseClick(const Config *c, DWORD *err)
{
    INPUT in;
    DWORD down = MouseButtonFlag(c->mouseButton, FALSE);
    DWORD up = MouseButtonFlag(c->mouseButton, TRUE);
    int hold = HoldMsFor(c->intervalMs);

    ZeroMemory(&in, sizeof(in));
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = down;
    if (c->fixedPos) {
        int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
        int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
        int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        in.mi.dx = NormalizeCoord(c->x, vx, vw);
        in.mi.dy = NormalizeCoord(c->y, vy, vh);
        in.mi.dwFlags |= MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
    }
    if (SendInput(1, &in, sizeof(in)) != 1) {
        *err = GetLastError();
        return FALSE;
    }

    DelayUntilQpc(QpcAfterMs(hold));

    ZeroMemory(&in, sizeof(in));
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = up;
    if (SendInput(1, &in, sizeof(in)) != 1) {
        *err = GetLastError();
        return FALSE;
    }
    return TRUE;
}


static void FillKeyInput(INPUT *in, const KeyDef *key, BOOL isUp)
{
    ZeroMemory(in, sizeof(*in));
    in->type = INPUT_KEYBOARD;
    if (key->scan != 0) {
        in->ki.wScan = (WORD)(key->scan & 0xFF);
        in->ki.dwFlags = KEYEVENTF_SCANCODE;
        if (key->ext) {
            in->ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
        }
    } else {
        in->ki.wVk = (WORD)(key->vk & 0xFF);
    }
    if (isUp) {
        in->ki.dwFlags |= KEYEVENTF_KEYUP;
    }
}


static BOOL SendKeyPress(const KeyDef *key, int intervalMs, DWORD *err)
{
    INPUT in;
    int hold = HoldMsFor(intervalMs);

    FillKeyInput(&in, key, FALSE);
    if (SendInput(1, &in, sizeof(in)) != 1) {
        *err = GetLastError();
        return FALSE;
    }

    DelayUntilQpc(QpcAfterMs(hold));

    FillKeyInput(&in, key, TRUE);
    if (SendInput(1, &in, sizeof(in)) != 1) {
        *err = GetLastError();
        return FALSE;
    }
    return TRUE;
}


static BOOL PerformAction(const Config *c, LONG index, DWORD *err)
{
    const KeyDef *key;

    if (c->mode == MODE_MOUSE) {
        return SendMouseClick(c, err);
    }
    if (c->keyCount <= 0) {
        *err = ERROR_INVALID_PARAMETER;
        return FALSE;
    }
    key = &c->keys[index % c->keyCount];
    return SendKeyPress(key, c->intervalMs, err);
}


static DWORD WINAPI ClickWorker(LPVOID param)
{
    Config cfg = g_engine.activeCfg;
    LONG done = 0;
    DWORD err;
    LONGLONG periodTicks;

    (void)param;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);

    if (cfg.delaySec > 0) {
        for (;;) {
            ULONGLONG now;
            ULONGLONG rem;
            DWORD waitMs;

            if (g_engine.stopReq) {
                InterlockedExchange(&g_engine.state, ENG_STOPPED);
                return 0;
            }
            now = GetTickCount64();
            if (now >= g_engine.countdownEnd) {
                break;
            }
            rem = g_engine.countdownEnd - now;
            waitMs = rem > 15 ? 15 : (DWORD)rem;
            if (waitMs == 0) {
                waitMs = 1;
            }
            WaitForSingleObject(g_engine.stopEvent, waitMs);
        }
    }

    if (g_engine.stopReq) {
        InterlockedExchange(&g_engine.state, ENG_STOPPED);
        return 0;
    }

    g_engine.runStartTick = GetTickCount64();
    InterlockedExchange(&g_engine.state, ENG_RUNNING);
    periodTicks = (LONGLONG)cfg.intervalMs * g_engine.qpcFreq.QuadPart / 1000;

    for (;;) {
        LONGLONG t0;

        if (g_engine.stopReq) {
            InterlockedExchange(&g_engine.state, ENG_STOPPED);
            return 0;
        }

        t0 = QpcNow();
        err = 0;
        if (!PerformAction(&cfg, done, &err)) {
            g_engine.finishElapsed = GetTickCount64() - g_engine.runStartTick;
            InterlockedExchange(&g_engine.failCode, (LONG)(err != 0 ? err : ERROR_ACCESS_DENIED));
            InterlockedExchange(&g_engine.state, ENG_FAILED);
            return 0;
        }

        ++done;
        InterlockedExchange(&g_engine.done, done);

        if (cfg.repeatCount > 0 && done >= cfg.repeatCount) {
            g_engine.finishElapsed = GetTickCount64() - g_engine.runStartTick;
            InterlockedExchange(&g_engine.state, ENG_FINISHED);
            return 0;
        }

        if (!WaitUntilOrStop(t0 + periodTicks)) {
            InterlockedExchange(&g_engine.state, ENG_STOPPED);
            return 0;
        }
    }
}


void CleanupFinishedWorkerIfDone(void)
{
    if (g_engine.thread != NULL) {
        if (WaitForSingleObject(g_engine.thread, 0) == WAIT_OBJECT_0) {
            CloseHandle(g_engine.thread);
            g_engine.thread = NULL;
            if (g_hwnd != NULL) {
                KillTimer(g_hwnd, TIMER_ENGINE);
            }
            SetThreadExecutionState(ES_CONTINUOUS);
        }
    }
}


void StopEngineEx(BOOL updateUi)
{
    EngineState old = (EngineState)CurrentState();
    BOOL wasActive = IsActiveState((LONG)old);
    BOOL wasCountdown = old == ENG_COUNTDOWN;

    if (g_engine.thread != NULL) {
        InterlockedExchange(&g_engine.stopReq, 1);
        if (g_engine.stopEvent != NULL) {
            SetEvent(g_engine.stopEvent);
        }
        WaitForSingleObject(g_engine.thread, INFINITE);
        CloseHandle(g_engine.thread);
        g_engine.thread = NULL;
    }
    if (g_hwnd != NULL) {
        KillTimer(g_hwnd, TIMER_ENGINE);
    }
    if (wasActive) {
        InterlockedExchange(&g_engine.state, ENG_STOPPED);
        g_stoppedFromCountdown = wasCountdown;
    }
    SetThreadExecutionState(ES_CONTINUOUS);

    if (updateUi) {
        RefreshControlStates();
        InvalidateAll();
    }
}


void StartEngine(void)
{
    CleanupFinishedWorkerIfDone();
    if (g_engine.thread != NULL) {
        StopEngineEx(TRUE);
    }
    CancelPick(FALSE);
    g_stoppedFromCountdown = FALSE;

    if (!ValidateConfig()) {
        InterlockedExchange(&g_engine.state, ENG_IDLE);
        g_stoppedFromCountdown = FALSE;
        InvalidateAll();
        return;
    }

    ClearError();
    CancelCapture();
    SetFocus(g_hwnd);

    g_engine.activeCfg = g_cfg;
    InterlockedExchange(&g_engine.done, 0);
    InterlockedExchange(&g_engine.stopReq, 0);
    InterlockedExchange(&g_engine.failCode, 0);
    g_engine.runStartTick = 0;
    g_engine.finishElapsed = 0;
    ResetEvent(g_engine.stopEvent);
    g_engine.countdownEnd = GetTickCount64() + (ULONGLONG)g_engine.activeCfg.delaySec * 1000ULL;
    InterlockedExchange(&g_engine.state,
                        g_engine.activeCfg.delaySec > 0 ? ENG_COUNTDOWN : ENG_RUNNING);

    RefreshControlStates();
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);
    g_engine.thread = CreateThread(NULL, 0, ClickWorker, NULL, 0, NULL);
    if (g_engine.thread == NULL) {
        InterlockedExchange(&g_engine.failCode, (LONG)GetLastError());
        InterlockedExchange(&g_engine.state, ENG_FAILED);
        SetThreadExecutionState(ES_CONTINUOUS);
        RefreshControlStates();
        InvalidateAll();
        return;
    }
    SetTimer(g_hwnd, TIMER_ENGINE, 30, NULL);
    InvalidateAll();
}


void HandleToggle(void)
{
    LONG s = CurrentState();
    if (IsActiveState(s)) {
        StopEngineEx(TRUE);
    } else {
        StartEngine();
    }
}
