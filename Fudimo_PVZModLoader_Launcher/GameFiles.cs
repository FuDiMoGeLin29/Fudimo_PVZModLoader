using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Runtime.InteropServices;
using System.Threading.Tasks;

namespace Fudimo_PVZModLoader_Launcher;

internal sealed partial class ModCatalog
{
    private const string DisableModsFileName = "Fudimo_PVZModLoader_DisableMods.txt";
    private const string ModsDirectoryName = "mods";
    private const string LoaderDllName = "Fudimo_PVZModLoader.dll";
    private const string InjectorDllName = "RunGameAndInjectDll.dll";
    internal const string GameExeName = "PlantsVsZombies.exe";
    private const string LogFileName = "Fudimo_PVZModLoader_latest.log";
    internal const string GameProcessName = "PlantsVsZombies";

    internal const int MaxLogBytes = 128 * 1024;
    internal const int MaxDependencyProblemsShown = 20;
    internal const int GameStartTimeoutSeconds = 25;

    internal static readonly string[] ColumnTitles =
    {
        "启用",
        "Mod 名称",
        "版本",
        "作者",
        "Mod ID",
        "依赖",
        "状态"
    };

    private int mSortColumn = 1;
    private bool mSortAscending = true;

    internal string GameDirectory => mGameDirectory;
    internal string ModsDirectoryPath => InGame(ModsDirectoryName);
    internal string DisableModsFilePath => InGame(DisableModsFileName);
    internal string LogFilePath => InGame(LogFileName);
    private string LoaderDllPath => InGame(LoaderDllName);
    private string InjectorDllPath => InGame(InjectorDllName);
    private string InGame(string name) => mGameDirectory.Length == 0 ? "" : Path.Combine(mGameDirectory, name);

    private static string SettingsFilePath
    {
        get
        {
            string directory = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
                "Fudimo_PVZModLoader_Launcher");
            return Path.Combine(directory, "settings.ini");
        }
    }

    private static Dictionary<string, string> ReadSettingsFile(string path)
    {
        Dictionary<string, string> result =
            new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);

        try
        {
            if (!File.Exists(path))
                return result;

            foreach (string raw in File.ReadAllLines(path, Encoding.UTF8))
            {
                string line = raw.Trim();
                if (line.Length == 0 || line[0] == '#')
                    continue;

                int index = line.IndexOf('=');
                if (index <= 0)
                    continue;

                string key = line.Substring(0, index).Trim();
                string value = line.Substring(index + 1).Trim();
                if (key.Length > 0)
                    result[key] = value;
            }
        }
        catch
        {
        }

        return result;
    }

    private static string GetSetting(Dictionary<string, string> values, string key)
    {
        string value;
        return values.TryGetValue(key, out value) ? (value ?? string.Empty) : string.Empty;
    }

    internal static bool IsTrue(string value)
    {
        return string.Equals(value, "1", StringComparison.OrdinalIgnoreCase) ||
               string.Equals(value, "true", StringComparison.OrdinalIgnoreCase) ||
               string.Equals(value, "yes", StringComparison.OrdinalIgnoreCase);
    }

    internal static bool HasGameExecutable(string directory)
    {
        return !string.IsNullOrEmpty(directory) &&
               File.Exists(Path.Combine(directory, GameExeName));
    }

    internal string DetectGameDirectory()
    {
        List<string> candidates = new List<string>();
        AddDirectoryCandidate(candidates, Setting("GameDirectory"));
        AddDirectoryCandidate(candidates, Environment.CurrentDirectory);

        // 兼容游戏目录、解决方案目录和 bin/Release/.../publish。
        for (var dir = new DirectoryInfo(AppContext.BaseDirectory); dir != null; dir = dir.Parent)
        {
            AddDirectoryCandidate(candidates, dir.FullName);
            AddDirectoryCandidate(candidates, Path.Combine(dir.FullName, "game"));
        }

        foreach (string candidate in candidates)
        {
            if (HasGameExecutable(candidate))
                return Path.GetFullPath(candidate);
        }

        return string.Empty;
    }

    private static void AddDirectoryCandidate(List<string> candidates, string candidate)
    {
        if (string.IsNullOrWhiteSpace(candidate))
            return;

        string full;
        try
        {
            full = Path.GetFullPath(candidate);
        }
        catch
        {
            return;
        }

        if (!Directory.Exists(full))
            return;

        foreach (string existing in candidates)
        {
            if (string.Equals(existing, full, StringComparison.OrdinalIgnoreCase))
                return;
        }

        candidates.Add(full);
    }

    internal bool ValidateLaunchEnvironment(out string message)
    {
        List<string> problems = new List<string>();

        if (string.IsNullOrEmpty(mGameDirectory))
        {
            problems.Add("尚未选择游戏目录。");
        }
        else
        {
            if (!Directory.Exists(mGameDirectory))
                problems.Add("游戏目录不存在：" + mGameDirectory);
            if (!HasGameExecutable(mGameDirectory))
                problems.Add("游戏目录中未找到 " + GameExeName + "。");
            if (!File.Exists(LoaderDllPath))
                problems.Add("游戏目录中未找到 " + LoaderDllName + "。");
            if (!File.Exists(InjectorDllPath))
                problems.Add("游戏目录中未找到 " + InjectorDllName + "。");
            if (!Directory.Exists(ModsDirectoryPath))
                problems.Add("游戏目录中未找到 mods 文件夹，加载器会直接退出。");
        }

        if (problems.Count == 0)
        {
            message = string.Empty;
            return true;
        }

        message = "无法启动游戏：\r\n\r\n• " + string.Join("\r\n• ", problems.ToArray());
        return false;
    }

    private static string ReadLogTail(string path, int maxBytes)
    {
        using (FileStream stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
        {
            long length = stream.Length;
            long start = Math.Max(0, length - maxBytes);
            stream.Seek(start, SeekOrigin.Begin);

            byte[] buffer = new byte[length - start];
            int read = 0;
            while (read < buffer.Length)
            {
                int count = stream.Read(buffer, read, buffer.Length - read);
                if (count <= 0)
                    break;
                read += count;
            }

            string text = sAnsiEncoding.GetString(buffer, 0, read);
            if (text.Length > 0 && text[0] == '\uFEFF')
                text = text.Substring(1);

            if (start > 0)
            {
                int newline = text.IndexOf('\n');
                if (newline >= 0 && newline + 1 < text.Length)
                    text = text.Substring(newline + 1);
                text = "……（仅显示日志末尾）……" + Environment.NewLine + text;
            }

            return text;
        }
    }

    internal static string FormatFileSize(long bytes)
    {
        if (bytes < 1024)
            return bytes + " B";
        if (bytes < 1024 * 1024)
            return string.Format("{0:0.0} KB", bytes / 1024.0);

        return string.Format("{0:0.0} MB", bytes / (1024.0 * 1024.0));
    }

    // .NET 的默认编码是 UTF-8，旧模板的窄字符串使用 GBK。
    private static readonly Encoding sAnsiEncoding = CodePagesEncodingProvider.Instance.GetEncoding(936)!;
    private static readonly Encoding FolderEncoding = GetFolderEncoding();

    private static Encoding GetFolderEncoding()
    {
        Encoding system = CodePagesEncodingProvider.Instance.GetEncoding(0) ?? Encoding.UTF8;
        if (system.CodePage == 65001) return new UTF8Encoding(false, true);
        var strict = (Encoding)system.Clone();
        strict.EncoderFallback = EncoderFallback.ExceptionFallback;
        strict.DecoderFallback = DecoderFallback.ExceptionFallback;
        return strict;
    }

    private readonly Dictionary<string, string> settings;
    private readonly string settingsPath;

    internal ModCatalog(string? settingsFile = null)
    {
        settingsPath = settingsFile ?? SettingsFilePath;
        settings = ReadSettingsFile(settingsPath);
    }

    private string mGameDirectory = "";
    private List<ModInfo> mMods = [];
    private SortedSet<string> disabled = new(StringComparer.OrdinalIgnoreCase);
    private string disabledText = "";

    internal string Setting(string key) => GetSetting(settings, key);
    internal int Count => mMods.Count;
    internal int EnabledCount => mMods.Count(m => m.Enabled);
    internal int ProblemCount => mMods.Count(m => m.HasProblem);
    internal int SortColumn => mSortColumn;
    internal bool Ascending => mSortAscending;

    internal void SortBy(int column)
    {
        mSortAscending = mSortColumn != column || !mSortAscending;
        mSortColumn = column;
    }

    internal void SaveSettings(bool minimize, int width, int height, int split, bool largeAddress, bool memory64, bool groupMemory64 = true)
    {
        settings["GameDirectory"] = mGameDirectory;
        settings["MinimizeAfterLaunch"] = minimize ? "1" : "0";
        settings["LargeAddressAware"] = largeAddress ? "1" : "0";
        settings["Memory64"] = memory64 ? "1" : "0";
        settings["GroupMemory64"] = groupMemory64 ? "1" : "0";
        settings["WindowWidth"] = width.ToString();
        settings["WindowHeight"] = height.ToString();
        settings["SplitterDistance"] = split.ToString();
        Directory.CreateDirectory(Path.GetDirectoryName(settingsPath)!);
        AtomicWrite(settingsPath, string.Join("\r\n", settings.Select(p => $"{p.Key}={p.Value}")) + "\r\n",
            new UTF8Encoding(false));
    }

    private static void AtomicWrite(string path, string text, Encoding encoding)
    {
        string temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            File.WriteAllText(temp, text, encoding);
            File.Move(temp, path, true);
        }
        finally { File.Delete(temp); }
    }

    // 与加载器使用相同的编码和大小限制。StreamReader 自动识别 BOM 时会改用宽松解码，
    // 可能把截断的目录名替换为 U+FFFD，随后保存就会丢失原来的禁用项。
    private const int DisableListLimit = 16 * 1024 * 1024;
    private static readonly Encoding[] ListEncodings =
    [
        new UTF32Encoding(false, true, true), new UTF32Encoding(true, true, true),
        new UnicodeEncoding(false, true, true), new UnicodeEncoding(true, true, true),
        new UTF8Encoding(true, true)
    ];

    private static string ReadList(string path)
    {
        try
        {
            using var file = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read);
            if (file.Length > DisableListLimit) throw new InvalidDataException("禁用清单超过 16 MiB。");
            var bytes = new byte[(int)file.Length];
            file.ReadExactly(bytes);
            ReadOnlySpan<byte> data = bytes;
            Encoding encoding = FolderEncoding;
            foreach (var format in ListEncodings)
            {
                if (!data.StartsWith(format.Preamble)) continue;
                encoding = format;
                data = data[format.Preamble.Length..];
                break;
            }
            string text = encoding.GetString(data);
            if (text.Contains('\0')) throw new InvalidDataException("禁用清单含有空字符，请检查文件编码。");
            return text;
        }
        catch (FileNotFoundException) { return ""; }
        catch (DecoderFallbackException error)
        {
            throw new InvalidDataException("禁用清单编码无效，请使用系统编码或带 BOM 的 Unicode。", error);
        }
    }

    private static void WriteList(string path, string text)
    {
        Encoding encoding = FolderEncoding;
        try
        {
            byte[] data = encoding.GetBytes(text);
            if (encoding.GetString(data) != text || ListEncodings.Any(e => data.AsSpan().StartsWith(e.Preamble)))
                encoding = ListEncodings[^1];
        }
        catch (EncoderFallbackException) { encoding = ListEncodings[^1]; }
        if (encoding.GetByteCount(text) + encoding.Preamble.Length > DisableListLimit)
            throw new InvalidDataException("禁用清单超过 16 MiB。");
        AtomicWrite(path, text, encoding);
    }

    internal async Task ScanAsync(string directory)
    {
        directory = Path.GetFullPath(directory.Trim().Trim('"'));
        if (!Directory.Exists(directory)) throw new DirectoryNotFoundException("找不到游戏目录 " + directory);
        // 后台完成整个扫描，再在调用线程替换列表，不把半成品交给筛选或排序。
        var (text, folders, mods) = await Task.Run(() => ReadMods(directory));
        mGameDirectory = directory;
        disabled = folders;
        disabledText = text;
        mMods = mods;
        RecomputeDependencyStates();
    }

    private static (string, SortedSet<string>, List<ModInfo>) ReadMods(string directory)
    {
        var text = ReadList(Path.Combine(directory, DisableModsFileName));
        var folders = new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
        var legacy = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        using var lines = new StringReader(text);
        while (lines.ReadLine() is { } line)
        {
            string name = line.Trim();
            if (name.StartsWith('"'))
            {
                if (name.Length < 3 || name.IndexOf('"', 1) != name.Length - 1)
                    throw new InvalidDataException("禁用清单中目录名的双引号不匹配。");
                folders.Add(name[1..^1]);
            }
            else
            {
                if (name.Length > 0) folders.Add(name);
                // 旧版会写出未经转义的原名，只为实际存在的同名目录保留空白。
                if (name.Length != line.Length) legacy.Add(line);
            }
        }
        var mods = new List<ModInfo>();
        var root = Path.Combine(directory, ModsDirectoryName);
        if (Directory.Exists(root))
        {
            foreach (var dir in Directory.GetDirectories(root).Order(StringComparer.OrdinalIgnoreCase))
            {
                string folder = Path.GetFileName(dir);
                var mod = ReadModMetadata(root, folder);
                if (legacy.Contains(folder)) folders.Add(folder);
                mod.Enabled = !folders.Contains(folder);
                mods.Add(mod);
            }
        }
        return (text, folders, mods);
    }

    internal void SaveDisabled(bool? enable = null, ModInfo? selected = null, HashSet<ModInfo>? selection = null)
    {
        if (ReadList(DisableModsFilePath) != disabledText)
            throw new IOException("禁用清单已被其他程序修改，请先刷新。");
        // 保留尚未安装的条目，对已安装目录使用磁盘上的实际大小写。
        var next = new SortedSet<string>(disabled, StringComparer.OrdinalIgnoreCase);
        foreach (var mod in mMods)
        {
            bool enabled = selection?.Contains(mod) ?? ((selected == null || mod == selected) ? enable ?? mod.Enabled : mod.Enabled);
            next.Remove(mod.FolderName);
            if (!enabled) next.Add(mod.FolderName);
        }
        // Windows 目录名不能包含双引号，只有首尾空白和开头的 BOM 需要保护。
        string text = string.Concat(next.Select(f => f.Length != f.Trim().Length || f.StartsWith('\uFEFF')
            ? "\"" + f + "\"\r\n" : f + "\r\n"));
        var observed = mMods.Where(m => m.IsObserved).Select(m => (Mod: m, Before: m.CaptureRow())).ToArray();
        WriteList(DisableModsFilePath, text);
        disabledText = text;
        disabled = next;
        foreach (var mod in mMods) mod.Enabled = !disabled.Contains(mod.FolderName);
        RecomputeDependencyStates();
        foreach (var (mod, before) in observed) mod.NotifyRowChanges(before);
    }

    internal string ReadLog(out string caption)
    {
        caption = LogFileName;
        if (GameDirectory.Length == 0) return "请先选择游戏目录。";
        var file = new FileInfo(LogFilePath);
        if (!file.Exists) return "尚未生成日志。启动游戏后可在这里查看。";
        caption += $"    ·    {FormatFileSize(file.Length)}    ·    {file.LastWriteTime:MM-dd HH:mm:ss}";
        return ReadLogTail(file.FullName, MaxLogBytes);
    }

    // 只在确认启动后加载选定目录的启动组件，刷新列表从不加载 Mod。
    internal const string MemoryServer = "Fudimo_Memory64.exe";

    internal unsafe GameLaunch StartGame(bool largeAddress, bool memory64, bool groupMemory64 = true)
    {
        if (IntPtr.Size != 4) throw new PlatformNotSupportedException("请使用 x86 启动器。");
        if ((largeAddress || memory64) && !Environment.Is64BitOperatingSystem)
            throw new PlatformNotSupportedException("这两项内存选项需要 64 位 Windows。");
        if (memory64) GameLaunch.ValidateMemory64(LoaderDllPath, InGame(MemoryServer));
        string previous = Environment.CurrentDirectory;
        string? oldCopy = Environment.GetEnvironmentVariable(GameLaunch.CopyVariable);
        string? oldMemory = Environment.GetEnvironmentVariable(GameLaunch.MemoryVariable);
        string? oldGroup = Environment.GetEnvironmentVariable(GameLaunch.GroupVariable);
        var launch = new GameLaunch(GameDirectory, largeAddress);
        nint library = 0;
        try
        {
            library = NativeLibrary.Load(InjectorDllPath);
            var run = (delegate* unmanaged[Cdecl]<byte>)NativeLibrary.GetExport(library, "RunGameAndInjectDll");
            bool reportsPid = NativeLibrary.TryGetExport(library, "GetLaunchedGameProcessId", out nint getPid);
            if (largeAddress && !reportsPid)
                throw new InvalidOperationException("启用大内存前，请更新游戏目录中的 " + InjectorDllName + "。");
            if (memory64 && groupMemory64 && reportsPid) launch.PrepareMemoryGroup(GameDirectory);
            Environment.CurrentDirectory = GameDirectory;
            Environment.SetEnvironmentVariable(GameLaunch.CopyVariable, launch.CopyId);
            Environment.SetEnvironmentVariable(GameLaunch.MemoryVariable, memory64 ? "1" : null);
            Environment.SetEnvironmentVariable(GameLaunch.GroupVariable, launch.GroupId);
            if (run() == 0) throw new InvalidOperationException("启动组件返回失败，请检查游戏目录及日志。");
            if (reportsPid)
            {
                int pid = ((delegate* unmanaged[Cdecl]<int>)getPid)();
                if (pid > 0) launch.ProcessId = pid;
            }
            return launch;
        }
        catch
        {
            launch.Dispose();
            throw;
        }
        finally
        {
            Environment.SetEnvironmentVariable(GameLaunch.CopyVariable, oldCopy);
            Environment.SetEnvironmentVariable(GameLaunch.MemoryVariable, oldMemory);
            Environment.SetEnvironmentVariable(GameLaunch.GroupVariable, oldGroup);
            Environment.CurrentDirectory = previous;
            if (library != 0) NativeLibrary.Free(library);
        }
    }
}
