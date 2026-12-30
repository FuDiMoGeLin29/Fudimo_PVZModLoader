using System;
using System.ComponentModel;
using System.IO;
using System.IO.Compression;
using System.Runtime.InteropServices;
using System.Security.Cryptography;

namespace Fudimo_PVZModLoader_Launcher;

internal static partial class LauncherNative
{
    [LibraryImport("user32.dll", EntryPoint = "MessageBoxW", StringMarshalling = StringMarshalling.Utf16)]
    internal static partial int MessageBox(nint owner, string message, string title, uint type);

    [LibraryImport("user32.dll", EntryPoint = "SystemParametersInfoW")]
    private static partial int SystemParametersInfo(uint action, uint parameter, out int value, uint flags);

    internal static bool AnimationsEnabled()
    {
        const uint SpiGetClientAreaAnimation = 0x1042;
        return !OperatingSystem.IsWindows() || SystemParametersInfo(SpiGetClientAreaAnimation, 0, out int enabled, 0) == 0
            || enabled != 0;
    }

    [LibraryImport("kernel32.dll", EntryPoint = "LoadLibraryExW", SetLastError = true,
        StringMarshalling = StringMarshalling.Utf16)]
    private static partial nint LoadLibraryEx(string path, nint file, uint flags);

    // 先于 Avalonia 初始化。只加载发布时嵌入的三个界面库，不扫描目录中的其他 DLL。
    internal static void Load()
    {
        var local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        if (string.IsNullOrEmpty(local)) throw new IOException("无法定位当前用户的本地应用数据目录。");
        string root = Path.Combine(local, "Fudimo_PVZModLoader_Launcher", "native", "win-x86");

        using var stream = typeof(LauncherNative).Assembly.GetManifestResourceStream("Fudimo.LauncherNative.zip")
            ?? throw new InvalidDataException("启动器缺少内置原生库，请重新发布。");
        using var archive = new ZipArchive(stream, ZipArchiveMode.Read);
        foreach (var name in new[] { "av_libglesv2", "libHarfBuzzSharp", "libSkiaSharp" })
        {
            var entry = archive.GetEntry(name + ".dll") ?? throw new InvalidDataException(name + ".dll 缺失。");
            var digest = archive.GetEntry(name + ".sha256") ?? throw new InvalidDataException(name + " 缺少校验值。");
            using var reader = new StreamReader(digest.Open());
            var hash = Convert.FromHexString(reader.ReadToEnd().Trim());
            if (hash.Length != SHA256.HashSizeInBytes) throw new InvalidDataException(name + " 校验值无效。");

            // 不同版本可以同时运行。升级后只需重新释放发生变化的库。
            string directory = Path.Combine(root, Convert.ToHexString(hash));
            string path = Path.Combine(directory, name + ".dll");
            if (TryLoad(path, entry.Length, hash)) continue;
            Directory.CreateDirectory(directory);
            Extract(entry, path, hash);
        }
    }

    private static void Extract(ZipArchiveEntry entry, string path, byte[] hash)
    {
        string temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        try
        {
            using (var output = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            using (var input = entry.Open())
                input.CopyTo(output);

            // 同时启动多个实例时，其他实例可能已完成替换并占用 DLL。
            try { File.Move(temp, path, true); }
            catch (Exception e) when (e is IOException or UnauthorizedAccessException)
            {
                if (TryLoad(path, entry.Length, hash)) return;
                throw;
            }

            if (!TryLoad(path, entry.Length, hash)) throw new InvalidDataException("原生库校验失败 " + path);
        }
        finally { File.Delete(temp); }
    }

    private static bool TryLoad(string path, long size, byte[] hash)
    {
        if (!File.Exists(path)) return false;
        // 保持只读共享句柄直到载入完成，禁止在校验和载入之间替换文件。
        using var file = File.Open(path, FileMode.Open, FileAccess.Read, FileShare.Read);
        if (file.Length != size || !SHA256.HashData(file).AsSpan().SequenceEqual(hash)) return false;

        // 这三个库仅依赖 Windows 系统组件。加载引用保留至进程退出。
        const uint LoadLibrarySearchSystem32 = 0x800;
        if (LoadLibraryEx(path, 0, LoadLibrarySearchSystem32) == 0)
        {
            var error = new Win32Exception(Marshal.GetLastPInvokeError());
            throw new IOException($"无法加载 {path}\n{error.Message} ({error.NativeErrorCode})", error);
        }
        return true;
    }
}
