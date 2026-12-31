using System;
using System.Diagnostics;
using System.IO;
using System.Reflection.PortableExecutable;
using System.Threading;

namespace Fudimo_PVZModLoader_Launcher;

// 一次启动只拥有自己的临时文件。游戏目录、原版文件和其他实例不参与回收。
internal sealed class GameLaunch : IDisposable
{
    internal const string CopyVariable = "FUDIMO_PVZ_LAA_COPY";
    internal const string MemoryVariable = "FUDIMO_PVZ_MEMORY64";
    internal const string GroupVariable = "FUDIMO_PVZ_MEMORY64_GROUP";
    private const string Prefix = "PlantsVsZombies.Fudimo4G-";
    private readonly string? copy;
    private FileStream? guard;
    internal string? CopyId { get; }
    internal string? GroupId { get; private set; }
    internal string? GroupDirectory { get; private set; }
    private int disposed;
    internal int? ProcessId { get; set; }
    internal string ProcessName => copy == null ? ModCatalog.GameProcessName : Path.GetFileNameWithoutExtension(copy);

    internal static bool IsGame(string name) =>
        string.Equals(name, ModCatalog.GameProcessName, StringComparison.OrdinalIgnoreCase) ||
        (name.StartsWith(Prefix, StringComparison.OrdinalIgnoreCase) &&
         name.Length == Prefix.Length + 32 && Guid.TryParseExact(name.AsSpan(Prefix.Length), "N", out _));

    // 只读取 PE 头和版本资源。启动器不装入游戏加载器，也不负责启动辅助进程。
    internal static void ValidateMemory64(string loader, string server)
    {
        if (!File.Exists(server))
            throw new FileNotFoundException("游戏目录缺少 " + ModCatalog.MemoryServer + "，请更新加载器组件或关闭 64 位内存扩展。");
        using var stream = File.OpenRead(server);
        using var pe = new PEReader(stream);
        var headers = pe.PEHeaders;
        if (headers.CoffHeader.Machine != Machine.Amd64 || headers.PEHeader?.Magic != PEMagic.PE32Plus ||
            headers.IsDll || (headers.CoffHeader.Characteristics & Characteristics.ExecutableImage) == 0)
            throw new BadImageFormatException(ModCatalog.MemoryServer + " 需要使用 x64 版本。");

        const string protocol = "Fudimo_Memory64=1";
        if (FileVersionInfo.GetVersionInfo(loader).Comments != protocol ||
            FileVersionInfo.GetVersionInfo(server).Comments != protocol)
            throw new InvalidOperationException("内存扩展版本不匹配，请一起更新加载器 DLL、64 位辅助程序和启动器。");
    }

    private static void ValidateGameImage(PEHeaders headers)
    {
        if (headers.CoffHeader.Machine != Machine.I386 || headers.PEHeader?.Magic != PEMagic.PE32 ||
            headers.IsDll || (headers.CoffHeader.Characteristics & Characteristics.ExecutableImage) == 0)
            throw new BadImageFormatException("请选择 32 位的 PlantsVsZombies.exe（1.0.0.1051 版）。");
    }

    // 仅在实际启动前读文件，不在刷新列表或切换启用状态时扫描游戏。
    internal static string? CheckGameExecutable(string directory)
    {
        var path = Path.Combine(directory, ModCatalog.GameExeName);
        using var source = File.OpenRead(path);
        using var pe = new PEReader(source);
        ValidateGameImage(pe.PEHeaders);
        var info = FileVersionInfo.GetVersionInfo(path);
        return CheckGameVersion(new Version(info.FileMajorPart, info.FileMinorPart, info.FileBuildPart, info.FilePrivatePart));
    }

    internal static string? CheckGameVersion(Version version)
    {
        // 有些 1051 补丁会移除版本资源。版本信息只用于提醒，不作为游戏布局的保证。
        if (version == new Version(0, 0, 0, 0) || version == new Version(1, 0, 0, 1051)) return null;
        return $"游戏版本为 {version}，加载器针对 1.0.0.1051 制作，其他版本可能在启动或游玩时崩溃。";
    }

    internal GameLaunch(string gameDirectory, bool largeAddress)
    {
        if (!largeAddress) return;

        CopyId = Guid.NewGuid().ToString("N");
        copy = Path.Combine(gameDirectory, Prefix + CopyId + ".exe");
        if (copy.Length >= 260) throw new IOException("游戏目录过长，无法在此目录创建大内存副本。");
        using var source = File.OpenRead(Path.Combine(gameDirectory, ModCatalog.GameExeName));
        using var pe = new PEReader(source, PEStreamOptions.LeaveOpen);
        var headers = pe.PEHeaders;
        ValidateGameImage(headers);

        // IMAGE_FILE_HEADER.Characteristics 是 COFF 文件头最后一个 WORD，只改 LAA 位。
        long offset = headers.CoffHeaderStartOffset + 18L;
        source.Position = offset;
        int flags = source.ReadByte();
        if (flags < 0) throw new BadImageFormatException("游戏 EXE 的文件头不完整。");
        bool created = false;
        try
        {
            using (var output = new FileStream(copy, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                created = true;
                source.Position = 0;
                source.CopyTo(output);
                output.Position = offset;
                output.WriteByte((byte)(flags | (int)Characteristics.LargeAddressAware));
            }
            guard = File.OpenRead(copy);
        }
        catch
        {
            if (created) TryDelete(copy);
            throw;
        }
    }

    private static bool TryDelete(string path)
    {
        try { File.Delete(path); return true; }
        catch (IOException) { return false; }
        catch (UnauthorizedAccessException) { return false; }
    }

    // 仅传递随机标识。加载器在自己的游戏目录内复制已验证的辅助组件。
    internal bool PrepareMemoryGroup(string gameDirectory)
    {
        if (disposed != 0) return false;
        if (GroupDirectory != null) return true;
        string id = Guid.NewGuid().ToString("N");
        string folder = Path.Combine(gameDirectory, "Fudimo_Memory64-" + id);
        if (Path.Combine(folder, ProcessName + ".exe").Length >= 260) return false;
        try
        {
            if (Directory.Exists(folder)) return false;
            Directory.CreateDirectory(folder);
            GroupDirectory = folder;
            GroupId = id;
            return true;
        }
        catch (IOException) { return false; }
        catch (UnauthorizedAccessException) { return false; }
    }

    private bool TryClean()
    {
        bool cleaned = copy == null || TryDelete(copy);
        if (GroupDirectory == null) return cleaned;
        try
        {
            if (!Directory.Exists(GroupDirectory)) return cleaned;
            if ((File.GetAttributes(GroupDirectory) & FileAttributes.ReparsePoint) != 0) return false;
            if (!TryDelete(Path.Combine(GroupDirectory, ProcessName + ".exe"))) return false;
            Directory.Delete(GroupDirectory, false);
            return cleaned;
        }
        catch (IOException) { return false; }
        catch (UnauthorizedAccessException) { return false; }
    }

    public void Dispose()
    {
        if (Interlocked.Exchange(ref disposed, 1) != 0) return;
        if (copy == null && GroupDirectory == null) return;

        // 启动器可能在游戏创建助手前关闭。等本局 PID 退出再删除专属目录。
        Process? running = null;
        if (ProcessId is int pid)
        {
            try
            {
                running = Process.GetProcessById(pid);
                if (!running.HasExited && string.Equals(running.ProcessName, ProcessName, StringComparison.OrdinalIgnoreCase))
                {
                    _ = running.Handle;
                    new Thread(() =>
                    {
                        try { running.WaitForExit(); }
                        catch (Exception e) when (e is InvalidOperationException or System.ComponentModel.Win32Exception) { }
                        finally { running.Dispose(); ReleaseFiles(); }
                    }) { Name = "Fudimo-Game-Cleanup" }.Start();
                    return;
                }
            }
            catch (Exception e) when (e is ArgumentException or InvalidOperationException or System.ComponentModel.Win32Exception) { }
            running?.Dispose();
        }
        ReleaseFiles();
    }

    private void ReleaseFiles()
    {
        guard?.Dispose();
        if (TryClean()) return;
        // 内存进程收到游戏退出信号后可能还需要一点时间释放文件。
        new Thread(() =>
        {
            for (int i = 0; i < 20 && !TryClean(); i++) Thread.Sleep(150);
        }) { Name = "Fudimo-File-Cleanup" }.Start();
    }
}
