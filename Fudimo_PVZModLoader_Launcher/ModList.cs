using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

namespace Fudimo_PVZModLoader_Launcher;

internal sealed partial class ModCatalog
{
    internal enum IssueKind
    {
        DependencyCycle,
        MissingDependency,
        VersionMismatch,
        DependencyDisabled,
        DuplicateVersion,
        DuplicateFolder
    }

    internal sealed class ModIssue
    {
        public IssueKind Kind;
        public string Message;
        public bool IsError;

        public ModIssue(IssueKind kind, string message, bool isError)
        {
            Kind = kind;
            Message = message;
            IsError = isError;
        }
    }

    /// <summary>
    /// 一条依赖声明。加载器本身只按 ModId 精确匹配；这里额外兼容
    /// "ModId>=1.2.0" / "ModId@1.2.0" 这类带版本约束的写法用于界面提示，
    /// 普通 "ModId" 不受影响。
    /// </summary>
    internal sealed class DependencyRef
    {
        public string Raw;
        public string ModId;
        public string Operator;
        public string Version;

        public DependencyRef()
        {
            Raw = string.Empty;
            ModId = string.Empty;
            Operator = string.Empty;
            Version = string.Empty;
        }
    }

    internal sealed class ModInfo
    {
        public string FolderName;
        public string DllPath;
        public string ModId;
        public string ModName;
        public string ModVersion;
        public string ModAuthor;
        public string ModDescription;
        public List<DependencyRef> Dependencies;
        public List<ModIssue> Issues;
        public List<string> DependencyLines;
        public bool LoadFailed;
        public string ErrorMessage;
        public bool Enabled;
        public bool HasDuplicateId;
        public string StatusText;

        public ModInfo()
        {
            FolderName = string.Empty;
            DllPath = string.Empty;
            ModId = string.Empty;
            ModName = string.Empty;
            ModVersion = string.Empty;
            ModAuthor = string.Empty;
            ModDescription = string.Empty;
            ErrorMessage = string.Empty;
            Dependencies = new List<DependencyRef>();
            Issues = new List<ModIssue>();
            DependencyLines = new List<string>();
            StatusText = "正常";
        }

        public bool IsEnabled => Enabled;
        public string Summary => BuildDependencySummary(this);
        public string Label => StatusText;
        public string Version => DisplayOrDash(ModVersion);
        public string Author => DisplayOrDash(ModAuthor);
        public string Id => DisplayOrDash(ModId);
        public string Hint => BuildItemToolTip(this);
        public bool Error => Enabled && (LoadFailed || HasErrorIssue(this));
        public bool Warning => Enabled && HasProblem && !Error;
        public bool Off => !Enabled;
        public string DisplayName
        {
            get { return string.IsNullOrWhiteSpace(ModName) ? FolderName : ModName; }
        }

        public bool HasProblem
        {
            get { return LoadFailed || Issues.Count > 0; }
        }
    }

    private static ModInfo ReadModMetadata(string modsDirectory, string folderName)
    {
        ModInfo info = new ModInfo();
        info.FolderName = folderName;
        info.DllPath = Path.Combine(Path.Combine(modsDirectory, folderName), folderName + ".dll");

        if (!File.Exists(info.DllPath))
        {
            MarkLoadFailed(info,
                "未找到 Mod DLL：" + info.DllPath +
                "\r\nMod 目录结构应为：mods\\<文件夹>\\<文件夹>.dll");
            return info;
        }

        try
        {
            ModMetadata metadata = ModMetadata.Read(info.DllPath, sAnsiEncoding);
            info.ModId = metadata.Id;
            info.ModName = metadata.Name;
            info.ModDescription = metadata.Description;
            info.ModAuthor = metadata.Author;
            info.ModVersion = metadata.Version;

            var seen = new HashSet<string>(StringComparer.Ordinal);
            foreach (string raw in metadata.Dependencies)
            {
                DependencyRef dependency = ParseDependency(raw);
                if (dependency.ModId.Length > 0 && seen.Add(dependency.Raw))
                    info.Dependencies.Add(dependency);
            }
        }
        catch (Exception ex)
        {
            MarkLoadFailed(info, "静态读取 Mod 信息失败：" + ex.Message);
        }
        return info;
    }

    private static void MarkLoadFailed(ModInfo info, string message)
    {
        info.LoadFailed = true;
        info.ErrorMessage = message;
        info.ModDescription = "读取失败：" + message + Environment.NewLine + "DLL：" + info.DllPath;
    }

    internal List<ModInfo> Visible(string keyword, bool onlyProblems)
    {
        List<ModInfo> result = new List<ModInfo>();

        keyword = keyword.Trim();

        foreach (ModInfo info in mMods)
        {
            if (onlyProblems && !info.HasProblem)
                continue;
            if (keyword.Length > 0 && !MatchesKeyword(info, keyword))
                continue;

            result.Add(info);
        }

        result.Sort(CompareMods);
        if (!mSortAscending)
            result.Reverse();

        return result;
    }

    private int CompareMods(ModInfo left, ModInfo right)
    {
        int result;

        switch (mSortColumn)
        {
            case 0:
                result = left.Enabled.CompareTo(right.Enabled);
                break;
            case 2:
                result = CompareVersions(left.ModVersion, right.ModVersion);
                break;
            case 3:
                result = string.Compare(left.ModAuthor, right.ModAuthor,
                    StringComparison.CurrentCultureIgnoreCase);
                break;
            case 4:
                result = string.Compare(left.ModId, right.ModId,
                    StringComparison.CurrentCultureIgnoreCase);
                break;
            case 5:
                result = string.Compare(BuildDependencySummary(left), BuildDependencySummary(right),
                    StringComparison.CurrentCultureIgnoreCase);
                break;
            case 6:
                result = string.Compare(left.StatusText, right.StatusText,
                    StringComparison.CurrentCultureIgnoreCase);
                break;
            default:
                result = string.Compare(left.DisplayName, right.DisplayName,
                    StringComparison.CurrentCultureIgnoreCase);
                break;
        }

        if (result == 0)
            result = string.Compare(left.FolderName, right.FolderName, StringComparison.OrdinalIgnoreCase);

        return result;
    }

    private static bool MatchesKeyword(ModInfo info, string keyword)
    {
        if (ContainsText(info.DisplayName, keyword) ||
            ContainsText(info.ModId, keyword) ||
            ContainsText(info.ModAuthor, keyword) ||
            ContainsText(info.FolderName, keyword) ||
            ContainsText(info.ModVersion, keyword))
        {
            return true;
        }

        foreach (DependencyRef dependency in info.Dependencies)
        {
            if (ContainsText(dependency.Raw, keyword))
                return true;
        }

        return false;
    }

    private static bool ContainsText(string text, string keyword)
    {
        return !string.IsNullOrEmpty(text) &&
               text.IndexOf(keyword, StringComparison.OrdinalIgnoreCase) >= 0;

    }

    private static string DisplayOrDash(string value)
    {
        return string.IsNullOrWhiteSpace(value) ? "—" : value;
    }

    internal static string BuildDependencySummary(ModInfo info)
    {
        if (info.LoadFailed)
            return "—";
        if (info.Dependencies.Count == 0)
            return "无";

        List<string> ids = new List<string>();
        foreach (DependencyRef dependency in info.Dependencies)
            ids.Add(dependency.Raw);

        return string.Join("、", ids.ToArray());
    }

    internal static string BuildDependencyText(ModInfo info)
    {
        if (info.LoadFailed)
            return "未知（Mod 元信息读取失败）";
        if (info.Dependencies.Count == 0)
            return "无（该 Mod 未声明依赖）";

        StringBuilder builder = new StringBuilder();
        foreach (string line in info.DependencyLines)
        {
            if (builder.Length > 0)
                builder.AppendLine();
            builder.Append(line);
        }

        return builder.ToString();
    }

    internal static string BuildIssueText(ModInfo info)
    {
        if (info.LoadFailed)
            return "读取失败：" + info.ErrorMessage;

        if (info.Issues.Count == 0)
        {
            return info.Dependencies.Count == 0
                ? "该 Mod 未声明依赖，无需检查。"
                : "依赖检查通过：所有依赖均已找到并已启用。";
        }

        StringBuilder builder = new StringBuilder();
        foreach (ModIssue issue in info.Issues)
        {
            if (builder.Length > 0)
                builder.AppendLine();
            builder.Append("• ");
            builder.Append(issue.Message);
        }

        return builder.ToString();
    }

    internal static bool HasErrorIssue(ModInfo info)
    {
        foreach (ModIssue issue in info.Issues)
        {
            if (issue.IsError)
                return true;
        }

        return false;
    }

    internal static string BuildDescriptionText(ModInfo info)
    {
        if (info.LoadFailed)
            return info.ModDescription;
        if (string.IsNullOrWhiteSpace(info.ModDescription))
            return "（该 Mod 没有提供描述）";

        return info.ModDescription;
    }

    internal static string BuildItemToolTip(ModInfo info)
    {
        StringBuilder builder = new StringBuilder();
        builder.Append(info.DisplayName);
        builder.Append("（文件夹：");
        builder.Append(info.FolderName);
        builder.AppendLine("）");
        builder.AppendLine(info.Enabled ? "状态：已启用" : "状态：已禁用");

        if (info.LoadFailed)
        {
            builder.AppendLine("读取失败：" + info.ErrorMessage);
        }
        else
        {
            if (!string.IsNullOrWhiteSpace(info.ModId))
                builder.AppendLine("Mod ID：" + info.ModId);
            if (!string.IsNullOrWhiteSpace(info.ModVersion))
                builder.AppendLine("版本：" + info.ModVersion);
            if (info.Dependencies.Count > 0)
                builder.AppendLine("依赖：" + BuildDependencySummary(info));
        }

        if (info.Issues.Count > 0)
        {
            builder.AppendLine();
            foreach (ModIssue issue in info.Issues)
                builder.AppendLine("• " + issue.Message);
        }

        if (!string.IsNullOrWhiteSpace(info.ModDescription))
        {
            builder.AppendLine();
            builder.Append(Shorten(info.ModDescription, 400));
        }

        return builder.ToString();
    }

    private static string Shorten(string text, int maxLength)
    {
        if (string.IsNullOrEmpty(text) || text.Length <= maxLength)
            return text;

        return text.Substring(0, maxLength) + "…";
    }
}
