#nullable enable
using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Input.Platform;
using Avalonia.Interactivity;
using Avalonia.Platform.Storage;
using Avalonia.Threading;
using Avalonia.VisualTree;
using static Fudimo_PVZModLoader_Launcher.ModCatalog;

namespace Fudimo_PVZModLoader_Launcher;

public partial class MainWindow : Window
{
    private readonly ModCatalog catalog;
    private ModInfo? Selected => Mods.SelectedItem as ModInfo;
    private ObservableCollection<ModInfo> rows = [];
    private bool scanning, updatingSort, updatingRows;
    private int normalWidth, normalHeight;
    private bool Busy => scanning || clock.IsRunning;

    public MainWindow() : this(new ModCatalog()) { }

    internal MainWindow(ModCatalog model)
    {
        catalog = model;
        InitializeComponent();
        App.FollowMotionPreference(this);
        int ReadSize(string key, int fallback) =>
            int.TryParse(catalog.Setting(key), out int n) && n > 0 ? n : fallback;
        Width = normalWidth = Math.Max((int)MinWidth, ReadSize("WindowWidth", (int)Width));
        Height = normalHeight = Math.Max((int)MinHeight, ReadSize("WindowHeight", (int)Height));
        UpdateLayoutMode(Width, Height);
        Minimize.IsChecked = catalog.Setting("MinimizeAfterLaunch") == "" || IsTrue(catalog.Setting("MinimizeAfterLaunch"));
        LargeAddress.IsChecked = IsTrue(catalog.Setting("LargeAddressAware"));
        Memory64.IsChecked = IsTrue(catalog.Setting("Memory64"));
        GroupMemory64.IsChecked = catalog.Setting("GroupMemory64") == "" || IsTrue(catalog.Setting("GroupMemory64"));
        Memory64.IsCheckedChanged += (_, _) => GroupMemory64.IsEnabled = !Busy && Memory64.IsChecked == true;
        GroupMemory64.IsEnabled = Memory64.IsChecked == true;
        Sort.ItemsSource = ColumnTitles;
        Sort.SelectedIndex = catalog.SortColumn;
        Sort.SelectionChanged += (_, _) => { if (!updatingSort && Sort.SelectedIndex >= 0) SortList(Sort.SelectedIndex); };
        Direction.Click += (_, _) => SortList(catalog.SortColumn);
        ByOn.Click += (_, _) => SortList(0);
        ByName.Click += (_, _) => SortList(1);
        ByVersion.Click += (_, _) => SortList(2);
        ByStatus.Click += (_, _) => SortList(6);

        Opened += async (_, _) =>
        {
            var screen = Screens.ScreenFromWindow(this);
            if (screen != null)
            {
                Width = Math.Min(Width, screen.WorkingArea.Width / screen.Scaling);
                Height = Math.Min(Height, screen.WorkingArea.Height / screen.Scaling - 40);
            }
            var columns = CatalogView.ColumnDefinitions;
            int available = (int)(CatalogView.Bounds.Width - columns[1].Width.Value);
            if (available >= columns[0].MinWidth + columns[2].MinWidth)
            {
                double list = Math.Clamp(ReadSize("SplitterDistance", available * 3 / 5),
                    columns[0].MinWidth, available - columns[2].MinWidth);
                columns[0].Width = new GridLength(list, GridUnitType.Star);
                columns[2].Width = new GridLength(available - list, GridUnitType.Star);
            }
            await Scan(catalog.DetectGameDirectory());
        };
        SizeChanged += (_, e) =>
        {
            UpdateLayoutMode(e.NewSize.Width, e.NewSize.Height);
            if (WindowState != WindowState.Normal || e.NewSize.Width < MinWidth) return;
            normalWidth = (int)e.NewSize.Width;
            normalHeight = (int)e.NewSize.Height;
        };
        Closing += (_, _) => { monitor.Stop(); activeLaunch?.Dispose(); if (!scanning) SavePreferences(); };
        Browse.Click += async (_, _) =>
        {
            try
            {
                var paths = await StorageProvider.OpenFolderPickerAsync(new FolderPickerOpenOptions
                {
                    Title = "选择 PlantsVsZombies.exe 所在目录",
                    SuggestedStartLocation = catalog.GameDirectory.Length == 0 ? null :
                        await StorageProvider.TryGetFolderFromPathAsync(catalog.GameDirectory)
                });
                if (paths.FirstOrDefault()?.TryGetLocalPath() is string dir) await Scan(dir);
            }
            catch (Exception e) { Alert(e.Message); }
        };
        Detect.Click += async (_, _) =>
        {
            var dir = catalog.DetectGameDirectory();
            if (dir.Length == 0) Alert("没有找到 PlantsVsZombies.exe，请浏览选择游戏目录。");
            else await Scan(dir);
        };
        DirectoryBox.KeyDown += async (_, e) =>
        {
            if (e.Key == Key.Enter) { e.Handled = true; await Scan(DirectoryBox.Text ?? ""); }
            if (e.Key == Key.Escape) DirectoryBox.Text = catalog.GameDirectory;
        };
        DirectoryBox.TextChanged += (_, _) => UpdateButtons();
        ModsNav.Click += (_, _) => ShowLog(false);
        LogNav.Click += (_, _) => ShowLog(true);
        ImportPack.Click += async (_, _) => await ImportSelection();
        ExportPack.Click += async (_, _) => await ExportSelection();
        Refresh.Click += async (_, _) => await RefreshPage();
        AddHandler(KeyDownEvent, Shortcuts, RoutingStrategies.Tunnel);
        Search.TextChanged += (_, _) => Rebuild();
        Issues.IsCheckedChanged += (_, _) => Rebuild();
        Mods.SelectionChanged += (_, _) => { if (!updatingRows) ShowDetails(); };
        Mods.DoubleTapped += (_, e) =>
        {
            if (e.Source is Visual source && source.FindAncestorOfType<CheckBox>(true) == null &&
                source.FindAncestorOfType<ListBoxItem>(true)?.DataContext is ModInfo mod)
                Change(!mod.Enabled, mod);
        };
        Mods.AddHandler(PointerPressedEvent, (_, e) =>
        {
            if (e.GetCurrentPoint(Mods).Properties.IsRightButtonPressed && e.Source is Visual v)
                Mods.SelectedItem = v.FindAncestorOfType<ListBoxItem>(true)?.DataContext;
        }, RoutingStrategies.Tunnel);
        EnableAll.Click += (_, _) => Change(true);
        DisableAll.Click += (_, _) => Change(false);
        Toggle.Click += (_, _) => ToggleSelected();
        GameFolder.Click += (_, _) => OpenPath(catalog.GameDirectory);
        ModFolder.Click += (_, _) => OpenPath(catalog.ModsDirectoryPath);
        OpenSelected.Click += (_, _) => OpenSelectedFolder();
        Configure.Click += async (_, _) => await ConfigureSelected();
        CopyId.Click += (_, _) => Copy(Selected?.ModId);
        CopyPath.Click += (_, _) => Copy(Selected?.DllPath);
        DisableFile.Click += (_, _) =>
        {
            try
            {
                using (File.Open(catalog.DisableModsFilePath, FileMode.OpenOrCreate, FileAccess.Write, FileShare.Read)) { }
                OpenPath(catalog.DisableModsFilePath);
                Notify("每行一个模组文件夹名，编辑后按 F5 刷新");
            }
            catch (Exception e) { Alert(e.Message); }
        };
        OpenLog.Click += (_, _) => OpenPath(catalog.LogFilePath);
        InstallMenu();
        Launch.Click += (_, _) => LaunchGame();
        monitor.Tick += (_, _) => CheckGame();
        Rebuild();
    }

    private void UpdateLayoutMode(double width, double height)
    {
        Classes.Set("compact", height < 722);
        Classes.Set("narrow", width < 1050);
    }

    private void InstallMenu()
    {
        var menu = new ContextMenu();
        MenuItem Add(string title, Action action)
        {
            var item = new MenuItem { Header = title };
            item.Click += (_, _) => action();
            menu.Items.Add(item);
            return item;
        }
        var toggle = Add("启用 / 禁用", ToggleSelected);
        var settings = Add("模组配置", async () => await ConfigureSelected());
        var update = Add("检查模组更新", async () => await CheckSelectedUpdate());
        var folder = Add("打开文件夹", OpenSelectedFolder);
        var id = Add("复制 ID", () => Copy(Selected?.ModId));
        var path = Add("复制路径", () => Copy(Selected?.DllPath));
        menu.Items.Add(new Separator());
        var reload = Add("刷新    F5", async () => await RefreshPage());
        menu.Opening += (_, _) =>
        {
            toggle.Header = Selected?.Enabled == true ? "禁用模组" : "启用模组";
            toggle.IsEnabled = Toggle.IsEnabled;
            settings.IsEnabled = Configure.IsVisible && Configure.IsEnabled;
            folder.IsEnabled = path.IsEnabled = Selected != null;
            id.IsEnabled = CopyId.IsEnabled;
            update.IsVisible = Selected?.UpdateUrl.Length > 0;
            update.IsEnabled = !Busy && !checkingUpdate && !PendingPath;
            reload.IsEnabled = !Busy;
        };
        Mods.ContextMenu = menu;
    }

    private async void Shortcuts(object? sender, KeyEventArgs e)
    {
        if (e.Key == Key.F5) { e.Handled = true; await RefreshPage(); }
        if (e.Key == Key.F && e.KeyModifiers.HasFlag(KeyModifiers.Control))
        {
            e.Handled = true;
            ShowLog(false);
            Search.Focus();
            Search.SelectAll();
        }
    }

    private Task RefreshPage()
    {
        if (LogView.IsVisible) { ReadLog(); return Task.CompletedTask; }
        return Scan(DirectoryBox.Text ?? "");
    }

    private void SavePreferences()
    {
        try
        {
            int split = (int)CatalogView.ColumnDefinitions[0].ActualWidth;
            if (split <= 0) split = int.TryParse(catalog.Setting("SplitterDistance"), out var saved) ? saved : normalWidth * 3 / 5;
            catalog.SaveSettings(Minimize.IsChecked == true, normalWidth, normalHeight, split,
                LargeAddress.IsChecked == true, Memory64.IsChecked == true, GroupMemory64.IsChecked == true);
        }
        catch (Exception e) { Notify("偏好设置保存失败 " + e.Message); }
    }

    private async Task Scan(string directory)
    {
        if (Busy) return;
        if (string.IsNullOrWhiteSpace(directory))
        {
            DirectoryBox.Text = catalog.GameDirectory;
            Notify("请选择 PlantsVsZombies.exe 所在目录");
            return;
        }
        string? selected = Selected?.FolderName;
        scanning = true;
        UpdateButtons();
        Notify("正在读取模组信息…");
        try
        {
            await catalog.ScanAsync(directory);
            DirectoryBox.Text = catalog.GameDirectory;
            ToolTip.SetTip(DirectoryBox, catalog.GameDirectory + "\n按回车应用新目录，按 Esc 撤销编辑");
            Rebuild(selected);
            if (catalog.GameDirectory != catalog.Setting("GameDirectory")) SavePreferences();
            Notify($"上次刷新   {DateTime.Now:HH:mm:ss}");
            if (LogView.IsVisible) ReadLog();
        }
        catch (Exception e)
        {
            DirectoryBox.Text = catalog.GameDirectory;
            Notify("未能刷新，请检查目录和禁用清单");
            Alert(e.Message);
        }
        finally { scanning = false; UpdateButtons(); }
    }

    private bool PendingPath => (DirectoryBox.Text ?? "") != catalog.GameDirectory;

    private void UpdateButtons()
    {
        LocationBar.IsEnabled = !Busy;
        LargeAddress.IsEnabled = Memory64.IsEnabled = !Busy;
        GroupMemory64.IsEnabled = !Busy && Memory64.IsChecked == true;
        Refresh.IsEnabled = !Busy || LogView.IsVisible;
        PackMenu.IsEnabled = !Busy && !PendingPath && catalog.GameDirectory.Length > 0;
        DisableFile.IsEnabled = !Busy && catalog.GameDirectory.Length > 0;
        GameFolder.IsEnabled = catalog.GameDirectory.Length > 0;
        ModFolder.IsEnabled = Directory.Exists(catalog.ModsDirectoryPath);
        bool editable = !Busy && !PendingPath;
        EnableAll.IsEnabled = editable && catalog.EnabledCount < catalog.Count;
        DisableAll.IsEnabled = editable && catalog.EnabledCount > 0;
        Toggle.IsEnabled = editable && Selected != null;
        Mods.IsEnabled = !scanning;
        Mods.Classes.Set("locked", !editable);
        Configure.IsEnabled = !scanning && !PendingPath;
        bool valid = catalog.ValidateLaunchEnvironment(out var reason);
        Launch.IsEnabled = valid && editable;
        if (!clock.IsRunning)
            Status.Text = scanning ? "正在刷新" : PendingPath ? "按回车应用新目录" :
                valid ? catalog.ProblemCount > 0 ? "请检查异常模组" : "准备就绪" : "游戏目录未就绪";
        ToolTip.SetTip(Launch, valid ? "启动 PlantsVsZombies.exe" : reason);
        ToolTip.SetTip(Status, valid ? Status.Text : reason);
    }

    private void SortList(int column)
    {
        catalog.SortBy(column);
        updatingSort = true;
        Sort.SelectedIndex = column;
        Direction.Content = catalog.Ascending ? "↑" : "↓";
        updatingSort = false;
        Rebuild();
    }

    private void Rebuild(string? folder = null)
    {
        folder ??= Selected?.FolderName;
        var list = catalog.Visible(Search.Text ?? "", Issues.IsChecked == true);
        updatingRows = true;
        try
        {
            Mods.ItemsSource = rows = new ObservableCollection<ModInfo>(list);
            Mods.SelectedItem = list.FirstOrDefault(m => m.FolderName == folder) ?? list.FirstOrDefault();
        }
        finally { updatingRows = false; }
        UpdateResults();
    }

    private void UpdateResults()
    {
        Empty.IsVisible = rows.Count == 0;
        EmptyLabel.Text = catalog.Count == 0 ? "模组目录中暂无内容" : "没有符合条件的模组";
        CountText.Text = $"已启用 {catalog.EnabledCount} / {catalog.Count}";
        ResultCount.Text = (rows.Count < catalog.Count ? $"显示 {rows.Count} 项   " : "") +
            (catalog.ProblemCount > 0 ? $"{catalog.ProblemCount} 项异常" : "");
        ResultCount.Classes.Set("warning", catalog.ProblemCount > 0);
        ShowDetails();
    }

    private void CheckClicked(object? sender, RoutedEventArgs e)
    {
        if (sender is CheckBox { DataContext: ModInfo mod } check)
        {
            Change(!mod.Enabled, mod);
            // 点击已经改变了勾选状态，只有保存失败或操作被拦截时才需要回滚。
            if (check.DataContext == mod && check.IsChecked != mod.Enabled)
                check.SetCurrentValue(CheckBox.IsCheckedProperty, (bool?)mod.Enabled);
        }
    }

    private void ToggleSelected()
    {
        if (Selected is { } mod) Change(!mod.Enabled, mod);
    }

    private void Change(bool enabled, ModInfo? mod = null)
    {
        if (Busy || PendingPath) return;
        try
        {
            catalog.SaveDisabled(enabled, mod);
            Notify("已保存禁用清单   " + DateTime.Now.ToString("HH:mm:ss"));
        }
        catch (Exception e) { Alert(e.Message); return; }

        RefreshSelection(mod);
    }

    private void RefreshSelection(ModInfo? mod)
    {
        // 通常只需属性通知。按启用/状态排序，或仅看异常时，才可能需要移动和增删行。
        var target = mod ?? Selected;
        int previous = Mods.SelectedIndex;
        updatingRows = true;
        try
        {
            if (Issues.IsChecked == true || catalog.SortColumn is 0 or 6)
                SyncRows(catalog.Visible(Search.Text ?? "", Issues.IsChecked == true), mod);
            if (target == null || !rows.Contains(target))
                target = rows.Count > 0 ? rows[Math.Clamp(previous, 0, rows.Count - 1)] : null;
            if (Selected != target) Mods.SelectedItem = target;
        }
        finally { updatingRows = false; }
        UpdateResults();
    }

    private void SyncRows(List<ModInfo> desired, ModInfo? changed)
    {
        if (rows.SequenceEqual(desired)) return;
        var keep = desired.ToHashSet();
        for (int i = rows.Count - 1; i >= 0; --i)
            if (!keep.Contains(rows[i])) rows.RemoveAt(i);

        // 单行从前面移到后面时，避免依次移动中间的所有行。
        if (changed != null && rows.Count == desired.Count && keep.Contains(changed))
        {
            int from = rows.IndexOf(changed), to = desired.IndexOf(changed);
            if (from != to) rows.Move(from, to);
        }
        for (int i = 0; i < desired.Count; ++i)
        {
            if (i < rows.Count && rows[i] == desired[i]) continue;
            int index = rows.IndexOf(desired[i]);
            if (index < 0) rows.Insert(i, desired[i]);
            else rows.Move(index, i);
        }
    }

    private void ShowDetails()
    {
        var mod = Selected;
        Configure.IsVisible = mod != null && !string.IsNullOrEmpty(mod.DllPath) && File.Exists(ModConfigFile.FileName(mod.DllPath));
        bool newSelection = Portrait.DataContext != mod;
        if (newSelection) Portrait.DataContext = Cover.DataContext = mod;
        Inspector.IsVisible = DetailTools.IsVisible = mod != null;
        NoDetail.IsVisible = mod == null;
        DetailState.IsVisible = mod != null;
        Toggle.Content = mod == null ? "启用 / 禁用" : mod.Enabled ? "禁用选中项" : "启用选中项";
        CopyId.IsEnabled = !string.IsNullOrEmpty(mod?.ModId);
        UpdateButtons();
        if (mod == null) return;
        if (newSelection)
        {
            Inspector.Offset = default;
            ModTitle.Text = mod.DisplayName;
            ToolTip.SetTip(ModTitle, mod.DisplayName);
            SubTitle.Text = $"{mod.Kind}   ·   {mod.Author}   ·   {mod.Version}";
            Identity.Text = mod.Id;
            FolderLabel.Text = @"mods\" + mod.FolderName;
            DllPath.Text = mod.DllPath;
            ToolTip.SetTip(DllPath, mod.DllPath);
            Description.Text = BuildDescriptionText(mod);
            ToolTip.SetTip(Identity, mod.Id);
            ToolTip.SetTip(FolderLabel, FolderLabel.Text);
        }
        DetailState.Text = mod.Enabled ? "已启用" : "已禁用";
        DetailState.Classes.Set("off", !mod.Enabled);
        Dependencies.Text = BuildDependencyText(mod);
        Dependencies.IsVisible = mod.Dependencies.Count > 0;
        CheckResult.Text = mod.HasProblem ? BuildIssueText(mod) :
            mod.Dependencies.Count == 0 ? "未声明依赖" : "依赖检查通过";
        Report.Classes.Set("warning", mod.HasProblem);
    }

    private async Task ConfigureSelected()
    {
        if (Selected is not { } mod || !Configure.IsEnabled || !Configure.IsVisible) return;
        try
        {
            var file = new ModConfigFile(mod.DllPath);
            if (file.Fields.Count == 0) { Alert("配置文件没有可编辑的 [Config] 或 [Keys] 参数。"); return; }
            if (await new ModConfigWindow(mod.DisplayName, file).ShowDialog<bool>(this))
                Notify("已保存模组配置，重启游戏或通过模组重载后生效");
        }
        catch (Exception e) { Alert("无法编辑模组配置。\n" + e.Message); }
    }

    private void ShowLog(bool visible)
    {
        CatalogView.IsVisible = !visible;
        LogView.IsVisible = visible;
        ModsNav.Classes.Set("active", !visible);
        LogNav.Classes.Set("active", visible);
        if (visible) ReadLog();
        UpdateButtons();
    }

    private void ReadLog()
    {
        try
        {
            Log.Text = catalog.ReadLog(out string caption);
            LogTitle.Text = caption;
            ToolTip.SetTip(LogTitle, catalog.LogFilePath);
            Log.CaretIndex = Log.Text.Length;
            Dispatcher.UIThread.Post(() => Log.GetVisualDescendants().OfType<ScrollViewer>().FirstOrDefault()?.ScrollToEnd(),
                DispatcherPriority.Loaded);
        }
        catch (Exception e) { Log.Text = e.Message; }
        OpenLog.IsEnabled = File.Exists(catalog.LogFilePath);
    }

    private void OpenSelectedFolder() => OpenPath(Path.GetDirectoryName(Selected?.DllPath));
    private void OpenPath(string? path)
    {
        try
        {
            if (Directory.Exists(path))
            {
                var explorer = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows), "explorer.exe");
                Process.Start(new ProcessStartInfo(explorer) { ArgumentList = { path } })?.Dispose();
            }
            else if (File.Exists(path))
                Process.Start(new ProcessStartInfo(path) { UseShellExecute = true })?.Dispose();
            else Alert("路径不存在 " + path);
        }
        catch (Exception e) { Alert(e.Message); }
    }

    private async void Copy(string? value)
    {
        if (string.IsNullOrEmpty(value) || Clipboard == null) return;
        try { await Clipboard.SetTextAsync(value); Notify("已复制到剪贴板"); }
        catch (Exception e) { Alert(e.Message); }
    }

    private void Notify(string text)
    {
        Message.Text = text;
        ToolTip.SetTip(Message, text);
    }

    private void Alert(string message) =>
        LauncherNative.MessageBox(TryGetPlatformHandle()?.Handle ?? 0, message, "Fudimo", 0x30);
    private bool Confirm(string title, string message) =>
        LauncherNative.MessageBox(TryGetPlatformHandle()?.Handle ?? 0, message, title, 0x134) == 6;
}
