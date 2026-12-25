using Fudimo_PVZModLoader_Launcher;
using System.Text;

if (args.Length != 2) throw new ArgumentException("需要 Probe.dll 和 ModTemplete.dll 的路径。");
var root = Directory.CreateDirectory(Path.Combine(AppContext.BaseDirectory, "Fudimo-Launcher-" + Guid.NewGuid().ToString("N")));
var catalog = new ModCatalog();
var mods = Path.Combine(root.FullName, "mods");
var cp = CodePagesEncodingProvider.Instance.GetEncoding(936)!;

static void Check(bool condition, string name)
{
    if (!condition) throw new InvalidOperationException(name);
}

string Add(string name, string dll, string? text)
{
    var path = Directory.CreateDirectory(Path.Combine(mods, name)).FullName;
    File.Copy(dll, Path.Combine(path, name + ".dll"));
    var manifest = Path.Combine(path, "FudimoMod.ini");
    if (text != null) File.WriteAllText(manifest, text);
    return manifest;
}

try
{
    Check(IntPtr.Size == 4, "x86");
    const string marker = "FUDIMO_TEST_MOD_EXECUTED";
    var cwd = Environment.CurrentDirectory;
    Environment.SetEnvironmentVariable(marker, null);
    Add("Broken", args[0], null);
    Add("Legacy", args[1], null);
    Add("基础", args[0], "ModId=Core\nModName=核心组件\nModAuthor=Tester\nModVersion=1.10\n");
    var child = Add("Child", args[0], "ModId=Child\nModName=扩展\nModVersion=1.2\nDependModId=Core\n");
    var disabled = Path.Combine(root.FullName, "Fudimo_PVZModLoader_DisableMods.txt");
    File.WriteAllText(disabled, "broken\r\nMissing\r\n", new UTF8Encoding(true));
    await catalog.ScanAsync(root.FullName);
    Check(catalog.Count == 4 && catalog.EnabledCount == 3, "启用状态");
    Check(catalog.Visible("Legacy", false).Single().ModId == "ExampleMod", "静态读取旧版导出");
    Check(catalog.Visible("Broken", true).Single().LoadFailed, "拒绝执行动态导出");
    Check(catalog.Visible("tester", false).Single().DisplayName == "核心组件", "作者搜索");
    Check(catalog.Visible("Core", false).Count == 2, "ID 和依赖搜索");
    Check(catalog.CollectLaunchProblems().Count == 0, "已禁用异常不阻止启动");
    catalog.SortBy(2);
    var sorted = catalog.Visible("", false).Select(x => x.ModVersion).ToList();
    Check(sorted.IndexOf("1.10") > sorted.IndexOf("1.2"), "版本排序");
    foreach (int i in Enumerable.Range(0, 7))
    {
        catalog.SortBy(i);
        var first = catalog.Visible("", false);
        catalog.SortBy(i);
        Check(first.SequenceEqual(catalog.Visible("", false).AsEnumerable().Reverse()), "排序方向");
    }
    catalog.SaveDisabled(false, catalog.Visible("Tester", false).Single());
    Check(catalog.Visible("Child", true).Single().Label == "依赖被禁用", "禁用依赖");
    Check(File.ReadAllBytes(disabled).SequenceEqual(cp.GetBytes("Broken\r\nMissing\r\n基础\r\n")), "禁用清单编码及保留条目");
    catalog.SaveDisabled(true);
    Check(catalog.EnabledCount == 4 && File.ReadAllText(disabled) == "Missing\r\n", "全部启用");
    catalog.SaveDisabled(false);
    Check(catalog.EnabledCount == 0, "全部禁用");
    File.WriteAllText(disabled, "external\r\n");
    try { catalog.SaveDisabled(true); throw new Exception("覆盖了外部修改"); }
    catch (IOException) { Check(catalog.EnabledCount == 0, "保存失败回滚"); }
    File.WriteAllText(child, "ModId=Child\nDependModId=core\n");
    await catalog.ScanAsync(root.FullName);
    Check(catalog.Visible("Child", true).Single().Label == "缺少依赖", "依赖 ID 大小写");
    File.WriteAllText(child, "ModId=Child\nDependModId=Core>=2\n");
    await catalog.ScanAsync(root.FullName);
    Check(catalog.Visible("Child", true).Single().Issues.Any(i => i.Kind == ModCatalog.IssueKind.VersionMismatch), "版本约束");
    File.WriteAllText(child, "ModId=Core\nModVersion=2\n");
    await catalog.ScanAsync(root.FullName);
    Check(catalog.Visible("Child", true).Single().HasDuplicateId, "ID 冲突");
    File.WriteAllText(child, "ModId=Child\nDependModId=Child\n");
    await catalog.ScanAsync(root.FullName);
    Check(catalog.Visible("Child", true).Single().Label == "循环依赖", "依赖循环");
    File.WriteAllText(catalog.LogFilePath, new string('A', 150000) + "\n日志末行", cp);
    Check(catalog.ReadLog(out var caption).EndsWith("日志末行") && caption.Contains("KB"), "日志截断及解码");
    Check(!catalog.ValidateLaunchEnvironment(out var reason) && reason.Contains("PlantsVsZombies.exe"), "启动前检查");
    Check(Environment.GetEnvironmentVariable(marker) == null, "扫描执行了 Mod DLL");

    // 同一份模板在有清单和无清单两种情况下，六个导出字段应保持一致。
    var generated = Add("Generated", args[1], null);
    File.Copy(Path.Combine(Path.GetDirectoryName(args[1])!, ModMetadata.ManifestName), generated);
    var enabled = Add("EnabledProbe", args[0], null);
    Add("InvalidManifest", args[0], "ModId=Invalid\nDependModCount=1\n");
    var truncated = Directory.CreateDirectory(Path.Combine(mods, "Truncated")).FullName;
    File.WriteAllBytes(Path.Combine(truncated, "Truncated.dll"), [77, 90]);
    File.WriteAllText(disabled, "Broken\r\n");
    await catalog.ScanAsync(root.FullName);
    var byFolder = catalog.Visible("", false).ToDictionary(mod => mod.FolderName);
    var legacy = byFolder["Legacy"];
    var current = byFolder["Generated"];
    Check(!legacy.LoadFailed && !current.LoadFailed &&
          current.ModId == legacy.ModId && current.ModName == legacy.ModName &&
          current.ModDescription == legacy.ModDescription && current.ModAuthor == legacy.ModAuthor &&
          current.ModVersion == legacy.ModVersion && current.Dependencies.Count == legacy.Dependencies.Count,
          "生成的清单与常量导出不一致");
    Check(byFolder["EnabledProbe"].Enabled && !byFolder["Broken"].Enabled, "探针启用状态");
    foreach (var name in new[] { "EnabledProbe", "Broken", "InvalidManifest", "Truncated" })
        Check(byFolder[name].LoadFailed, $"异常文件未被识别 {name}");
    Check(Environment.GetEnvironmentVariable(marker) == null, "初次扫描执行了探针");

    File.WriteAllText(enabled, "ModId=Probe\nModName=清单\nModDescription=A=B\\nC\\\\D\n" +
        "DependModCount=2\nDependModId=ExampleMod>=1.0\nDependModId=Other\n", Encoding.UTF8);
    await catalog.ScanAsync(root.FullName);
    var probe = catalog.Visible("", false).Single(mod => mod.FolderName == "EnabledProbe");
    Check(!probe.LoadFailed && probe.ModName == "清单" &&
          probe.ModDescription == "A=B" + Environment.NewLine + "C\\D", "刷新或清单转义失败");
    Check(probe.Dependencies.Count == 2 && probe.Dependencies[0].ModId == "ExampleMod" &&
          probe.Dependencies[0].Operator == ">=" && probe.Dependencies[0].Version == "1.0", "依赖格式");
    Check(Environment.GetEnvironmentVariable(marker) == null && Environment.CurrentDirectory == cwd,
          "刷新执行了探针或更改了工作目录");
    using (File.Open(probe.DllPath, FileMode.Open, FileAccess.ReadWrite, FileShare.None)) { }
    Console.WriteLine("PASS Launcher x86: metadata, search, sort, dependencies, edits, log, preflight");
}
finally { root.Delete(true); }
