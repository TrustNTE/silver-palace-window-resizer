using System.Windows;

namespace SilverPalaceTool;

/// <summary>
/// Interaction logic for App.xaml
/// </summary>
public partial class App : Application
{
    protected override void OnStartup(StartupEventArgs e)
    {
        NativeLibraryLoader.Initialize();
        base.OnStartup(e);
    }
}
