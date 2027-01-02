using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Linq;
using System.Text;

namespace Fudimo_PVZModLoader_Launcher;

internal sealed partial class ModCatalog
{
    internal enum IssueKind
    {
        Conflict,
        InvalidConstraint,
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

    // 先按完整 ID 查找，随后解析可选标记和版本约束。
    internal enum Relation { Required, Optional, Before, After, Conflict }

    internal sealed class DependencyRef
    {
        public string Raw;
        public string ModId;
        public string Operator;
        public Relation Kind;
        public bool Valid = true;
        public string Expression = "";
        public string Upper = "";
        public string Version;

        public DependencyRef()
        {
            Raw = string.Empty;
            ModId = string.Empty;
            Operator = string.Empty;
            Version = string.Empty;
        }
    }

    internal sealed class ModInfo : INotifyPropertyChanged
    {
        public string FolderName;
        public string DllPath;
        public bool IsPack;
        public string PackType = "Both";
            public int DataPriority, ResourcePriority;
            public string Kind => IsPack ? (PackType == "Resources" ? "资源包" : "数据包") : "DLL 模组";
        public string DisplayId => IsPack ? Kind + " · " + Id : Id;
        public string ModId;
        public string ModName;
        public string ModVersion;
        public string ModAuthor;
        public string ModDescription;
        public string UpdateUrl = "";
        public string ModIcon = string.Empty;
        public string ModCover = string.Empty;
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

        // 仅为有绑定的行暂存显示值。依赖和循环检查完成后一次性发布最终状态。
        public event PropertyChangedEventHandler? PropertyChanged;
        internal bool IsObserved => PropertyChanged != null;
        internal readonly record struct RowState(bool Enabled, string Label, bool Error, bool Warning, string Hint);
        internal RowState CaptureRow() => new(Enabled, Label, Error, Warning, Hint);

        internal void NotifyRowChanges(RowState before)
        {
            void Changed(string name) => PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
            if (before.Enabled != Enabled)
            {
                Changed(nameof(IsEnabled));
                Changed(nameof(Off));
            }
            if (before.Label != Label) Changed(nameof(Label));
            if (before.Error != Error) Changed(nameof(Error));
            if (before.Warning != Warning) Changed(nameof(Warning));
            if (before.Hint != Hint) Changed(nameof(Hint));
        }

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
        string directory = Path.Combine(modsDirectory, folderName);
        string pack = Path.Combine(directory, ModMetadata.PackName);
        info.DllPath = pack;
        try
        {
            ModMetadata metadata;
            try
            {
                File.GetAttributes(pack);
                info.IsPack = true;
            }
            catch (FileNotFoundException) { }

            if (info.IsPack)
                metadata = ModMetadata.ReadPack(pack, sAnsiEncoding);
            else
            {
                info.DllPath = Path.Combine(directory, folderName + ".dll");
                if (!File.Exists(info.DllPath))
                {
                    MarkLoadFailed(info, $"请在模组目录放入 {folderName}.dll 或 {ModMetadata.PackName}。");
                    return info;
                }
                metadata = ModMetadata.Read(info.DllPath, sAnsiEncoding);
            }
            if (metadata.Id == ApiId)
                throw new InvalidDataException("pvz:ModAPI 为加载器保留标识。");
            info.ModId = metadata.Id;
            info.ModName = metadata.Name;
            info.ModDescription = metadata.Description;
            info.ModIcon = metadata.Icon ?? string.Empty;
            info.ModCover = metadata.Cover ?? string.Empty;
            info.ModAuthor = metadata.Author;
            info.ModVersion = metadata.Version;
            info.UpdateUrl = metadata.UpdateUrl;
                info.PackType = metadata.PackType;
                info.DataPriority = metadata.DataPriority;
                info.ResourcePriority = metadata.ResourcePriority;

            var seen = new HashSet<string>(StringComparer.Ordinal);
            foreach (string raw in metadata.Dependencies)
            {
                DependencyRef dependency = ParseDependency(raw);
                if (seen.Add(dependency.Raw))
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
        info.ModDescription = "读取失败：" + message + Environment.NewLine + "路径：" + info.DllPath;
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
        if (ContainsText(info.DisplayName, keyword) || ContainsText(info.Kind, keyword) ||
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
        builder.AppendLine(info.Kind);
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
