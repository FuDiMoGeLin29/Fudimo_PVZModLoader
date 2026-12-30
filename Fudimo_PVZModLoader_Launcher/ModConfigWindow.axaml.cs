#nullable enable
using System;
using System.Linq;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Layout;
using Avalonia.Media;
using Avalonia.Win32.Input;

namespace Fudimo_PVZModLoader_Launcher;

public partial class ModConfigWindow : Window
{
    private const int PageSize = 12;
    private readonly ModConfigFile config = null!;
    private int page;
    private ModConfigFile.Field? listening;
    private Button? keyButton;

    public ModConfigWindow()
    {
        InitializeComponent();
        App.FollowMotionPreference(this);
    }

    internal ModConfigWindow(string name, ModConfigFile file) : this()
    {
        Heading.Text = name;
        ToolTip.SetTip(Heading, name);
        config = file;
        Search.PropertyChanged += (_, e) =>
        {
            if (e.Property == TextBox.TextProperty) { page = 0; Refresh(); }
        };
        Previous.Click += (_, _) => { page--; Refresh(); };
        Next.Click += (_, _) => { page++; Refresh(); };
        ResetAll.IsEnabled = file.Fields.Any(field => field.Default != null);
        ResetAll.Click += (_, _) => { file.Reset(); Refresh(); };
        Cancel.Click += (_, _) => Close(false);
        Apply.Click += (_, _) => Save();
        AddHandler(KeyDownEvent, HandleKey, RoutingStrategies.Tunnel);
        Height = Math.Clamp(240 + Math.Min(PageSize, file.Fields.Count) * 61, MinHeight, 740);
        Opened += (_, _) =>
        {
            if (Screens.ScreenFromWindow(this) is { } screen)
                Height = Math.Min(Height, Math.Max(MinHeight, screen.WorkingArea.Height / screen.Scaling - 48));
        };
        Refresh();
    }

    private static string KeyName(string value)
    {
        if (!byte.TryParse(value, out byte key)) return "请重新绑定";
        if (key == 0) return "未绑定";
        var name = KeyInterop.KeyFromVirtualKey(key, 0);
        return name == Key.None ? "VK " + key : name.ToString();
    }

    private void StopListening()
    {
        if (listening != null && keyButton != null) keyButton.Content = KeyName(listening.Value);
        listening = null;
        keyButton = null;
    }

    private void HandleKey(object? sender, KeyEventArgs e)
    {
        if (listening != null)
        {
            e.Handled = true;
            if (e.Key != Key.Escape)
            {
                int vk = e.Key == Key.Back ? 0 : KeyInterop.VirtualKeyFromKey(e.Key);
                if (vk is < 0 or > 255 || (vk == 0 && e.Key != Key.Back)) return;
                listening.Value = vk.ToString(System.Globalization.CultureInfo.InvariantCulture);
            }
            StopListening();
            UpdateStatus();
            return;
        }
        if (e.Key == Key.Escape) { e.Handled = true; Close(false); }
        if (e.Key == Key.S && e.KeyModifiers == KeyModifiers.Control) { e.Handled = true; Save(); }
    }

    private void UpdateStatus()
    {
        var bad = config.Fields.FirstOrDefault(field => !field.Valid(field.Value));
        Apply.IsEnabled = bad == null && config.Changed && listening == null;
        Status.Classes.Set("error", bad != null);
        if (listening != null) Status.Text = "按 Esc 取消绑定，按退格键清除绑定。";
        else if (bad != null) Status.Text = $"{bad.Name} 的值无效，请检查类型、范围和字符编码。";
        else if (config.Fields.Where(f => f.Kind == "key" && byte.TryParse(f.Value, out byte n) && n > 0)
            .GroupBy(f => int.Parse(f.Value, System.Globalization.CultureInfo.InvariantCulture)).Any(group => group.Count() > 1))
            Status.Text = "有多个操作使用同一个按键。排在前面的操作可能会拦截后面的操作。";
        else Status.Text = "保存后重启游戏或使用模组提供的配置重载功能。";
    }

    private Control Editor(ModConfigFile.Field field)
    {
        if (field.Kind == "bool" && field.Valid(field.Value))
        {
            var toggle = new ToggleSwitch
            {
                IsChecked = field.Value == "1" || field.Value.Equals("true", StringComparison.OrdinalIgnoreCase),
                OnContent = "开启", OffContent = "关闭", HorizontalAlignment = HorizontalAlignment.Right
            };
            toggle.IsCheckedChanged += (_, _) =>
            {
                field.Value = field.Original is "0" or "1" ? (toggle.IsChecked == true ? "1" : "0")
                    : toggle.IsChecked == true ? "true" : "false";
                UpdateStatus();
            };
            return toggle;
        }
        if (field.Kind == "key")
        {
            var button = new Button { Content = KeyName(field.Value), HorizontalAlignment = HorizontalAlignment.Stretch };
            button.Classes.Add("bevel");
            button.Click += (_, _) =>
            {
                StopListening();
                keyButton = button;
                listening = field;
                button.Content = "请按键…";
                button.Focus();
                UpdateStatus();
            };
            button.LostFocus += (_, _) => { if (button == keyButton) { StopListening(); UpdateStatus(); } };
            return button;
        }
        var editor = new TextBox { Text = field.Value, MaxLength = 65536, MinHeight = 36 };
        editor.PropertyChanged += (_, e) =>
        {
            if (e.Property != TextBox.TextProperty) return;
            field.Value = editor.Text ?? "";
            UpdateStatus();
        };
        return editor;
    }

    private void Refresh()
    {
        StopListening();
        Options.Children.Clear();
        string search = (Search.Text ?? "").Trim();
        var matches = config.Fields.Where(f => f.Name.Contains(search, StringComparison.OrdinalIgnoreCase)
            || f.Label.Contains(search, StringComparison.OrdinalIgnoreCase)).ToList();
        Count.Text = search.Length == 0 ? $"{config.Fields.Count} 项设置" : $"{matches.Count} / {config.Fields.Count} 项";
        Empty.IsVisible = matches.Count == 0;
        page = Math.Clamp(page, 0, Math.Max(0, matches.Count - 1) / PageSize);
        Pages.IsVisible = matches.Count > PageSize;
        Page.Text = $"{page + 1} / {(matches.Count + PageSize - 1) / PageSize}";
        Previous.IsEnabled = page > 0;
        Next.IsEnabled = (page + 1) * PageSize < matches.Count;
        foreach (var field in matches.Skip(page * PageSize).Take(PageSize))
        {
            var row = new Grid { ColumnDefinitions = new ColumnDefinitions("*,160"), ColumnSpacing = 16, Margin = new Thickness(0, 10) };
            var label = new StackPanel { Spacing = 4, VerticalAlignment = VerticalAlignment.Center };
            label.Children.Add(new TextBlock { Text = field.Label.Length == 0 ? field.Name : field.Label, FontWeight = FontWeight.SemiBold, TextWrapping = TextWrapping.Wrap });
            var detail = new TextBlock { Text = (field.Label.Length == 0 ? "" : field.Name + "    ·    ") + field.Hint, TextWrapping = TextWrapping.Wrap };
            detail.Classes.Add("muted");
            label.Children.Add(detail);
            row.Children.Add(label);
            var editor = Editor(field);
            editor.VerticalAlignment = VerticalAlignment.Center;
            if (field.Default is string value)
                ToolTip.SetTip(editor, "默认值   " + (field.Kind == "key" ? KeyName(value) : value));
            Grid.SetColumn(editor, 1);
            row.Children.Add(editor);
            if (Options.Children.Count > 0)
                Options.Children.Add(new Border { Height = 1, Background = Brush.Parse("#D5E9F5") });
            Options.Children.Add(row);
        }
        Scroller.Offset = default;
        UpdateStatus();
    }

    private void Save()
    {
        if (!Apply.IsEnabled) return;
        try { Close(config.Save()); }
        catch (Exception e)
        {
            Status.Classes.Set("error", true);
            Status.Text = e.Message;
        }
    }
}
