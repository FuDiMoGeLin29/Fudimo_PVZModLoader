using Avalonia;
using System;
using System.Runtime.CompilerServices;

namespace Fudimo_PVZModLoader_Launcher;

class Program
{
    [STAThread]
    public static int Main(string[] args)
    {
        // 普通 .NET 调试使用 SDK 输出的 DLL，NativeAOT 从 EXE 中取出界面依赖。
        if (!RuntimeFeature.IsDynamicCodeSupported)
        {
            try { LauncherNative.Load(); }
            catch (Exception e)
            {
                LauncherNative.MessageBox(0, "无法初始化启动器的界面组件。\n\n" + e.Message,
                    "Fudimo Launcher", 0x10);
                return 1;
            }
        }
        return BuildAvaloniaApp().StartWithClassicDesktopLifetime(args);
    }

    // Avalonia configuration, don't remove; also used by visual designer.
    public static AppBuilder BuildAvaloniaApp()
        => AppBuilder.Configure<App>()
            .UsePlatformDetect()
            .WithInterFont()
            .LogToTrace();
}
