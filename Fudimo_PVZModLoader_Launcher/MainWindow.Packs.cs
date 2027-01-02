#nullable enable
using System;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using Avalonia.Controls;
using Avalonia.Platform.Storage;

namespace Fudimo_PVZModLoader_Launcher;

public partial class MainWindow
{
    private static readonly FilePickerFileType PackType = new("Fudimo 整合包清单") { Patterns = ["*.fudimopack"] };
    private bool checkingUpdate;

    private async Task ExportSelection()
    {
        if (Busy || PendingPath || catalog.GameDirectory.Length == 0) return;
        try
        {
            var bytes = catalog.ExportPack();
            var file = await StorageProvider.SaveFilePickerAsync(new FilePickerSaveOptions
            {
                Title = "导出已启用的模组与数据包", DefaultExtension = "fudimopack",
                SuggestedFileName = "我的草坪.fudimopack", FileTypeChoices = [PackType]
            });
            if (file == null) return;
            if (!file.Name.EndsWith(".fudimopack", StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("请保留 .fudimopack 扩展名。");
            await using (var output = await file.OpenWriteAsync())
            {
                output.SetLength(0);
                await output.WriteAsync(bytes);
            }
            Notify("已导出整合包清单   " + file.Name);
        }
        catch (Exception e) { Alert(e.Message); }
    }

    private async Task ImportSelection()
    {
        if (Busy || PendingPath || catalog.GameDirectory.Length == 0) return;
        try
        {
            string directory = catalog.GameDirectory;
            var files = await StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions
            {
                Title = "切换整合包", AllowMultiple = false, FileTypeFilter = [PackType]
            });
            if (files.Count != 1) return;
            byte[] bytes;
            await using (var input = await files[0].OpenReadAsync()) bytes = await ModCatalog.ReadPackAsync(input);
            if (Busy || PendingPath || directory != catalog.GameDirectory) return;
            var selected = catalog.PreviewPack(bytes);
            var enabled = selected.Where(m => !m.Enabled).OrderBy(m => m.ModId).ToList();
            var disabled = catalog.Visible("", false).Where(m => m.Enabled && !selected.Contains(m)).OrderBy(m => m.ModId).ToList();
            if (enabled.Count + disabled.Count == 0) { Notify("已经使用这套整合包"); return; }

            int showEnabled = Math.Max(6, 12 - disabled.Count);
            int showDisabled = Math.Max(6, 12 - enabled.Count);
            var names = enabled.Take(showEnabled).Select(m => "＋ " + m.DisplayName + "   " + m.Version)
                .Concat(disabled.Take(showDisabled).Select(m => "－ " + m.DisplayName + "   " + m.Version)).ToList();
            int more = enabled.Count + disabled.Count - names.Count;
            if (more > 0) names.Add($"另有 {more} 项");
            if (!Confirm("切换整合包", $"将启用 {enabled.Count} 项，禁用 {disabled.Count} 项，保留安装文件和存档。\n" +
                string.Join("\n", names) + "\n\n请只启用可信的模组。确定应用这份清单吗？")) return;
            catalog.ApplyPack(selected);
            RefreshSelection(null);
            Notify("已应用整合包   " + files[0].Name);
        }
        catch (Exception e) { Alert(e.Message); }
    }

    private async Task CheckSelectedUpdate()
    {
        if (checkingUpdate || Busy || PendingPath || Selected is not { } mod || mod.LoadFailed) return;
        try
        {
            var address = ModCatalog.UpdateAddress(mod);
            if (!Confirm("检查模组更新", $"将访问作者提供的地址读取版本和更新说明。\n\n{address.AbsoluteUri}\n\n继续吗？")) return;
            checkingUpdate = true;
            Notify("正在检查更新   " + mod.DisplayName);
            string message = await ModCatalog.CheckUpdateAsync(mod, address);
            if (IsVisible) LauncherNative.MessageBox(TryGetPlatformHandle()?.Handle ?? 0, message, "检查模组更新", 0x40);
        }
        catch (Exception e) { if (IsVisible) Alert("检查失败\n" + e.Message); }
        finally { checkingUpdate = false; if (IsVisible) Notify(""); }
    }
}
