#ifndef SILVER_PALACE_WINDOW_H
#define SILVER_PALACE_WINDOW_H

#include <windows.h>

#ifdef SPWINDOW_EXPORTS
#define SP_API extern "C" __declspec(dllexport)
#else
#define SP_API extern "C" __declspec(dllimport)
#endif

#define SP_TITLE_MAX 256
#define SP_CLASS_MAX 256
#define SP_ERROR_MAX 512

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SPWindowInfo {
    HWND   hwnd;
    wchar_t title[SP_TITLE_MAX];
    wchar_t className[SP_CLASS_MAX];
    int    clientWidth;
    int    clientHeight;
    int    windowWidth;
    int    windowHeight;
    BOOL   minimized;
    BOOL   maximized;
} SPWindowInfo;

/* 按标题/类名查找游戏窗口；找到后返回 HWND，否则返回 NULL。 */
SP_API HWND SP_FindGameWindow(void);

/* 读取窗口信息。info->hwnd 为 NULL 时自动查找目标窗口。成功返回 1。 */
SP_API int SP_GetWindowInfo(SPWindowInfo* info, wchar_t* error, int errorCapacity);

/* 将目标窗口客户区调整为指定像素尺寸。成功返回 TRUE。 */
SP_API BOOL SP_ApplyResolution(HWND hwnd, int width, int height, wchar_t* error, int errorCapacity);

/* 恢复到首次调整分辨率之前的窗口位置与尺寸。成功返回 TRUE。 */
SP_API BOOL SP_RestoreWindow(HWND hwnd, wchar_t* error, int errorCapacity);

/* 清除已缓存的窗口句柄与原始位置信息，强制下次重新查找。 */
SP_API void SP_ClearCache(void);

/* 模块版本字符串。 */
SP_API const wchar_t* SP_GetVersion(void);

#ifdef __cplusplus
}
#endif

#endif /* SILVER_PALACE_WINDOW_H */
