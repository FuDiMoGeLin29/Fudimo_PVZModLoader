using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net.Http;
using System.Text.Json;
using System.Threading;
using System.Threading.Tasks;

namespace Fudimo_PVZModLoader_Launcher;

internal sealed partial class ModCatalog
{
    private const int MaxPackBytes = 1024 * 1024;
    private const int MaxUpdateBytes = 65536;

    // A pack describes the selection only. No executable, absolute path, environment setting or save is imported.
    internal byte[] ExportPack()
    {
        var enabled = mMods.Where(m => m.Enabled).OrderBy(m => m.ModId, StringComparer.Ordinal).ToList();
        ValidateSelection(enabled);
        using var stream = new MemoryStream();
        using (var writer = new Utf8JsonWriter(stream, new JsonWriterOptions { Indented = true }))
        {
            writer.WriteStartObject();
            writer.WriteNumber("FudimoPack", 1);
            writer.WriteStartArray("Mods");
            var seen = new HashSet<string>(StringComparer.Ordinal);
            foreach (var m in enabled)
            {
                if (m.LoadFailed || string.IsNullOrWhiteSpace(m.ModId) || !seen.Add(m.ModId))
                    throw new InvalidDataException("请先处理读取失败或重复启用的模组，再导出整合包。");
                writer.WriteStartObject();
                writer.WriteString("ModId", m.ModId);
                writer.WriteString("ModVersion", m.ModVersion);
                writer.WriteBoolean("DataOnly", m.IsPack);
                    if (m.IsPack) writer.WriteString("PackType", m.PackType);
                    writer.WriteNumber("DataPriority", m.DataPriority);
                    writer.WriteNumber("ResourcePriority", m.ResourcePriority);
                writer.WriteEndObject();
            }
            writer.WriteEndArray();
            writer.WriteEndObject();
        }
        if (stream.Length > MaxPackBytes) throw new InvalidDataException("整合包清单超过 1 MiB。");
        return stream.ToArray();
    }

    private static JsonDocument ParseDocument(byte[] bytes, int depth)
    {
        var body = bytes.AsMemory();
        if (bytes.Length >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) body = body[3..];
        try
        {
            return JsonDocument.Parse(body, new JsonDocumentOptions { MaxDepth = depth, AllowDuplicateProperties = false });
        }
        catch (System.Text.Json.JsonException e)
        {
            throw new InvalidDataException("清单需要使用 UTF-8 JSON，不能重复声明同一字段。", e);
        }
    }

    private static int Number(JsonElement item, string key, int fallback)
    {
        if (!item.TryGetProperty(key, out var field)) return fallback;
        if (field.ValueKind != JsonValueKind.Number || !field.TryGetInt32(out int n))
            throw new InvalidDataException(key + " 必须是 32 位整数。");
        return n;
    }

    private static JsonElement Required(JsonElement e, string name, JsonValueKind kind)
    {
        if (e.ValueKind != JsonValueKind.Object || !e.TryGetProperty(name, out var field) || field.ValueKind != kind)
            throw new InvalidDataException("清单中缺少有效的 " + name + "。");
        return field;
    }

    internal static async Task<byte[]> ReadPackAsync(Stream input)
    {
        var data = new byte[MaxPackBytes + 1];
        int total = await input.ReadAtLeastAsync(data, data.Length, throwOnEndOfStream: false);
        if (total > MaxPackBytes) throw new InvalidDataException("整合包清单超过 1 MiB。");
        return data[..total];
    }

    internal HashSet<ModInfo> PreviewPack(byte[] bytes)
    {
        if (bytes.Length > MaxPackBytes) throw new InvalidDataException("整合包清单超过 1 MiB。");
        using var doc = ParseDocument(bytes, 5);
        var root = doc.RootElement;
        if (root.ValueKind != JsonValueKind.Object || Number(root, "FudimoPack", -1) != 1)
            throw new InvalidDataException("不支持这个版本的整合包清单。");
        var selected = new HashSet<ModInfo>();
        var ids = new HashSet<string>(StringComparer.Ordinal);
        var installed = mMods.Where(m => !m.LoadFailed).ToLookup(m => m.ModId, StringComparer.Ordinal);
        var errors = new List<string>();
        foreach (var item in Required(root, "Mods", JsonValueKind.Array).EnumerateArray())
        {
            string id = Required(item, "ModId", JsonValueKind.String).GetString()!;
            string version = Required(item, "ModVersion", JsonValueKind.String).GetString()!;
            if (string.IsNullOrWhiteSpace(id) || !ids.Add(id) || !item.TryGetProperty("DataOnly", out var flag) ||
                flag.ValueKind is not (JsonValueKind.True or JsonValueKind.False))
                throw new InvalidDataException("整合包清单含有无效项目或重复 ID。");
            string packType = item.TryGetProperty("PackType", out _) ?
                Required(item, "PackType", JsonValueKind.String).GetString()! : "Both";
            if (packType is not ("Data" or "Resources" or "Both") || (!flag.GetBoolean() && packType != "Both"))
                throw new InvalidDataException("整合包类型与 DataOnly 标记不一致。");
                int dataPriority = Number(item, "DataPriority", 0);
                int resourcePriority = Number(item, "ResourcePriority", 0);
                var matches = installed[id].Where(m => m.ModVersion == version && m.IsPack == flag.GetBoolean() &&
                    m.PackType == packType && m.DataPriority == dataPriority && m.ResourcePriority == resourcePriority).Take(2).ToList();
            if (matches.Count == 1) selected.Add(matches[0]);
            else if (errors.Count < 12) errors.Add($"{id} {version}   " + (matches.Count == 0 ? "本机缺少指定版本、类型或优先级不一致" : "找到多个相同版本"));
        }
        if (errors.Count != 0) throw new InvalidDataException(string.Join("\n", errors));
        // Check the proposed graph without notifying or mutating a bound row.
        ValidateSelection(selected);
        return selected;
    }

    private void ValidateSelection(IEnumerable<ModInfo> selected)
    {
        var check = new ModCatalog(settingsPath) { mGameDirectory = mGameDirectory };
        foreach (var mod in selected)
        {
            if (mod.LoadFailed || string.IsNullOrWhiteSpace(mod.ModId))
                throw new InvalidDataException($"无法读取「{mod.FolderName}」的模组信息。");
            check.mMods.Add(new ModInfo { Enabled = true, ModId = mod.ModId, ModName = mod.ModName,
                FolderName = mod.FolderName, ModVersion = mod.ModVersion, Dependencies = mod.Dependencies });
        }
        check.RecomputeDependencyStates();
        var errors = check.CollectLaunchProblems();
        if (errors.Count > 0) throw new InvalidDataException(string.Join("\n", errors.Take(12)));
    }

    internal void ApplyPack(HashSet<ModInfo> proposed)
    {
        // Do not apply a preview to another game directory or to a changed set of files.
        var (_, _, fresh) = ReadMods(mGameDirectory);
        var index = fresh.ToDictionary(m => m.FolderName, StringComparer.OrdinalIgnoreCase);
        if (fresh.Count != mMods.Count || proposed.Any(m => !mMods.Contains(m)) ||
            mMods.Any(m => !index.TryGetValue(m.FolderName, out var f) || m.LoadFailed != f.LoadFailed ||
                m.ModId != f.ModId || m.IsPack != f.IsPack || m.ModVersion != f.ModVersion ||
                    m.PackType != f.PackType || m.DataPriority != f.DataPriority || m.ResourcePriority != f.ResourcePriority ||
                !m.Dependencies.Select(d => d.Raw).SequenceEqual(f.Dependencies.Select(d => d.Raw))))
            throw new IOException("模组列表有变化，请刷新后重新导入。");
        ValidateSelection(proposed);
        SaveDisabled(selection: proposed);
    }

    internal static string DescribeUpdate(ModInfo mod, byte[] bytes)
    {
        if (bytes.Length > MaxUpdateBytes) throw new InvalidDataException("更新说明超过 64 KiB。");
        using var doc = ParseDocument(bytes, 4);
        var item = doc.RootElement;
        if (Required(item, "ModId", JsonValueKind.String).GetString() != mod.ModId)
            throw new InvalidDataException("更新清单的 ModId 与所选模组不一致。");
        string version = Required(item, "ModVersion", JsonValueKind.String).GetString()!;
        if (!LooksLikeVersion(version)) throw new InvalidDataException("更新版本号无效。");
        string notes = item.TryGetProperty("ChangeLog", out _) ?
            Required(item, "ChangeLog", JsonValueKind.String).GetString()! : "";
        if (notes.Length > 1000) notes = notes[..(char.IsHighSurrogate(notes[999]) ? 999 : 1000)] + "…";
        string status = CompareVersions(mod.ModVersion, version) < 0 ? "有新版本" : "未发现更高版本";
        return $"{mod.DisplayName}    {status}\n本地版本 {mod.Version}    发布版本 {version}\n\n{notes}".Trim();
    }

    internal static Uri UpdateAddress(ModInfo mod)
    {
        if (!Uri.TryCreate(mod.UpdateUrl, UriKind.Absolute, out var url) || url.Scheme != Uri.UriSchemeHttps ||
            url.UserInfo.Length != 0 || !url.IsDefaultPort || url.IsLoopback || url.HostNameType != UriHostNameType.Dns ||
            !url.Host.Contains('.') || url.Fragment.Length != 0)
            throw new InvalidDataException("更新地址需要使用不含凭据的 HTTPS 域名。");
        return url;
    }

    // Called explicitly for one selected mod, after displaying its URL. No automatic downloads or redirects.
    internal static async Task<string> CheckUpdateAsync(ModInfo mod, Uri address)
    {
        if (address != UpdateAddress(mod)) throw new InvalidDataException("更新地址已改变。");
        using var timeout = new CancellationTokenSource(TimeSpan.FromSeconds(10));
        using var client = new HttpClient(new HttpClientHandler { AllowAutoRedirect = false, UseCookies = false });
        using var response = await client.GetAsync(address, HttpCompletionOption.ResponseHeadersRead, timeout.Token);
        response.EnsureSuccessStatusCode();
        using var stream = await response.Content.ReadAsStreamAsync(timeout.Token);
        var bytes = new byte[MaxUpdateBytes + 1];
        int count = await stream.ReadAtLeastAsync(bytes, bytes.Length, false, timeout.Token);
        return DescribeUpdate(mod, bytes[..count]);
    }
}
