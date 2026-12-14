#define SPWINDOW_EXPORTS
#include "SilverPalaceWindow.h"

#include <cwchar>
#include <cstdio>

namespace {

const wchar_t kTargetTitle[] = L"SilverPalace";
const wchar_t kTargetClass[] = L"UnrealWindow";

HWND g_cachedWindow = NULL;

/* 每个窗口只保存一份原始状态，供“恢复”按钮使用。 */
struct SavedState {
    HWND             hwnd;
    WINDOWPLACEMENT  placement;
    bool             valid;
};

SavedState g_saved = { NULL, { 0 }, false };

struct FindContext {
    HWND best;
    int  bestScore;
};

void WriteError(wchar_t* error, int capacity, const wchar_t* message) {
    if (error == NULL || capacity <= 0) {
        return;
    }
    lstrcpynW(error, message != NULL ? message : L"未知错误", capacity);
}

void WriteLastError(wchar_t* error, int capacity, const wchar_t* prefix, DWORD code) {
    wchar_t buffer[SP_ERROR_MAX] = { 0 };
    DWORD length = FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, code, 0, buffer, SP_ERROR_MAX, NULL);

    if (length == 0) {
        swprintf_s(buffer, SP_ERROR_MAX, L"%s（错误码 %lu）", prefix, code);
    } else {
        while (length > 0 && (buffer[length - 1] == L'\r' || buffer[length - 1] == L'\n')) {
            buffer[--length] = L'\0';
        }
        swprintf_s(buffer, SP_ERROR_MAX, L"%s：%s（错误码 %lu）", prefix, buffer, code);
    }
    WriteError(error, capacity, buffer);
}

int ScoreWindow(HWND hwnd) {
    wchar_t className[SP_CLASS_MAX] = { 0 };
    wchar_t title[SP_TITLE_MAX] = { 0 };

    GetClassNameW(hwnd, className, SP_CLASS_MAX);
    GetWindowTextW(hwnd, title, SP_TITLE_MAX);

    const bool classMatch = (lstrcmpiW(className, kTargetClass) == 0);
    const bool titleExact = (lstrcmpiW(title, kTargetTitle) == 0);
    const bool titleLoose = (wcsstr(title, kTargetTitle) != NULL);

    if (classMatch && titleExact) {
        return 3;
    }
    if (classMatch && titleLoose) {
        return 2;
    }
    if (titleExact) {
        return 2;
    }
    if (classMatch) {
        return 1;
    }
    return 0;
}

BOOL CALLBACK EnumGameWindows(HWND hwnd, LPARAM lParam) {
    FindContext* context = reinterpret_cast<FindContext*>(lParam);
    if (!IsWindow(hwnd)) {
        return TRUE;
    }

    const int score = ScoreWindow(hwnd);
    if (score >= 2 && score > context->bestScore) {
        context->best = hwnd;
        context->bestScore = score;
    }
    return TRUE;
}

HWND FindWindowInternal() {
    if (g_cachedWindow != NULL && IsWindow(g_cachedWindow)) {
        return g_cachedWindow;
    }

    g_cachedWindow = NULL;
    FindContext context = { NULL, 0 };
    EnumWindows(EnumGameWindows, reinterpret_cast<LPARAM>(&context));

    if (context.best != NULL) {
        g_cachedWindow = context.best;
    }
    return g_cachedWindow;
}

typedef UINT (WINAPI *GetDpiForWindowFn)(HWND);
typedef BOOL (WINAPI *AdjustWindowRectExForDpiFn)(LPRECT, DWORD, BOOL, DWORD, UINT);

UINT GetDpiForWindowSafe(HWND hwnd) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32 != NULL) {
        GetDpiForWindowFn fn = reinterpret_cast<GetDpiForWindowFn>(
            GetProcAddress(user32, "GetDpiForWindow"));
        if (fn != NULL) {
            return fn(hwnd);
        }
    }

    HDC dc = GetDC(hwnd);
    if (dc == NULL) {
        return 96;
    }
    const UINT dpi = static_cast<UINT>(GetDeviceCaps(dc, LOGPIXELSX));
    ReleaseDC(hwnd, dc);
    return dpi;
}

void ComputeWindowRect(HWND hwnd, int clientWidth, int clientHeight, RECT* rect) {
    rect->left = 0;
    rect->top = 0;
    rect->right = clientWidth;
    rect->bottom = clientHeight;

    const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
    const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
    const BOOL hasMenu = (GetMenu(hwnd) != NULL) ? TRUE : FALSE;
    const UINT dpi = GetDpiForWindowSafe(hwnd);

    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    AdjustWindowRectExForDpiFn forDpi = NULL;
    if (user32 != NULL) {
        forDpi = reinterpret_cast<AdjustWindowRectExForDpiFn>(
            GetProcAddress(user32, "AdjustWindowRectExForDpi"));
    }

    if (forDpi != NULL) {
        forDpi(rect, style, hasMenu, exStyle, dpi);
    } else {
        AdjustWindowRectEx(rect, style, hasMenu, exStyle);
    }
}

void GetCenteredPosition(HWND hwnd, int targetWidth, int targetHeight, int* x, int* y) {
    MONITORINFO monitorInfo;
    monitorInfo.cbSize = sizeof(MONITORINFO);
    HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);

    if (monitor != NULL && GetMonitorInfoW(monitor, &monitorInfo)) {
        const int workWidth = monitorInfo.rcWork.right - monitorInfo.rcWork.left;
        const int workHeight = monitorInfo.rcWork.bottom - monitorInfo.rcWork.top;
        *x = (targetWidth >= workWidth)
            ? monitorInfo.rcWork.left
            : monitorInfo.rcWork.left + (workWidth - targetWidth) / 2;
        *y = (targetHeight >= workHeight)
            ? monitorInfo.rcWork.top
            : monitorInfo.rcWork.top + (workHeight - targetHeight) / 2;
        return;
    }

    *x = (GetSystemMetrics(SM_CXSCREEN) - targetWidth) / 2;
    *y = (GetSystemMetrics(SM_CYSCREEN) - targetHeight) / 2;
}

void RememberOriginalState(HWND hwnd) {
    if (g_saved.valid && g_saved.hwnd == hwnd) {
        return;
    }

    WINDOWPLACEMENT placement = { 0 };
    placement.length = sizeof(WINDOWPLACEMENT);
    if (GetWindowPlacement(hwnd, &placement)) {
        g_saved.hwnd = hwnd;
        g_saved.placement = placement;
        g_saved.valid = true;
    }
}

} // namespace

extern "C" HWND SP_FindGameWindow(void) {
    return FindWindowInternal();
}

extern "C" int SP_GetWindowInfo(SPWindowInfo* info, wchar_t* error, int errorCapacity) {
    if (info == NULL) {
        WriteError(error, errorCapacity, L"窗口信息缓冲区为空");
        return 0;
    }

    HWND hwnd = info->hwnd;
    if (hwnd == NULL || !IsWindow(hwnd)) {
        hwnd = FindWindowInternal();
    }
    if (hwnd == NULL) {
        WriteError(error, errorCapacity, L"未找到标题为 SilverPalace、类名为 UnrealWindow 的窗口");
        return 0;
    }

    ZeroMemory(info, sizeof(SPWindowInfo));
    info->hwnd = hwnd;

    GetWindowTextW(hwnd, info->title, SP_TITLE_MAX);
    GetClassNameW(hwnd, info->className, SP_CLASS_MAX);

    RECT clientRect = { 0 };
    RECT windowRect = { 0 };
    if (!GetClientRect(hwnd, &clientRect) || !GetWindowRect(hwnd, &windowRect)) {
        WriteLastError(error, errorCapacity, L"读取窗口尺寸失败", GetLastError());
        return 0;
    }

    info->clientWidth = static_cast<int>(clientRect.right - clientRect.left);
    info->clientHeight = static_cast<int>(clientRect.bottom - clientRect.top);
    info->windowWidth = static_cast<int>(windowRect.right - windowRect.left);
    info->windowHeight = static_cast<int>(windowRect.bottom - windowRect.top);
    info->minimized = IsIconic(hwnd);
    info->maximized = IsZoomed(hwnd);

    return 1;
}

extern "C" BOOL SP_ApplyResolution(HWND hwnd, int width, int height, wchar_t* error, int errorCapacity) {
    if (width < 320 || height < 240 || width > 16384 || height > 16384) {
        WriteError(error, errorCapacity, L"分辨率参数超出有效范围");
        return FALSE;
    }

    if (hwnd == NULL || !IsWindow(hwnd)) {
        hwnd = FindWindowInternal();
    }
    if (hwnd == NULL) {
        WriteError(error, errorCapacity, L"未找到游戏窗口，请确认 SilverPalace 已启动");
        return FALSE;
    }

    RememberOriginalState(hwnd);

    if (IsIconic(hwnd) || IsZoomed(hwnd)) {
        ShowWindow(hwnd, SW_RESTORE);
    }

    RECT target = { 0 };
    ComputeWindowRect(hwnd, width, height, &target);

    int targetWidth = static_cast<int>(target.right - target.left);
    int targetHeight = static_cast<int>(target.bottom - target.top);

    int x = 0;
    int y = 0;
    GetCenteredPosition(hwnd, targetWidth, targetHeight, &x, &y);

    /* SWP_NOZORDER：保持原有 Z 顺序，不把游戏窗口置顶。 */
    BOOL result = SetWindowPos(
        hwnd,
        HWND_TOP,
        x,
        y,
        targetWidth,
        targetHeight,
        SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);

    if (!result) {
        WriteLastError(error, errorCapacity, L"调整窗口大小失败", GetLastError());
        return FALSE;
    }

    /* 某些窗口的边框/标题栏由 DWM 扩展绘制，首次计算会有偏差；按实际客户区再校准。 */
    for (int attempt = 0; attempt < 3; ++attempt) {
        RECT actualClient = { 0 };
        if (!GetClientRect(hwnd, &actualClient)) {
            break;
        }

        const int actualWidth = static_cast<int>(actualClient.right - actualClient.left);
        const int actualHeight = static_cast<int>(actualClient.bottom - actualClient.top);
        if (actualWidth == width && actualHeight == height) {
            break;
        }

        targetWidth += (width - actualWidth);
        targetHeight += (height - actualHeight);
        if (targetWidth < 1 || targetHeight < 1) {
            break;
        }

        GetCenteredPosition(hwnd, targetWidth, targetHeight, &x, &y);
        result = SetWindowPos(
            hwnd,
            HWND_TOP,
            x,
            y,
            targetWidth,
            targetHeight,
            SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        if (!result) {
            WriteLastError(error, errorCapacity, L"校准窗口客户区失败", GetLastError());
            return FALSE;
        }
    }

    UpdateWindow(hwnd);
    g_cachedWindow = hwnd;
    return TRUE;
}

extern "C" BOOL SP_RestoreWindow(HWND hwnd, wchar_t* error, int errorCapacity) {
    if (hwnd == NULL || !IsWindow(hwnd)) {
        hwnd = FindWindowInternal();
    }
    if (hwnd == NULL) {
        WriteError(error, errorCapacity, L"未找到游戏窗口");
        return FALSE;
    }
    if (!g_saved.valid || g_saved.hwnd != hwnd) {
        WriteError(error, errorCapacity, L"该窗口还没有被本工具调整过，无需恢复");
        return FALSE;
    }

    if (!SetWindowPlacement(hwnd, &g_saved.placement)) {
        WriteLastError(error, errorCapacity, L"恢复窗口失败", GetLastError());
        return FALSE;
    }

    UpdateWindow(hwnd);
    return TRUE;
}

extern "C" void SP_ClearCache(void) {
    g_cachedWindow = NULL;
    g_saved.valid = false;
    g_saved.hwnd = NULL;
}

extern "C" const wchar_t* SP_GetVersion(void) {
    return L"1.0.0";
}
