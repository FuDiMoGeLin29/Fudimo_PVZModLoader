using Avalonia;
using Avalonia.Controls;
using Avalonia.Headless;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Threading;
using Avalonia.VisualTree;
using System;
using System.Collections.Specialized;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;

namespace Fudimo_PVZModLoader_Launcher;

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
        AppBuilder.Configure<App>().UseSkia()
            .UseHeadless(new AvaloniaHeadlessPlatformOptions { UseHeadlessDrawing = false })
            .SetupWithoutStarting();
        var temp = Directory.CreateTempSubdirectory("FudimoLauncher-");
        try
        {
            VerifyLauncher(temp.FullName);
            VerifyLongList(temp.FullName);
            VerifyMotion();
            Verify(temp.FullName);
        }
        finally { temp.Delete(true); }
    }

    private static void WaitFor(Func<bool> test)
    {
        var timer = System.Diagnostics.Stopwatch.StartNew();
        while (!test())
        {
            if (timer.Elapsed.TotalSeconds > 10) throw new TimeoutException("Launcher scan");
            Dispatch();
            System.Threading.Thread.Yield();
        }
        Dispatch();
    }

    private static void VerifyLauncher(string root)
    {
        // 主窗口的扫描、启停和设置只访问测试用的游戏目录。
        var game = Directory.CreateDirectory(Path.Combine(root, "Game")).FullName;
        foreach (var file in new[] { "PlantsVsZombies.exe", "Fudimo_PVZModLoader.dll", "RunGameAndInjectDll.dll" })
            File.WriteAllBytes(Path.Combine(game, file), []);
        const string missing = "MissingCore";
        for (int i = 1; i <= 5; i++)
        {
            var dir = Directory.CreateDirectory(Path.Combine(game, "mods", "Test" + i)).FullName;
            File.WriteAllText(Path.Combine(dir, "FudimoPack.ini"),
                $"ModId=Test{i}\nModName=Test {i}\nModVersion=1.0\nModAuthor=Garden\nModDescription=Description {i}\n" +
                (i == 5 ? $"DependModCount=1\nDependModId={missing}>=2\n" :
                 i == 4 ? "DependModCount=1\nDependModId=Test2\n" : "DependModCount=0\n"));
            if (i == 2 || i == 3)
            {
                File.AppendAllText(Path.Combine(dir, "FudimoPack.ini"), "ModIcon=art.png\nModCover=art.png\n");
                using var file = File.Create(Path.Combine(dir, "art.png"));
                if (i == 2)
                {
                    using var stream = Avalonia.Platform.AssetLoader.Open(
                        new Uri("avares://Fudimo_PVZModLoader_Launcher/Assets/Stamp.png"));
                    stream.CopyTo(file);
                }
                else file.Write(new byte[40]);
            }
            if (i == 1)
                File.WriteAllText(Path.Combine(dir, "FudimoConfig.ini"), "[Config]\nCount=10\n");
        }
        var settings = Path.Combine(root, "launcher.ini");
        File.WriteAllText(settings, $"GameDirectory={game}\nWindowWidth=1120\nWindowHeight=730\nSplitterDistance=604");
        var model = new ModCatalog(settings);
        var window = new MainWindow(model);
        window.Show();
        WaitFor(() => model.GameDirectory == game);
        T Get<T>(string name) where T : Control => window.FindControl<T>(name)!;
        var list = Get<ListBox>("Mods");
        var columns = Get<Grid>("CatalogView").ColumnDefinitions;
        Point Center(Control c) => c.TranslatePoint(new Point(c.Bounds.Width / 2, c.Bounds.Height / 2), window)!.Value;
        void Press(Control control)
        {
            var pos = Center(control);
            window.MouseMove(pos);
            window.MouseDown(pos, MouseButton.Left);
            window.MouseUp(pos, MouseButton.Left);
            Dispatch();
        }
        void Key(PhysicalKey key, RawInputModifiers modifiers = RawInputModifiers.None)
        {
            window.KeyPressQwerty(key, modifiers);
            window.KeyReleaseQwerty(key, modifiers);
            Dispatch();
        }

        Check(list.ItemCount == 5 && model.ProblemCount == 1 && Get<Button>("Launch").IsEnabled, "launcher catalog");
        var packMenu = Get<Button>("PackMenu");
        Check(packMenu.IsEnabled && packMenu.Flyout is MenuFlyout { Items.Count: 2 } && packMenu.Bounds.Width > 0,
            "mod pack import and export commands");
        Check(Math.Abs(columns[0].ActualWidth - 604) < 1 && Get<Button>("Configure").IsVisible, "restored columns and configuration");
        Check(Get<ScrollViewer>("Inspector").Extent.Height <= Get<ScrollViewer>("Inspector").Viewport.Height, "ordinary detail fits without scrolling");
        var portrait = Get<ModPicture>("Portrait");
        var cover = Get<ModPicture>("Cover");
        Check(!portrait.HasPicture && portrait.Index == 2 && !cover.IsVisible, "default icon and collapsed cover");
        list.SelectedIndex = 1;
        WaitFor(() => portrait.HasPicture && cover.HasPicture && cover.IsVisible);
        Check(list.GetVisualDescendants().OfType<ModPicture>().Count(c => c.HasPicture) == 1,
            "visible row and selected pack artwork");
        var mod = (ModCatalog.ModInfo)list.SelectedItem!;
        foreach (string path in new[] { "../Test2/art.png", @"..\Test2\art.png", Path.Combine(Path.GetDirectoryName(mod.DllPath)!, "art.png"),
            "@101", "missing.png", "art.png:stream", "art.png." })
        {
            var invalid = new ModCatalog.ModInfo { IsPack = true, DllPath = mod.DllPath, ModIcon = path };
            Check(ModArtwork.Load(invalid, false) == null, "reject " + path);
        }
        list.SelectedIndex = 2;
        Dispatch();
        Check(!portrait.HasPicture && !cover.IsVisible && Get<SelectableTextBlock>("Description").Text == "Description 3",
            "clear previous art on broken image");
        Check(ModArtwork.Load((ModCatalog.ModInfo)list.SelectedItem!, true) == null, "invalid image fallback");
        list.SelectedIndex = 1;
        list.SelectedIndex = 0;
        Dispatch();
        Check(!portrait.HasPicture && !cover.IsVisible && Get<SelectableTextBlock>("Description").Text == "Description 1",
            "quick selection does not retain artwork");
        list.SelectedIndex = 1;
        WaitFor(() => portrait.HasPicture && cover.IsVisible);
        list.SelectedIndex = 0;
        Dispatch();
        var splitter = window.GetVisualDescendants().OfType<GridSplitter>().Single();
        var origin = Center(splitter);
        var target = origin + new Point(40, 0);
        window.MouseMove(origin);
        window.MouseDown(origin, MouseButton.Left);
        window.MouseMove(target, RawInputModifiers.LeftMouseButton);
        window.MouseUp(target, MouseButton.Left);
        Dispatch();
        Check(columns[0].ActualWidth > 624, "resize catalog");
        Press(list.GetVisualDescendants().OfType<CheckBox>().First());
        Check(model.EnabledCount == 4 && File.ReadAllText(model.DisableModsFilePath).Contains("Test1"), "click row checkbox");
        Press(Get<Button>("Toggle"));
        Check(model.EnabledCount == 5, "toggle selected");
        Press(Get<Button>("DisableAll"));
        Check(model.EnabledCount == 0, "disable all");
        Press(Get<Button>("EnableAll"));
        Check(model.EnabledCount == 5, "enable all");

        // 让列表和详情都有滚动距离。即使同一帧恢复，短暂清空选择或封面也必须被检测到。
        window.Height = window.MinHeight;
        list.SelectedItem = mod;
        WaitFor(() => portrait.HasPicture && cover.HasPicture);
        var inspector = Get<ScrollViewer>("Inspector");
        var scroll = list.GetVisualDescendants().OfType<ScrollViewer>().First();
        inspector.Offset = new Vector(0, 50);
        scroll.Offset = new Vector(0, 55);
        Dispatch();
        var detailOffset = inspector.Offset;
        var listOffset = scroll.Offset;
        var source = list.ItemsSource;
        var row = (ListBoxItem)list.ContainerFromIndex(1)!;
        var box = row.GetVisualDescendants().OfType<CheckBox>().Single();
        var picture = row.GetVisualDescendants().OfType<ModPicture>().Single();
        WaitFor(() => picture.HasPicture);
        int changes = 0, resets = 0;
        box.IsCheckedChanged += (_, _) => ++changes;
        list.SelectionChanged += (_, _) => ++resets;
        ((INotifyCollectionChanged)source!).CollectionChanged += (_, _) => ++resets;
        cover.DataContextChanged += (_, _) => ++resets;
        cover.PropertyChanged += (_, e) => { if (e.Property == Visual.IsVisibleProperty) ++resets; };
        row.DetachedFromVisualTree += (_, _) => ++resets;
        picture.DataContextChanged += (_, _) => ++resets;
        Press(box);
        Check(changes == 1 && !mod.Enabled && box.IsChecked == false && model.ProblemCount == 2
            && Get<TextBlock>("DetailState").Text == "已禁用" && Get<Button>("Toggle").Content?.ToString() == "启用选中项",
            "one checkbox transition with updated dependency and inspector");
        Press(Get<Button>("Toggle"));
        Press(Get<Button>("DisableAll"));
        Press(Get<Button>("EnableAll"));
        Check(changes == 4 && resets == 0 && source == list.ItemsSource && row == list.ContainerFromIndex(1)
            && list.SelectedItem == mod && picture.HasPicture && portrait.HasPicture && cover.HasPicture,
            "individual and bulk changes retain rows, selection, artwork and checkbox bindings");
        Check(detailOffset.Y > 0 && listOffset.Y > 0 && inspector.Offset == detailOffset && scroll.Offset == listOffset,
            "individual and bulk changes preserve both scroll offsets");
        window.Height = 730;
        Dispatch();
        var dependent = (ListBoxItem)list.ContainerFromIndex(3)!;
        var label = dependent.GetVisualDescendants().OfType<TextBlock>().Single(t => t.Classes.Contains("state"));
        Press(Get<Button>("Toggle"));
        Check(label.Text == "依赖被禁用" && label.Classes.Contains("warning"), "dependent row updates in place");
        Press(Get<Button>("Toggle"));
        Check(label.Text == "正常" && !label.Classes.Contains("warning"), "dependent warning clears in place");
        Press(Get<Button>("ByOn"));
        source = list.ItemsSource;
        Press(Get<Button>("Toggle"));
        Check(list.SelectedItem == mod && list.SelectedIndex == 0 && list.ItemsSource == source && cover.HasPicture,
            "enabled sort moves the selected row and retains the cover");
        Press(Get<Button>("Toggle"));
        Check(list.SelectedItem == mod && list.SelectedIndex == 1 && model.EnabledCount == 5,
            "enabled sort restores row order");
        Press(Get<Button>("ByName"));
        Press(Get<CheckBox>("Issues"));
        Check(list.ItemCount == 1 && Get<TextBlock>("CheckResult").Text!.Contains(missing), "dependency warning");
        var missingMod = list.SelectedItem;
        source = list.ItemsSource;
        Press(Get<Button>("DisableAll"));
        Check(list.ItemCount == 2 && list.ItemsSource == source && list.SelectedItem == missingMod,
            "problem filter inserts a new dependency issue while preserving selection");
        list.SelectedIndex = 0;
        Press(Get<Button>("EnableAll"));
        Check(list.ItemCount == 1 && list.ItemsSource == source && list.SelectedItem == missingMod,
            "problem filter selects a remaining row when the previous issue disappears");
        var search = Get<TextBox>("Search");
        search.Text = "Test 4";
        Dispatch();
        Press(Get<Button>("DisableAll"));
        Check(list.ItemCount == 1 && list.SelectedIndex == 0 && Get<TextBlock>("CheckResult").Text!.Contains("Test2"),
            "filtered dependency becomes visible after bulk disable");
        Press(Get<Button>("EnableAll"));
        Check(list.ItemCount == 0 && list.SelectedItem == null && Get<StackPanel>("Empty").IsVisible
            && Get<StackPanel>("NoDetail").IsVisible && !Get<Button>("Toggle").IsEnabled,
            "clearing the final issue leaves no stale selection or inspector");
        Press(Get<CheckBox>("Issues"));
        search.Text = "not-in-list";
        Dispatch();
        Check(list.ItemCount == 0 && Get<StackPanel>("Empty").IsVisible && !Get<Button>("Toggle").IsEnabled, "no results");
        search.Text = "";
        Dispatch();
        Press(Get<Button>("ByVersion"));
        Check(model.SortColumn == 2 && Get<ComboBox>("Sort").SelectedIndex == 2, "column sorting");
        bool direction = model.Ascending;
        Press(Get<Button>("Direction"));
        Check(model.Ascending != direction, "reverse sorting");

        File.WriteAllText(model.LogFilePath, "Test log line 1");
        Press(Get<Button>("LogNav"));
        Check(!list.IsEffectivelyVisible && Get<TextBox>("Log").Text!.Contains("line 1"), "log tab");
        File.AppendAllText(model.LogFilePath, "\nTest log line 2");
        Key(PhysicalKey.F5);
        Check(Get<TextBox>("Log").Text!.Contains("line 2"), "F5 refresh log");
        Key(PhysicalKey.F, RawInputModifiers.Control);
        Check(list.IsEffectivelyVisible && search.IsKeyboardFocusWithin, "Ctrl+F returns to search");
        var address = Get<TextBox>("DirectoryBox");
        address.Text = game + "2";
        Dispatch();
        Check(!Get<Button>("Launch").IsEnabled && !Get<Button>("Toggle").IsEnabled &&
            !list.GetVisualDescendants().OfType<CheckBox>().First().IsEnabled, "pending game path");
        address.Focus();
        Key(PhysicalKey.Escape);
        Check(address.Text == game && Get<Button>("Launch").IsEnabled, "cancel edit");
        var group = Get<CheckBox>("GroupMemory64");
        Check(!group.IsEnabled, "memory group initially disabled");
        Press(Get<CheckBox>("Memory64"));
        Check(group.IsEnabled, "enable 64-bit memory group");

        window.Width = 970;
        window.Height = 630;
        Dispatch();
        foreach (double scale in new[] { 1.0, 1.25, 1.5 })
        {
            window.SetRenderScaling(scale);
            Dispatch();
            using var bitmap = window.CaptureRenderedFrame();
            var last = (ListBoxItem)list.ContainerFromIndex(4)!;
            var viewport = list.GetVisualDescendants().OfType<ScrollViewer>().First();
            var start = Get<Button>("Launch");
            Check(bitmap != null && last.TranslatePoint(new Point(0, last.Bounds.Height), list)!.Value.Y <= viewport.Bounds.Height + 1
                && Center(start).Y + start.Bounds.Height / 2 <= window.Bounds.Height, $"five visible rows and launch at {scale:P0}");
        }
        window.SetRenderScaling(1);
        Dispatch();
        window.Close();
        Dispatch();

        var saved = new ModCatalog(settings);
        Check(saved.Setting("Memory64") == "1" && saved.Setting("WindowWidth") == "970", "launcher preferences");
        window = new MainWindow(saved);
        window.Show();
        WaitFor(() => saved.Count == 5);
        Check(Get<CheckBox>("Memory64").IsChecked == true && Get<CheckBox>("GroupMemory64").IsEnabled, "restore memory controls");
        window.Width = window.MinWidth;
        window.Height = window.MinHeight;
        Dispatch();
        using (var frame = window.CaptureRenderedFrame())
        {
            var start = Get<Button>("Launch");
            Check(frame != null && Get<Button>("Configure").IsVisible && Center(start).Y + start.Bounds.Height / 2 <= window.Bounds.Height
                && Center(Get<Button>("Toggle")).X < window.Bounds.Width, "controls reachable at minimum size");
        }
        window.Close();
        Dispatch();
    }

    private static void VerifyLongList(string root)
    {
        var game = Directory.CreateDirectory(Path.Combine(root, "LongList")).FullName;
        File.WriteAllBytes(Path.Combine(game, "PlantsVsZombies.exe"), []);
        for (int i = 0; i < 120; i++)
        {
            var name = $"Pack{i:D3}";
            var dir = Directory.CreateDirectory(Path.Combine(game, "mods", name)).FullName;
            File.WriteAllText(Path.Combine(dir, "FudimoPack.ini"), $"ModId={name}\n");
        }
        var settings = Path.Combine(root, "long-list.ini");
        File.WriteAllText(settings, $"GameDirectory={game}\nWindowHeight=630");
        var model = new ModCatalog(settings);
        var window = new MainWindow(model);
        window.Show();
        WaitFor(() => model.Count == 120);
        var list = window.FindControl<ListBox>("Mods")!;
        list.SelectedIndex = 74;
        list.ScrollIntoView(74);
        Dispatch();
        var selected = (ModCatalog.ModInfo)list.SelectedItem!;
        var row = (ListBoxItem)list.ContainerFromIndex(74)!;
        var box = row.GetVisualDescendants().OfType<CheckBox>().Single();
        var scroll = list.GetVisualDescendants().OfType<ScrollViewer>().First();
        box.Focus();
        Dispatch();
        var offset = scroll.Offset;
        for (int i = 0; i < 10; i++)
        {
            window.KeyPressQwerty(PhysicalKey.Space, RawInputModifiers.None);
            window.KeyReleaseQwerty(PhysicalKey.Space, RawInputModifiers.None);
            Dispatch();
            if (box.IsChecked != (i % 2 == 1) || box.IsChecked != selected.Enabled)
                throw new InvalidOperationException("Repeated checkbox activation");
        }
        Check(box.IsFocused && list.SelectedItem == selected && scroll.Offset == offset
            && list.ContainerFromIndex(74) == row && model.EnabledCount == model.Count,
            "rapid keyboard toggles keep focus and virtualized rows stable");
        Click(window.FindControl<Button>("ByStatus")!);
        Dispatch();
        Click(window.FindControl<Button>("Toggle")!);
        Dispatch();
        Check(!selected.Enabled && list.SelectedItem == selected && list.SelectedIndex == model.Visible("", false).IndexOf(selected)
            && list.ContainerFromIndex(list.SelectedIndex) != null, "status sort keeps a moved selection in view");
        window.Close();
        Dispatch();
    }

    private static void VerifyMotion()
    {
        var button = new Button { Width = 220, Height = 50 };
        button.Classes.Add("bevel");
        var window = new Window { Width = 260, Height = 80, Content = button };
        window.Classes.Add("motion");
        window.Show();
        Dispatch();
        var ripple = button.GetVisualDescendants().OfType<ButtonRipple>().Single();
        var center = button.TranslatePoint(new Point(110, 25), window)!.Value;
        var near = center - new Point(80, 0);
        var far = center + new Point(80, 0);
        bool Different(Point a, Point b)
        {
            using var bitmap = window.CaptureRenderedFrame()!;
            using var pixels = bitmap.Lock();
            int Pixel(Point p) => Marshal.ReadInt32(pixels.Address, (int)p.Y * pixels.RowBytes + (int)p.X * 4);
            return Pixel(a) != Pixel(b);
        }
        window.MouseMove(near);
        button.IsEnabled = false;
        window.MouseDown(near, MouseButton.Left);
        Check(!button.IsPressed && !Different(near, far), "disabled button ignores presses");
        window.MouseUp(near, MouseButton.Left);
        button.IsEnabled = true;
        window.MouseDown(near, MouseButton.Right);
        Check(!Different(near, far), "right click does not start a ripple");
        window.MouseUp(near, MouseButton.Right);
        window.MouseDown(near, MouseButton.Left);
        Check(!ripple.IsHitTestVisible && ripple.IsEffectivelyVisible && button.IsPressed && Different(near, far),
            "left button starts a rendered ripple at the pointer without intercepting input");
        window.MouseUp(near, MouseButton.Left);
        WaitFor(() => !Different(near, far));
        Check(button.Transitions?.Count > 0 && !button.IsPressed, "ripple settles and button transitions are enabled");
        button.Focus();
        window.KeyPressQwerty(PhysicalKey.Space, RawInputModifiers.None);
        Check(Different(center, far), "keyboard starts a centered ripple");
        window.KeyReleaseQwerty(PhysicalKey.Space, RawInputModifiers.None);
        window.Classes.Remove("motion");
        Dispatch();
        window.MouseDown(near, MouseButton.Left);
        Check(button.IsPressed && !ripple.IsEffectivelyVisible && button.Transitions == null && !Different(near, far),
            "reduced motion preserves input without ripple or transitions");
        window.MouseUp(near, MouseButton.Left);
        window.Close();
        Dispatch();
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
        window.Width = window.MinWidth;
        Dispatch();
        Check(number.Bounds.Width > 0 && save.TranslatePoint(new Point(save.Bounds.Width, 0), window)!.Value.X <= window.Bounds.Width,
            "configuration at minimum width");
        window.Width = 656;
        Dispatch();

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
