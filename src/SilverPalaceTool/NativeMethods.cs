using System.Runtime.InteropServices;
using System.Text;

namespace SilverPalaceTool;

/// <summary>
/// 对 C++ 模块 SilverPalaceWindow.dll 的 P/Invoke 封装。
/// </summary>
internal static class NativeMethods
{
    internal const string DllName = "SilverPalaceWindow.dll";

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    internal struct SPWindowInfo
    {
        public IntPtr hwnd;

        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)]
        public string Title;

        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)]
        public string ClassName;

        public int ClientWidth;
        public int ClientHeight;
        public int WindowWidth;
        public int WindowHeight;

        [MarshalAs(UnmanagedType.Bool)]
        public bool Minimized;

        [MarshalAs(UnmanagedType.Bool)]
        public bool Maximized;
    }

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr SP_FindGameWindow();

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    [return: MarshalAs(UnmanagedType.Bool)]
    internal static extern bool SP_GetWindowInfo(
        ref SPWindowInfo info,
        [MarshalAs(UnmanagedType.LPWStr)] StringBuilder error,
        int errorCapacity);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    [return: MarshalAs(UnmanagedType.Bool)]
    internal static extern bool SP_ApplyResolution(
        IntPtr hwnd,
        int width,
        int height,
        [MarshalAs(UnmanagedType.LPWStr)] StringBuilder error,
        int errorCapacity);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    [return: MarshalAs(UnmanagedType.Bool)]
    internal static extern bool SP_RestoreWindow(
        IntPtr hwnd,
        [MarshalAs(UnmanagedType.LPWStr)] StringBuilder error,
        int errorCapacity);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern void SP_ClearCache();

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    internal static extern IntPtr SP_GetVersion();

    [DllImport("user32.dll")]
    internal static extern bool ReleaseCapture();

    [DllImport("user32.dll", CharSet = CharSet.Auto)]
    internal static extern IntPtr SendMessage(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam);
}
