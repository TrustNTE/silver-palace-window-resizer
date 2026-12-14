using System.ComponentModel;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Threading;

namespace SilverPalaceTool;

public sealed class ResolutionPreset
{
    public ResolutionPreset(string name, string label, string pixelSize, int width, int height)
    {
        Name = name;
        Label = label;
        PixelSize = pixelSize;
        Width = width;
        Height = height;
    }

    public string Name { get; }
    public string Label { get; }
    public string PixelSize { get; }
    public int Width { get; }
    public int Height { get; }
}

public partial class MainWindow : Window, INotifyPropertyChanged
{
    private static readonly Brush OkBrush = new SolidColorBrush(Color.FromRgb(0x3D, 0xD3, 0x99));
    private static readonly Brush WarnBrush = new SolidColorBrush(Color.FromRgb(0xFB, 0xBF, 0x24));
    private static readonly Brush ErrorBrush = new SolidColorBrush(Color.FromRgb(0xF8, 0x71, 0x71));

    private readonly DispatcherTimer _timer;
    private IntPtr _handle = IntPtr.Zero;

    private Brush _statusBrush = WarnBrush;
    private string _statusText = "未检测到窗口";
    private string _statusMessage = "正在查找 SilverPalace 窗口…";
    private string _handleText = "—";
    private string _windowInfoText = "等待游戏窗口启动";
    private string _clientSizeText = "—";
    private string _versionText = "v—";

    public event PropertyChangedEventHandler? PropertyChanged;

    public MainWindow()
    {
        InitializeComponent();
        DataContext = this;

        Presets =
        [
            new ResolutionPreset("720p / HD", "高清", "1280 × 720", 1280, 720),
            new ResolutionPreset("1080p / Full HD", "全高清", "1920 × 1080", 1920, 1080),
            new ResolutionPreset("1440p / 2K QHD", "2K 四倍高清", "2560 × 1440", 2560, 1440),
            new ResolutionPreset("2160p / 4K UHD", "4K 超高清", "3840 × 2160", 3840, 2160),
            new ResolutionPreset("4320p / 8K UHD", "8K 超高清", "7680 × 4320", 7680, 4320),
        ];

        LoadVersion();
        RefreshWindowState(silent: true);

        _timer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1.5) };
        _timer.Tick += (_, _) => RefreshWindowState(silent: true);
        _timer.Start();

        Closed += (_, _) => _timer.Stop();
    }

    public IReadOnlyList<ResolutionPreset> Presets { get; }

    public Brush StatusBrush
    {
        get => _statusBrush;
        set => SetField(ref _statusBrush, value);
    }

    public string StatusText
    {
        get => _statusText;
        set => SetField(ref _statusText, value);
    }

    public string StatusMessage
    {
        get => _statusMessage;
        set => SetField(ref _statusMessage, value);
    }

    public string HandleText
    {
        get => _handleText;
        set => SetField(ref _handleText, value);
    }

    public string WindowInfoText
    {
        get => _windowInfoText;
        set => SetField(ref _windowInfoText, value);
    }

    public string ClientSizeText
    {
        get => _clientSizeText;
        set => SetField(ref _clientSizeText, value);
    }

    public string VersionText
    {
        get => _versionText;
        set => SetField(ref _versionText, value);
    }

    private void LoadVersion()
    {
        try
        {
            var versionPtr = NativeMethods.SP_GetVersion();
            var version = Marshal.PtrToStringUni(versionPtr) ?? "1.0.0";
            VersionText = $"v{version} · C++ 模块已加载";
        }
        catch (Exception ex)
        {
            VersionText = "C++ 模块未加载";
            StatusMessage = "无法加载 SilverPalaceWindow.dll：" + ex.Message;
            StatusBrush = ErrorBrush;
        }
    }

    private void RefreshWindowState(bool silent)
    {
        var info = new NativeMethods.SPWindowInfo();
        var error = new StringBuilder(512);

        try
        {
            if (!NativeMethods.SP_GetWindowInfo(ref info, error, error.Capacity))
            {
                _handle = IntPtr.Zero;
                HandleText = "—";
                WindowInfoText = error.ToString();
                ClientSizeText = "—";
                StatusBrush = WarnBrush;
                StatusText = "未检测到窗口";
                if (!silent)
                {
                    StatusMessage = error.ToString();
                }
                return;
            }

            _handle = info.hwnd;
            HandleText = $"0x{info.hwnd.ToInt64():X}";
            WindowInfoText = $"{info.Title}   |   {info.ClassName}";
            ClientSizeText = $"{info.ClientWidth} × {info.ClientHeight}";
            StatusBrush = OkBrush;
            StatusText = "已连接窗口";

            if (!silent)
            {
                StatusMessage = $"已定位窗口 0x{info.hwnd.ToInt64():X}（{info.ClassName}）";
            }
        }
        catch (Exception ex)
        {
            StatusBrush = ErrorBrush;
            StatusText = "模块错误";
            if (!silent)
            {
                StatusMessage = "读取窗口信息失败：" + ex.Message;
            }
        }
    }

    private void Refresh_Click(object sender, RoutedEventArgs e)
    {
        try
        {
            NativeMethods.SP_ClearCache();
        }
        catch (Exception ex)
        {
            StatusMessage = "清理窗口缓存失败：" + ex.Message;
            return;
        }
        RefreshWindowState(silent: false);
    }

    private void Apply_Click(object sender, RoutedEventArgs e)
    {
        if (sender is not Button button || button.Tag is not ResolutionPreset preset)
        {
            return;
        }

        var error = new StringBuilder(512);
        try
        {
            bool ok = NativeMethods.SP_ApplyResolution(
                _handle, preset.Width, preset.Height, error, error.Capacity);

            if (ok)
            {
                StatusBrush = OkBrush;
                StatusMessage = $"已应用 {preset.Name} · {preset.PixelSize}";
                RefreshWindowState(silent: true);
            }
            else
            {
                StatusBrush = ErrorBrush;
                StatusMessage = error.ToString();
            }
        }
        catch (Exception ex)
        {
            StatusBrush = ErrorBrush;
            StatusMessage = "应用分辨率失败：" + ex.Message;
        }
    }

    private void Restore_Click(object sender, RoutedEventArgs e)
    {
        var error = new StringBuilder(512);
        try
        {
            bool ok = NativeMethods.SP_RestoreWindow(_handle, error, error.Capacity);
            if (ok)
            {
                StatusBrush = OkBrush;
                StatusMessage = "窗口已恢复到调整前的尺寸与位置";
                RefreshWindowState(silent: true);
            }
            else
            {
                StatusBrush = WarnBrush;
                StatusMessage = error.ToString();
            }
        }
        catch (Exception ex)
        {
            StatusBrush = ErrorBrush;
            StatusMessage = "恢复窗口失败：" + ex.Message;
        }
    }

    /// <summary>
    /// 按住 Alt 在窗口任意位置按下左键即可拖动窗口（包括内容区）。
    /// </summary>
    private void Window_PreviewMouseLeftButtonDown(object sender, MouseButtonEventArgs e)
    {
        if (!Keyboard.IsKeyDown(Key.LeftAlt) && !Keyboard.IsKeyDown(Key.RightAlt))
        {
            return;
        }

        NativeMethods.ReleaseCapture();
        NativeMethods.SendMessage(
            new WindowInteropHelper(this).Handle,
            0x0112,             // WM_SYSCOMMAND
            (IntPtr)0xF012,     // SC_MOVE + HTCAPTION
            IntPtr.Zero);
        e.Handled = true;
    }

    private void Minimize_Click(object sender, RoutedEventArgs e) => WindowState = WindowState.Minimized;

    private void Close_Click(object sender, RoutedEventArgs e) => Close();

    private void SetField<T>(ref T field, T value, [CallerMemberName] string? propertyName = null)
    {
        if (EqualityComparer<T>.Default.Equals(field, value))
        {
            return;
        }
        field = value;
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(propertyName));
    }
}
