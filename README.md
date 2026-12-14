# silver-palace-window-resizer

A community window resizer for Silver Palace (白银之城窗口大小修改器)。

自动识别 `SilverPalace` 标题、`UnrealWindow` 类名的游戏窗口，一键把客户区切换到目标分辨率。

## 功能

- 自动查找游戏窗口句柄，实时显示句柄、标题/类名和当前客户区尺寸
- 分辨率：720p / 1080p / 1440p / 2160p / 4320p，每行独立「应用」按钮
- 应用后窗口居中于当前显示器工作区，不置顶；支持「恢复原尺寸」
- WPF 界面：深色紫蓝青风格，启动居中，按住 Alt + 左键可在任意位置拖动窗口
- C++ Win32 动态库负责窗口枚举、句柄获取与分辨率调整；WPF 通过 P/Invoke 调用

## 目录结构

```
native/                     C++ 窗口模块（MinGW 编译）
  SilverPalaceWindow.h/.cpp
  build.bat
src/SilverPalaceTool/       WPF 应用（.NET 8）
Assets/ico/                 logo 资源
build-all.bat               构建 C++ 模块 + WPF 应用
publish.bat                 发布自包含单文件 exe 到 publish/
```

## 构建

需要 MinGW-w64（默认 `C:\mingw64\bin`）与 .NET SDK 8.0+。

```
build-all.bat     # 普通构建，输出 bin/Release/net8.0-windows/
publish.bat       # 自包含单文件发布，输出 publish/SilverPalaceTool.exe
```

publish.bat 生成的是约 69 MB 的单文件 exe，内含 .NET 8 运行时、logo 和 C++ 模块，无需在目标机器安装 .NET。

## 使用

1. 启动游戏，进入窗口化或无边框窗口模式（独占全屏无法调整）
2. 运行 SilverPalaceTool.exe，确认状态显示「已连接窗口」
3. 点击目标分辨率右侧的「应用」；如要还原，点「恢复原尺寸」

## 实现要点

- `native/SilverPalaceWindow.cpp`：EnumWindows 按标题/类名匹配窗口；AdjustWindowRectExForDpi + 客户区二次校准保证像素精确；SWP_NOZORDER 保持原有 Z 顺序
- WPF 端把 C++ DLL 作为嵌入资源，运行时用 DllImportResolver 动态提取加载，解决单文件发布下原生库冲突问题

## License

MIT
