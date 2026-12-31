using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
using Avalonia.Controls;
using Avalonia.Threading;
using static Fudimo_PVZModLoader_Launcher.ModCatalog;

namespace Fudimo_PVZModLoader_Launcher;

public partial class MainWindow
{
    private readonly DispatcherTimer monitor = new() { Interval = TimeSpan.FromMilliseconds(500) };
    private readonly Stopwatch clock = new();
    private HashSet<int> existing = [];
    private GameLaunch? activeLaunch;
    private int? gamePid;
    private bool minimized;
    private WindowState previousState;

    [LibraryImport("kernel32.dll", SetLastError = true)]
    private static partial SafeProcessHandle OpenProcess(uint access, int inherit, int pid);

    [LibraryImport("kernel32.dll", SetLastError = true)]
    private static partial int IsWow64Process(SafeProcessHandle process, out int wow64);

    private static bool IsGameProcess(Process process)
    {
        try
        {
            if (!GameLaunch.IsGame(process.ProcessName)) return false;
            // 助手与游戏同名时，仅让真正的 32 位游戏参与重复启动提示。
            if (!Environment.Is64BitOperatingSystem) return true;
            const uint QueryLimitedInformation = 0x1000;
            using var handle = OpenProcess(QueryLimitedInformation, 0, process.Id);
            return handle.IsInvalid || IsWow64Process(handle, out int wow64) == 0 || wow64 != 0;
        }
        catch (Exception e) when (e is InvalidOperationException or System.ComponentModel.Win32Exception) { return false; }
    }

    private static HashSet<int> GameProcesses()
    {
        var processes = Process.GetProcesses();
        try { return processes.Where(IsGameProcess).Select(p => p.Id).ToHashSet(); }
        finally { foreach (var process in processes) process.Dispose(); }
    }

    private static HashSet<int> GameProcessesFor(string name)
    {
        var processes = Process.GetProcessesByName(name);
        try { return processes.Select(p => p.Id).ToHashSet(); }
        finally { foreach (var process in processes) process.Dispose(); }
    }

    private void LaunchGame()
    {
        if (Busy || PendingPath) return;
        if (!catalog.ValidateLaunchEnvironment(out var reason)) { Alert(reason); return; }
        try
        {
            string? versionWarning = GameLaunch.CheckGameExecutable(catalog.GameDirectory);
            if (versionWarning != null && !Confirm("游戏版本检查", versionWarning + "\n仍然启动吗？")) return;
            try { catalog.SaveDisabled(); }
            catch (Exception e)
            {
                if (!Confirm("禁用清单", e.Message + "\n游戏可能使用不同的启用状态，仍然启动吗？")) return;
            }
            var problems = catalog.CollectLaunchProblems();
            if (problems.Count > 0)
            {
                var text = string.Join("\n", problems.Take(MaxDependencyProblemsShown));
                if (problems.Count > MaxDependencyProblemsShown) text += $"\n……共 {problems.Count} 项";
                if (!Confirm("模组检查", text + "\n\n游戏将执行已启用的模组。请只启用可信来源的模组，仍然启动吗？")) return;
            }
            existing = GameProcesses();
            if (existing.Count != 0 && !Confirm("游戏已在运行", $"检测到游戏进程 PID {existing.First()}，仍要启动新实例吗？")) return;
            SavePreferences();
            gamePid = null;
            minimized = false;
            clock.Restart();
            UpdateButtons();
            Status.Text = "正在启动游戏";
            LaunchText.Text = "启动中…";
            activeLaunch = catalog.StartGame(LargeAddress.IsChecked == true, Memory64.IsChecked == true, GroupMemory64.IsChecked == true);
            gamePid = activeLaunch.ProcessId;
            if (gamePid.HasValue) Notify($"游戏进程   PID {gamePid}");
            monitor.Start();
            CheckGame();
        }
        catch (Exception e) { FinishGame("启动失败"); Alert(e.Message); }
    }

    private void CheckGame()
    {
        try
        {
            var now = gamePid.HasValue && activeLaunch != null
                ? GameProcessesFor(activeLaunch.ProcessName) : GameProcesses();
            var time = clock.Elapsed;
            if (!gamePid.HasValue)
            {
                // 已有的游戏进程不能用来判断新实例的启动与退出。
                gamePid = now.Except(existing).Select(pid => (int?)pid).FirstOrDefault();
                if (!gamePid.HasValue)
                {
                    if (time.TotalSeconds > GameStartTimeoutSeconds)
                    {
                        FinishGame("未检测到新游戏进程");
                        Alert("游戏可能启动失败或已退出，请查看加载器日志。");
                    }
                    return;
                }
                Notify($"游戏进程   PID {gamePid}");
            }
            if (!now.Contains(gamePid.Value)) { FinishGame("游戏已退出"); return; }
            Status.Text = "游戏运行中";
            LaunchText.Text = $"{(int)time.TotalHours:00}:{time.Minutes:00}:{time.Seconds:00}";
            if (!minimized && Minimize.IsChecked == true && time.TotalSeconds >= 1.5 &&
                WindowState != WindowState.Minimized)
            {
                previousState = WindowState;
                minimized = true;
                WindowState = WindowState.Minimized;
            }
        }
        catch (Exception e) { FinishGame("进程监视已停止"); Alert(e.Message); }
    }

    private void FinishGame(string status)
    {
        monitor.Stop();
        clock.Stop();
        activeLaunch?.Dispose();
        activeLaunch = null;
        LaunchText.Text = "启动游戏";
        if (minimized && WindowState == WindowState.Minimized)
        {
            WindowState = previousState;
            Activate();
        }
        minimized = false;
        UpdateButtons();
        Notify(gamePid.HasValue ? $"{status}    运行时长 {clock.Elapsed:hh\\:mm\\:ss}" : status);
        ReadLog();
    }
}
