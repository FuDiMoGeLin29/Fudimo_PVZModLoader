using Avalonia;
using Avalonia.Controls;
using Avalonia.Headless;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Themes.Fluent;
using Avalonia.Threading;
using Avalonia.VisualTree;
using System;
using System.IO;
using System.Linq;

namespace Fudimo_PVZModLoader_Launcher;

public sealed class TestApp : Application
{
    public override void Initialize() => Styles.Add(new FluentTheme());
}

internal static class Program
{
    private static void Check(bool ok, string label)
    {
        if (!ok) throw new InvalidOperationException(label);
        Console.WriteLine("PASS UI: " + label);
    }

    private static void Click(Button button) => button.RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
    private static void Dispatch() => Dispatcher.UIThread.RunJobs();

    [STAThread]
    public static void Main()
    {
        AppBuilder.Configure<TestApp>().UseSkia()
            .UseHeadless(new AvaloniaHeadlessPlatformOptions { UseHeadlessDrawing = false })
            .SetupWithoutStarting();
        var temp = Directory.CreateTempSubdirectory("FudimoConfig-");
        try { Verify(temp.FullName); }
        finally { temp.Delete(true); }
    }

    private static void Verify(string root)
    {
        string dir = Directory.CreateDirectory(Path.Combine(root, "mods", "Sample")).FullName;
        string binary = Path.Combine(dir, "Sample.dll");
        string path = ModConfigFile.FileName(binary);
        string text = """
            [Config]
            ; @Label 每击败多少只僵尸掉落加号，0 为关闭
            ; @Fudimo BonusEvery int 0 10000 0
            BonusEvery=0
            ; @Label 统计面板背景不透明度
            ; @Fudimo PanelOpacity float 0.1 1 0.8
            PanelOpacity=0.8
            ; @Label 统计面板标题
            ; @Fudimo PanelTitle string 0 31 Pea shots
            PanelTitle=Pea shots
            ; @Label 开局显示统计面板
            ; @Fudimo ShowStats bool 0 1 false
            ShowStats=false
            ; @Label 按玩家累计射击次数
            ; @Fudimo TrackPlayerShots bool 0 1 false
            TrackPlayerShots=false
            [Keys]
            ; @Label 重载所有模组配置
            ; @Fudimo ReloadConfig key 0 255 119
            ReloadConfig=119
            ; @Label 重载数据包数值及掉落
            ; @Fudimo ReloadData key 0 255 120
            ReloadData=120
            ; @Label 显示或隐藏本关统计
            ; @Fudimo ToggleStats key 0 255 118
            ToggleStats=118
            """;
        File.WriteAllText(path, text);
        var file = new ModConfigFile(binary);
        var window = new ModConfigWindow("测试模组", file);
        var owner = new Window();
        owner.Show();
        var finished = window.ShowDialog<bool>(owner);
        Dispatch();
        Control Get(string name) => window.FindControl<Control>(name)!;
        var options = (StackPanel)Get("Options");
        var search = (TextBox)Get("Search");
        var save = (Button)Get("Apply");
        Check(!save.IsEnabled && options.Children.Count == 15, "eight settings");
        var number = options.GetVisualDescendants().OfType<TextBox>().First();
        number.Text = "-1";
        Dispatch();
        Check(!save.IsEnabled && file.Fields[0].Value == "-1", "invalid int");
        number.Text = "50";
        Dispatch();
        Check(save.IsEnabled, "valid int");

        options.GetVisualDescendants().OfType<ToggleSwitch>().First().IsChecked = true;
        Dispatch();
        Check(file.Fields[3].Value == "true", "toggle");
        search.Text = "重载";
        Dispatch();
        Check(options.Children.Count == 3, "search");
        var key = options.GetVisualDescendants().OfType<Button>().First();
        void Bind(PhysicalKey next)
        {
            Click(key);
            Dispatch();
            window.KeyPressQwerty(next, RawInputModifiers.None);
            window.KeyReleaseQwerty(next, RawInputModifiers.None);
            Dispatch();
        }
        Bind(PhysicalKey.F10);
        Check(file.Fields[5].Value == "121", "F10");
        Bind(PhysicalKey.Escape);
        Check(file.Fields[5].Value == "121" && !finished.IsCompleted, "cancel key change");
        Bind(PhysicalKey.Backspace);
        Check(file.Fields[5].Value == "0", "unbind");
        Click((Button)Get("ResetAll"));
        Dispatch();
        Check(!file.Changed, "restore defaults");
        search.Text = "";
        Dispatch();
        options.GetVisualDescendants().OfType<TextBox>().First().Text = "93";
        Dispatch();
        Click(save);
        Dispatch();
        Check(finished.IsCompletedSuccessfully && finished.Result && File.ReadAllText(path).Contains("BonusEvery=93"), "save and close");

        File.WriteAllText(path, text + "\n" + string.Join("", Enumerable.Range(0, 100).Select(i => $"K{i}=123\n")));
        file = new ModConfigFile(binary);
        window = new ModConfigWindow("测试模组", file);
        finished = window.ShowDialog<bool>(owner);
        Dispatch();
        Check(Get("Pages").IsVisible, "pagination");
        Click((Button)Get("Next"));
        Dispatch();
        Check(((TextBlock)Get("Page")).Text!.StartsWith("2 /"), "second page");
        Click((Button)Get("Cancel"));
        Dispatch();
        Check(finished.IsCompletedSuccessfully && !finished.Result, "cancel");
        owner.Close();
    }
}
