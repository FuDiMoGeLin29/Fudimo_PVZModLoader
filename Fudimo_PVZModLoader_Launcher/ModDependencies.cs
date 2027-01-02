using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;

namespace Fudimo_PVZModLoader_Launcher;

internal sealed partial class ModCatalog
{
    private static DependencyRef ParseDependency(string raw)
    {
        var result = new DependencyRef { Raw = raw.Trim() };
        string text = result.Raw;
        if (text.StartsWith('?')) result.Kind = Relation.Optional;
        else if (text.StartsWith('!')) result.Kind = Relation.Conflict;
        else if (text.StartsWith("BEFORE:", StringComparison.Ordinal)) result.Kind = Relation.Before;
        else if (text.StartsWith("AFTER:", StringComparison.Ordinal)) result.Kind = Relation.After;
        int skip = result.Kind switch { Relation.Before => 7, Relation.After => 6, Relation.Required => 0, _ => 1 };
        result.Expression = text = text[skip..].Trim();
        int pos = text.IndexOfAny(['[', '(', '>', '<', '=', '@']);
        result.ModId = (pos < 0 ? text : text[..pos]).Trim();
        result.Valid = result.ModId.Length > 0 && result.ModId[0] is not ('?' or '!') &&
                       result.ModId.IndexOfAny([']', ',', ')', '\r', '\n']) < 0;
        if (pos < 0 || !result.Valid) return result;
        string spec = text[pos..];
        if (spec[0] is '[' or '(')
        {
            int split = spec.IndexOf(',');
            if (spec.Length < 4 || split < 0 || spec[^1] is not (']' or ')'))
            {
                result.Valid = false;
                return result;
            }
            result.Operator = $"{spec[0]}{spec[^1]}";
            result.Version = spec[1..split].Trim();
            result.Upper = spec[(split + 1)..^1].Trim();
            result.Valid = (result.Version.Length > 0 || result.Upper.Length > 0) &&
                           (result.Version.Length == 0 || LooksLikeVersion(result.Version)) &&
                           (result.Upper.Length == 0 || LooksLikeVersion(result.Upper));
            if (result.Valid && result.Version.Length > 0 && result.Upper.Length > 0)
            {
                int c = CompareVersions(result.Version, result.Upper);
                result.Valid = c < 0 || (c == 0 && result.Operator == "[]");
            }
        }
        else
        {
            int count = spec.Length > 1 && spec[1] == '=' && spec[0] != '@' ? 2 : 1;
            result.Operator = spec[..count];
            if (result.Operator == "==") result.Operator = "=";
            result.Version = spec[count..].Trim();
            result.Valid = LooksLikeVersion(result.Version);
        }
        return result;
    }

    private static bool LooksLikeVersion(string text)
    {
        if (text.Length == 0 || !char.IsAsciiDigit(text[0]))
            return false;

        foreach (char c in text)
        {
            if (!char.IsAsciiLetterOrDigit(c) && c != '.' && c != '-' && c != '_' && c != '+')
                return false;
        }

        return true;
    }

    private static bool IsConstraintSatisfied(DependencyRef dependency, string actual)
    {
        string op = dependency.Operator, required = dependency.Version;
        if (!dependency.Valid) return false;
        if (op.StartsWith('[') || op.StartsWith('('))
        {
            if (string.IsNullOrEmpty(actual)) return false;
            if (required.Length > 0)
            {
                int low = CompareVersions(actual, required);
                if (low < 0 || (low == 0 && op[0] == '(')) return false;
            }
            if (dependency.Upper.Length == 0) return true;
            int high = CompareVersions(actual, dependency.Upper);
            return high < 0 || (high == 0 && op[1] == ']');
        }
        if (op.Length == 0)
            return true;

        int result = CompareVersions(actual, required);
        switch (op)
        {
            case ">=":
                return result >= 0;
            case ">":
                return result > 0;
            case "<=":
                return result <= 0;
            case "<":
                return result < 0;
            case "=":
            case "@":
                return result == 0;
            default:
                return true;
        }
    }

    /// <summary>
    /// 宽松的版本比较：按非字母数字字符切分，数字段按数值比较，
    /// 缺失的段按 0 处理，因此 "1.2" 与 "1.2.0" 视为相同。
    /// </summary>
    private static int CompareVersions(string left, string right)
    {
        List<string> leftTokens = SplitVersionTokens(left);
        List<string> rightTokens = SplitVersionTokens(right);
        int count = Math.Max(leftTokens.Count, rightTokens.Count);

        for (int i = 0; i < count; i++)
        {
            string leftToken = i < leftTokens.Count ? leftTokens[i] : "0";
            string rightToken = i < rightTokens.Count ? rightTokens[i] : "0";

            long leftNumber;
            long rightNumber;
            bool leftIsNumber = long.TryParse(leftToken, out leftNumber);
            bool rightIsNumber = long.TryParse(rightToken, out rightNumber);

            if (leftIsNumber && rightIsNumber)
            {
                if (leftNumber != rightNumber)
                    return leftNumber < rightNumber ? -1 : 1;
            }
            else
            {
                int result = string.Compare(leftToken, rightToken, StringComparison.OrdinalIgnoreCase);
                if (result != 0)
                    return result < 0 ? -1 : 1;
            }
        }

        return 0;
    }

    private static List<string> SplitVersionTokens(string version)
    {
        List<string> tokens = new List<string>();
        if (string.IsNullOrEmpty(version))
            return tokens;

        StringBuilder builder = new StringBuilder();
        foreach (char c in version)
        {
            if (char.IsAsciiLetterOrDigit(c))
            {
                builder.Append(c);
            }
            else if (builder.Length > 0)
            {
                tokens.Add(builder.ToString());
                builder.Length = 0;
            }
        }

        if (builder.Length > 0)
            tokens.Add(builder.ToString());

        return tokens;
    }

    private const string ApiId = "pvz:ModAPI";

    // 与游戏加载器共用版本资源。只读文件，不需要载入模块或调用任何导出函数。
    private string ReadApiLevel()
    {
        try
        {
            if (!File.Exists(LoaderDllPath)) return "";
            var info = FileVersionInfo.GetVersionInfo(LoaderDllPath);
            const string prefix = ApiId + "=";
            var tag = info.SpecialBuild ?? "";
            if (!info.IsSpecialBuild || !tag.StartsWith(prefix, StringComparison.Ordinal)) return "";
            var value = tag[prefix.Length..];
            return LooksLikeVersion(value) ? value : "";
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException or
                                  System.ComponentModel.Win32Exception or ArgumentException or BadImageFormatException)
        {
            return "";
        }
    }

    private void RecomputeDependencyStates()
    {
        string apiLevel = null;
        Dictionary<string, List<ModInfo>> modsById =
            new Dictionary<string, List<ModInfo>>(StringComparer.Ordinal);

        foreach (ModInfo info in mMods)
        {
            info.Issues.Clear();
            info.DependencyLines.Clear();
            info.HasDuplicateId = false;

            if (info.LoadFailed)
                continue;

            string modId = (info.ModId ?? string.Empty).Trim();
            if (modId.Length == 0)
                continue;

            List<ModInfo> sameIdMods;
            if (!modsById.TryGetValue(modId, out sameIdMods))
            {
                sameIdMods = new List<ModInfo>();
                modsById[modId] = sameIdMods;
            }

            sameIdMods.Add(info);
        }

        foreach (KeyValuePair<string, List<ModInfo>> pair in modsById)
        {
            List<ModInfo> sameIdMods = pair.Value;
            if (sameIdMods.Count <= 1)
                continue;

            bool versionsDiffer = VersionsDiffer(sameIdMods);
            string description = DescribeMods(sameIdMods);

            foreach (ModInfo info in sameIdMods)
            {
                info.HasDuplicateId = true;
                if (versionsDiffer)
                {
                    info.Issues.Add(new ModIssue(IssueKind.DuplicateVersion,
                        "同一 Mod ID「" + pair.Key + "」存在多个版本：" + description +
                        "。加载器按加载顺序取第一个匹配项，依赖可能指向其它版本。", true));
                }
                else
                {
                    info.Issues.Add(new ModIssue(IssueKind.DuplicateFolder,
                        "同一 Mod ID「" + pair.Key + "」被多个文件夹重复提供：" + description + "。", false));
                }
            }
        }

        // Both diagnostics and cycle checking use the same resolved edges.
        var edges = new List<(ModInfo User, ModInfo Dependency)>();
        foreach (var info in mMods)
        {
            if (info.LoadFailed) continue;
            foreach (var dependency in info.Dependencies)
            {
                string line = "• " + dependency.Raw;
                bool exact = modsById.TryGetValue(dependency.Raw, out var candidates) && candidates.Any(m => m.Enabled);
                var kind = exact ? Relation.Required : dependency.Kind;
                if (!exact && kind != Relation.Required &&
                    modsById.TryGetValue(dependency.Expression, out var direct) && direct.Any(m => m.Enabled))
                {
                    candidates = direct;
                    exact = true;
                }
                if (!exact && !dependency.Valid)
                {
                    info.Issues.Add(new ModIssue(IssueKind.InvalidConstraint, "依赖表达式无效 " + dependency.Raw, true));
                    info.DependencyLines.Add(line + "（格式无效）");
                    continue;
                }
                line += kind switch
                {
                    Relation.Optional => "（可选）",
                    Relation.Before => "（在它之前加载）",
                    Relation.After => "（在它之后加载）",
                    Relation.Conflict => "（互斥）",
                    _ => ""
                };
                bool api = !exact && dependency.ModId == ApiId;
                if (!exact && !api && !modsById.TryGetValue(dependency.ModId, out candidates))
                {
                    if (kind == Relation.Required)
                        info.Issues.Add(new ModIssue(IssueKind.MissingDependency,
                            "缺少依赖 Mod「" + dependency.ModId + "」" + DescribeConstraint(dependency) + "。", true));
                    info.DependencyLines.Add(line + "  →  未安装");
                    continue;
                }

                ModInfo target = null;
                bool enabled, matches;
                string versions;
                if (api)
                {
                    apiLevel ??= ReadApiLevel();
                    versions = apiLevel;
                    enabled = apiLevel.Length > 0;
                    matches = enabled && IsConstraintSatisfied(dependency, apiLevel);
                    line += enabled ? "  →  加载器 API " + apiLevel : "  →  加载器未提供扩展 API";
                }
                else
                {
                    var active = candidates.Where(m => m.Enabled).ToList();
                    enabled = active.Count > 0;
                    var pool = enabled ? active : candidates;
                    target = pool.FirstOrDefault(m => exact || IsConstraintSatisfied(dependency, m.ModVersion));
                    matches = target != null;
                    versions = DescribeVersions(pool);
                    line += enabled ? "  →  已启用" : "  →  已禁用";
                    if (candidates.Count > 1) line += "，" + candidates.Count + " 个文件夹";
                    line += "（" + versions + "）";
                }

                if (!matches)
                {
                    line += "，版本不符";
                    if (kind == Relation.Required)
                        info.Issues.Add(new ModIssue(IssueKind.VersionMismatch, api ?
                            "需要支持 " + dependency.Raw + " 的加载器，请检查游戏目录和 Fudimo_PVZModLoader.dll 版本。" :
                            "依赖 Mod「" + dependency.ModId + "」需要 " + DescribeConstraint(dependency) +
                            "，已安装 " + versions + "。", true));
                }
                if (kind == Relation.Required && !enabled && !api)
                {
                    line += "，需要启用";
                    info.Issues.Add(new ModIssue(IssueKind.DependencyDisabled, "依赖 Mod「" + dependency.ModId +
                        "」当前被禁用（文件夹：" + DescribeFolders(candidates) + "）。", false));
                }
                if (matches && enabled)
                {
                    if (kind == Relation.Conflict)
                    {
                        line += "，存在冲突";
                        info.Issues.Add(new ModIssue(IssueKind.Conflict, info.DisplayName + " 与 " +
                            (api ? ApiId : target.ModId) + " " + versions + " 互斥，请只启用其中一个。", true));
                    }
                    else if (!api && info.Enabled && kind != Relation.Optional)
                        edges.Add(kind == Relation.Before ? (target, info) : (info, target));
                }
                info.DependencyLines.Add(line);
            }
        }

        CheckCycles(edges);
        foreach (ModInfo info in mMods)
            ComputeModStatus(info);
    }

    private void CheckCycles(List<(ModInfo User, ModInfo Dependency)> edges)
    {
        var waiting = mMods.Where(m => m.Enabled && !m.LoadFailed).ToDictionary(m => m, _ => 0);
        var users = new Dictionary<ModInfo, List<ModInfo>>();
        foreach (var (user, target) in edges)
        {
            if (!users.TryGetValue(target, out var list)) users[target] = list = [];
            list.Add(user);
            waiting[user]++;
        }
        var ready = new Queue<ModInfo>(waiting.Where(pair => pair.Value == 0).Select(pair => pair.Key));
        while (ready.TryDequeue(out var mod))
        {
            if (!users.TryGetValue(mod, out var list)) continue;
            foreach (var user in list)
                if (--waiting[user] == 0) ready.Enqueue(user);
        }
        foreach (var (mod, count) in waiting)
            if (count != 0)
                mod.Issues.Add(new ModIssue(IssueKind.DependencyCycle, "依赖链中存在循环，加载器无法完成初始化。", true));
    }

    private static void ComputeModStatus(ModInfo info)
    {
        if (info.LoadFailed)
        {
            info.StatusText = "读取失败";
            return;
        }

        if (!info.Enabled)
        {
            info.StatusText = "已禁用";
            return;
        }

        bool missingDependency = false;
        bool versionMismatch = false;
        bool duplicateVersion = false;
        bool duplicateFolder = false;
        bool dependencyDisabled = false;

        foreach (ModIssue issue in info.Issues)
        {
            switch (issue.Kind)
            {
                case IssueKind.Conflict:
                    info.StatusText = "模组互斥";
                    return;
                case IssueKind.InvalidConstraint:
                    info.StatusText = "依赖无效";
                    return;
                case IssueKind.DependencyCycle:
                    info.StatusText = "循环依赖";
                    return;
                case IssueKind.MissingDependency:
                    missingDependency = true;
                    break;
                case IssueKind.VersionMismatch:
                    versionMismatch = true;
                    break;
                case IssueKind.DuplicateVersion:
                    duplicateVersion = true;
                    break;
                case IssueKind.DuplicateFolder:
                    duplicateFolder = true;
                    break;
                case IssueKind.DependencyDisabled:
                    dependencyDisabled = true;
                    break;
            }
        }

        if (missingDependency)
        {
            info.StatusText = "缺少依赖";
        }
        else if (versionMismatch)
        {
            info.StatusText = "版本不符";
        }
        else if (duplicateVersion)
        {
            info.StatusText = "ID 冲突";
        }
        else if (duplicateFolder)
        {
            info.StatusText = "ID 重复";
        }
        else if (dependencyDisabled)
        {
            info.StatusText = "依赖被禁用";
        }
        else
        {
            info.StatusText = "正常";
        }
    }

    private static bool VersionsDiffer(List<ModInfo> mods)
    {
        string first = string.Empty;
        foreach (ModInfo info in mods)
        {
            string version = (info.ModVersion ?? string.Empty).Trim();
            if (version.Length == 0)
                continue;

            if (first.Length == 0)
            {
                first = version;
                continue;
            }

            if (CompareVersions(first, version) != 0)
                return true;
        }

        return false;
    }

    private static string DescribeMods(List<ModInfo> mods)
    {
        List<string> parts = new List<string>();
        foreach (ModInfo info in mods)
        {
            string version = string.IsNullOrWhiteSpace(info.ModVersion)
                ? "未知版本"
                : info.ModVersion.Trim();
            parts.Add(version + "（文件夹 " + info.FolderName + "）");
        }

        return string.Join("、", parts.ToArray());
    }

    private static string DescribeVersions(List<ModInfo> mods)
    {
        List<string> versions = new List<string>();
        foreach (ModInfo info in mods)
        {
            string version = string.IsNullOrWhiteSpace(info.ModVersion)
                ? "未知版本"
                : info.ModVersion.Trim();

            bool exists = false;
            foreach (string existing in versions)
            {
                if (string.Equals(existing, version, StringComparison.OrdinalIgnoreCase))
                {
                    exists = true;
                    break;
                }
            }

            if (!exists)
                versions.Add(version);
        }

        return string.Join(" / ", versions.ToArray());
    }

    private static string DescribeFolders(List<ModInfo> mods)
    {
        List<string> folders = new List<string>();
        foreach (ModInfo info in mods)
            folders.Add(info.FolderName);

        return string.Join("、", folders.ToArray());
    }

    private static string DescribeConstraint(DependencyRef dependency)
    {
        if (dependency.Operator.Length == 0)
            return string.Empty;

        return "（要求 " + dependency.Expression[dependency.ModId.Length..].Trim() + "）";
    }

    internal List<string> CollectLaunchProblems()
    {
        List<string> problems = new List<string>();

        foreach (ModInfo info in mMods)
        {
            if (!info.Enabled)
                continue;
            if (info.LoadFailed)
            {
                problems.Add("• 「" + info.FolderName + "」无法读取元信息，依赖未知。");
                continue;
            }

            foreach (ModIssue issue in info.Issues)
            {
                if (issue.Kind is not (IssueKind.DuplicateFolder or IssueKind.DuplicateVersion) ||
                    mMods.Count(m => m.Enabled && m.ModId == info.ModId) > 1)
                {
                    problems.Add("• 「" + info.DisplayName + "」（文件夹：" + info.FolderName + "）：" +
                                 issue.Message);
                }
            }
        }

        return problems;
    }
}
