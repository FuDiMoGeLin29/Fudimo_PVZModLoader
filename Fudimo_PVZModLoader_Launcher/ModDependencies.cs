using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;

namespace Fudimo_PVZModLoader_Launcher;

internal sealed partial class ModCatalog
{
    private static DependencyRef ParseDependency(string raw)
    {
        DependencyRef result = new DependencyRef();
        result.Raw = (raw ?? string.Empty).Trim();
        result.ModId = result.Raw;

        if (result.Raw.Length == 0)
            return result;

        string[] operators = { ">=", "<=", "==", ">", "<", "=", "@" };
        foreach (string candidate in operators)
        {
            int index = result.Raw.IndexOf(candidate, StringComparison.Ordinal);
            if (index <= 0)
                continue;

            string idPart = result.Raw.Substring(0, index).Trim();
            string versionPart = result.Raw.Substring(index + candidate.Length).Trim();
            if (idPart.Length == 0 || versionPart.Length == 0)
                continue;
            if (!LooksLikeVersion(versionPart))
                continue;

            result.ModId = idPart;
            result.Operator = candidate == "==" ? "=" : candidate;
            result.Version = versionPart;
            break;
        }

        return result;
    }

    private static bool LooksLikeVersion(string text)
    {
        if (text.Length == 0 || !char.IsDigit(text[0]))
            return false;

        foreach (char c in text)
        {
            if (!char.IsLetterOrDigit(c) && c != '.' && c != '-' && c != '_' && c != '+')
                return false;
        }

        return true;
    }

    private static bool IsConstraintSatisfied(string op, string required, string actual)
    {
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
            if (char.IsLetterOrDigit(c))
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

    private void RecomputeDependencyStates()
    {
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

        foreach (ModInfo info in mMods)
        {
            if (info.LoadFailed)
                continue;

            foreach (DependencyRef dependency in info.Dependencies)
            {
                string line = "• " + dependency.Raw;

                List<ModInfo> candidates;
                if (!modsById.TryGetValue(dependency.Raw, out candidates) &&
                    !modsById.TryGetValue(dependency.ModId, out candidates))
                {
                    line += "  →  未安装";
                    info.Issues.Add(new ModIssue(IssueKind.MissingDependency,
                        "缺少依赖 Mod「" + dependency.ModId + "」" +
                        DescribeConstraint(dependency) + "。", true));
                    info.DependencyLines.Add(line);
                    continue;
                }

                List<ModInfo> enabledCandidates = new List<ModInfo>();
                foreach (ModInfo candidate in candidates)
                {
                    if (candidate.Enabled)
                        enabledCandidates.Add(candidate);
                }

                List<ModInfo> pool = enabledCandidates.Count > 0 ? enabledCandidates : candidates;
                string versionText = DescribeVersions(candidates);

                string resolution = enabledCandidates.Count > 0 ? "已启用" : "已禁用";
                if (candidates.Count > 1)
                    resolution += "，" + candidates.Count + " 个文件夹";
                line += "  →  " + resolution + "（" + versionText + "）";

                if (dependency.Operator.Length > 0 && !modsById.ContainsKey(dependency.Raw))
                {
                    // Launcher 支持版本比较，但加载器最终查找完整 ID。
                    info.Issues.Add(new ModIssue(IssueKind.MissingDependency,
                        "加载器会按完整 ID 查找「" + dependency.Raw + "」，请确认 DLL 中声明的依赖。", true));
                    bool satisfied = false;
                    foreach (ModInfo candidate in pool)
                    {
                        if (IsConstraintSatisfied(dependency.Operator, dependency.Version, candidate.ModVersion))
                        {
                            satisfied = true;
                            break;
                        }
                    }

                    if (!satisfied)
                    {
                        line += "，要求 " + dependency.Operator + dependency.Version + " → 版本不符";
                        info.Issues.Add(new ModIssue(IssueKind.VersionMismatch,
                            "依赖 Mod「" + dependency.ModId + "」版本不符：需要 " +
                            dependency.Operator + " " + dependency.Version + "，已安装 " + versionText + "。", true));
                    }
                }

                if (enabledCandidates.Count == 0)
                {
                    line += "，需要启用";
                    info.Issues.Add(new ModIssue(IssueKind.DependencyDisabled,
                        "依赖 Mod「" + dependency.ModId + "」当前被禁用（文件夹：" +
                        DescribeFolders(candidates) + "）。", false));
                }

                info.DependencyLines.Add(line);
            }
        }

        CheckCycles(modsById);
        foreach (ModInfo info in mMods)
            ComputeModStatus(info);
    }

    // 加载器遇到循环依赖会终止初始化。按真实 ID 排除可初始化的节点，
    // 剩余模组自身处于环中，或依赖了环中的模组。
    private static void CheckCycles(Dictionary<string, List<ModInfo>> byId)
    {
        var active = byId.Values.Select(group => group.FirstOrDefault(m => m.Enabled))
            .OfType<ModInfo>().ToDictionary(m => m.ModId, StringComparer.Ordinal);
        var waiting = new Dictionary<ModInfo, int>();
        var users = new Dictionary<ModInfo, List<ModInfo>>();
        var ready = new Queue<ModInfo>();
        foreach (var mod in active.Values)
        {
            int count = 0;
            foreach (var dep in mod.Dependencies)
            {
                if (!active.TryGetValue(dep.Raw, out var target)) continue;
                if (!users.TryGetValue(target, out var list)) users[target] = list = [];
                list.Add(mod);
                count++;
            }
            if (count == 0) ready.Enqueue(mod);
            waiting[mod] = count;
        }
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

        return "（要求 " + dependency.Operator + " " + dependency.Version + "）";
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
