using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;

namespace SilverPalaceTool;

/// <summary>
/// 将 C++ 模块作为嵌入资源随程序一起发布，并在运行时解析加载。
/// 这样单文件发布时不需要把原生库当作普通内容文件嵌入，避免与 WPF 原生库冲突。
/// </summary>
internal static class NativeLibraryLoader
{
    private const string ResourceName = "SilverPalace.Native.SilverPalaceWindow.dll";
    private const string ModuleName = "SilverPalaceWindow.dll";

    private static string? _extractedPath;

    internal static void Initialize()
    {
        NativeLibrary.SetDllImportResolver(
            typeof(NativeLibraryLoader).Assembly,
            Resolve);

        AppDomain.CurrentDomain.ProcessExit += (_, _) => Cleanup();
    }

    private static IntPtr Resolve(string libraryName, Assembly assembly, DllImportSearchPath? searchPath)
    {
        if (!string.Equals(libraryName, ModuleName, StringComparison.OrdinalIgnoreCase))
        {
            return IntPtr.Zero;
        }

        return NativeLibrary.Load(GetExtractedPath());
    }

    private static string GetExtractedPath()
    {
        if (_extractedPath != null && File.Exists(_extractedPath))
        {
            return _extractedPath;
        }

        using var stream = Assembly.GetExecutingAssembly()
            .GetManifestResourceStream(ResourceName);

        if (stream == null)
        {
            throw new InvalidOperationException($"嵌入资源 {ResourceName} 不存在");
        }

        var directory = Path.Combine(
            Path.GetTempPath(),
            $"SilverPalaceTool_{Environment.ProcessId}");
        Directory.CreateDirectory(directory);

        _extractedPath = Path.Combine(directory, ModuleName);
        using var file = File.Create(_extractedPath);
        stream.CopyTo(file);

        return _extractedPath;
    }

    private static void Cleanup()
    {
        if (_extractedPath == null)
        {
            return;
        }

        try
        {
            var directory = Path.GetDirectoryName(_extractedPath);
            if (directory != null && Directory.Exists(directory))
            {
                Directory.Delete(directory, recursive: true);
            }
        }
        catch
        {
            // 进程退出时 DLL 可能仍被占用，忽略清理失败。
        }
    }
}
