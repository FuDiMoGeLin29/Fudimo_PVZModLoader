using Fudimo_PVZModLoader_Launcher;
using System.Text;
using System.Reflection.PortableExecutable;

if (args.Length is < 2 or > 3) throw new ArgumentException("需要 Probe.dll、ModTemplete.dll 和可选的加载器路径。");
// 助手分组需要短路径。避免测试输出目录的深度触发 260 字符回退。
var root = Directory.CreateTempSubdirectory("Fudimo-Launcher-");
var catalog = new ModCatalog(Path.Combine(root.FullName, "catalog.ini"));
const int currentApi = 9;
var mods = Path.Combine(root.FullName, "mods");
var cp = CodePagesEncodingProvider.Instance.GetEncoding(936)!;

static void Check(bool condition, string name)
{
    if (!condition) throw new InvalidOperationException(name);
}

static void CheckMemoryOptions(string directory, string probe)
{
    string settings = Path.Combine(directory, "test-settings.ini");
    File.WriteAllText(settings, "Keep=123\r\nMinimizeAfterLaunch=1\r\n");
    var options = new ModCatalog(settings);
    Check(options.Setting("LargeAddressAware") == "" && options.Setting("Memory64") == "", "旧配置的内存选项默认关闭");
    foreach (var (large, shared) in new[] { (false, false), (true, false), (false, true), (true, true) })
    {
        options.SaveSettings(false, 1230, 780, 650, large, shared, !large);
        options = new ModCatalog(settings);
        Check(options.Setting("Keep") == "123" && options.Setting("LargeAddressAware") == (large ? "1" : "0") &&
            options.Setting("Memory64") == (shared ? "1" : "0") &&
            options.Setting("GroupMemory64") == (large ? "0" : "1"), "内存与分组选项应分别保存");
    }

    // 只对测试目录中的 PE 样本操作，不执行样本。
    string source = Path.Combine(directory, ModCatalog.GameExeName);
    string Copy(GameLaunch launch) => Path.Combine(directory, launch.ProcessName + ".exe");
    using (var normal = new GameLaunch(directory, false))
        Check(normal.CopyId == null && Copy(normal) == source && !File.Exists(source), "关闭大内存时不创建副本");
    File.Copy(probe, source);
    try { GameLaunch.CheckGameExecutable(directory); throw new Exception("普通启动把 DLL 当成游戏"); }
    catch (BadImageFormatException) { }
    Check(GameLaunch.CheckGameVersion(new Version(1, 0, 0, 1051)) == null &&
        GameLaunch.CheckGameVersion(new Version(0, 0, 0, 0)) == null &&
        GameLaunch.CheckGameVersion(new Version(1, 2, 0, 1073))?.Contains("1.0.0.1051") == true, "游戏版本兼容提醒");
    try { using var _ = new GameLaunch(directory, true); throw new Exception("把 DLL 当成游戏"); }
    catch (BadImageFormatException) { }
    Check(Directory.GetFiles(directory, "*.exe").Length == 1, "错误 PE 不应残留副本");
    try { GameLaunch.ValidateMemory64(source, Path.Combine(directory, "missing.exe")); throw new Exception("未检查缺失组件"); }
    catch (FileNotFoundException) { }
    try { GameLaunch.ValidateMemory64(source, probe); throw new Exception("未检查辅助程序架构"); }
    catch (BadImageFormatException) { }

    byte[] original = File.ReadAllBytes(probe);
    int flags;
    using (var pe = new PEReader(new MemoryStream(original))) flags = pe.PEHeaders.CoffHeaderStartOffset + 18;
    original[flags + 1] &= 0xdf; // clear IMAGE_FILE_DLL in fixture
    original[flags] = (byte)((original[flags] | 2) & ~0x20);
    File.WriteAllBytes(source, original);
    GameLaunch.CheckGameExecutable(directory);
    Check(File.ReadAllBytes(source).SequenceEqual(original), "普通启动检查不能改动游戏文件");
    var expected = (byte[])original.Clone();
    expected[flags] |= 0x20;
    using (var first = new GameLaunch(directory, true))
    using (var second = new GameLaunch(directory, true))
    {
        Check(first.CopyId != second.CopyId && GameLaunch.IsGame(first.ProcessName) &&
            !GameLaunch.IsGame(first.ProcessName + "-other") && GameLaunch.IsGame(ModCatalog.GameProcessName), "监视本次启动的进程");
        Check(File.ReadAllBytes(Copy(first)).SequenceEqual(expected) &&
            File.ReadAllBytes(source).SequenceEqual(original), "仅修改副本的 LAA 位");
        first.Dispose();
        Check(!File.Exists(Copy(first)) && File.Exists(Copy(second)), "副本互不影响");
    }
    // 普通模式和大内存模式可能同时启动。辅助副本只能清理本局目录内的准确文件名。
    foreach (bool large in new[] { false, true })
    {
        using var first = new GameLaunch(directory, large);
        using var second = new GameLaunch(directory, large);
        Check(first.PrepareMemoryGroup(directory) && second.PrepareMemoryGroup(directory), "准备助手分组目录");
        string folder = first.GroupDirectory!;
        string other = second.GroupDirectory!;
        Check(folder != other && first.GroupId?.Length == 32 && Path.GetFileName(folder) ==
            "Fudimo_Memory64-" + first.GroupId && first.PrepareMemoryGroup(directory) && first.GroupDirectory == folder, "分组目录独立且稳定");
        string helper = Path.Combine(folder, first.ProcessName + ".exe");
        File.Copy(probe, helper);
        first.Dispose();
        first.Dispose();
        Check(!Directory.Exists(folder) && Directory.Exists(other) && File.Exists(Copy(second)) &&
            File.ReadAllBytes(source).SequenceEqual(original), "清理本局助手时保留游戏和其他实例");
        second.Dispose();
        Check(!Directory.Exists(other), "启动失败时清理未使用的助手目录");
    }
    using (var delayed = new GameLaunch(directory, false))
    {
        Check(!delayed.PrepareMemoryGroup(Path.Combine(directory, new string('a', 260))) && delayed.GroupId == null,
            "路径太长时仅回退合组功能");
    }
    File.WriteAllBytes(source, expected);
    using (var already = new GameLaunch(directory, true))
        Check(File.ReadAllBytes(Copy(already)).SequenceEqual(expected), "重复启用不得改写其他字段");
    Check(Directory.GetFiles(directory, "*.exe").Length == 1 && File.ReadAllBytes(source).SequenceEqual(expected),
        "原 EXE 保留，临时文件均已释放");
    File.Delete(source);
    Console.WriteLine("PASS Launcher x86: memory settings, PE validation, temporary EXE flags, cleanup and concurrent launches");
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
    var loader = Path.Combine(root.FullName, "Fudimo_PVZModLoader.dll");
    var source = args.Length == 3 ? args[2] : Path.Combine(Path.GetDirectoryName(args[1])!, Path.GetFileName(loader));
    File.Copy(source, loader);
    CheckMemoryOptions(root.FullName, args[0]);
    var cwd = Environment.CurrentDirectory;
    Environment.SetEnvironmentVariable(marker, null);
    Add("Broken", args[0], null);
    Add("Legacy", args[1], null);
    Add("基础", args[0], "ModId=Core\nModName=核心组件\nModAuthor=Tester\nModVersion=1.10\n");
    var child = Add("Child", args[0], "ModId=Child\nModName=扩展\nModVersion=1.2\nDependModId=Core\n");
    var disabled = Path.Combine(root.FullName, "Fudimo_PVZModLoader_DisableMods.txt");
    foreach (var encoding in new Encoding[] { Encoding.Unicode, Encoding.BigEndianUnicode, Encoding.UTF32,
        new UTF32Encoding(true, true), new UTF8Encoding(true) })
    {
        File.WriteAllText(disabled, "broken\r\u3000基础\rMissing\r", encoding);
        await catalog.ScanAsync(root.FullName);
        Check(catalog.EnabledCount == 2, "禁用清单 BOM、回车分隔、全角空格");
    }
    foreach (var invalid in new byte[][] { [0xFF, 0xFE, 65], [65, 0, 66], [0xEF, 0xBB, 0xBF, 0xE2] })
    {
        File.WriteAllBytes(disabled, invalid);
        try { await catalog.ScanAsync(root.FullName); throw new Exception("错误接受了损坏的清单"); }
        catch (InvalidDataException) { Check(catalog.EnabledCount == 2, "清单解码失败应保留上次扫描结果"); }
    }
    File.WriteAllText(disabled, "missing\U0001F33B\rBroken\r", Encoding.Unicode);
    await catalog.ScanAsync(root.FullName);
    catalog.SaveDisabled(true);
    await catalog.ScanAsync(root.FullName);
    Check(catalog.EnabledCount == 4 && File.ReadAllText(disabled) == "missing\U0001F33B\r\n", "系统代码页以外的禁用项无损保存");
    Console.WriteLine("PASS Launcher x86: disabled list BOMs, CR, Unicode, invalid input and rollback");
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
    var core = catalog.Visible("Tester", false).Single();
    var dependent = catalog.Visible("Child", false).Single();
    var coreChanges = new List<string>();
    var childChanges = new List<string>();
    int unrelated = 0;
    core.PropertyChanged += (_, e) => coreChanges.Add(e.PropertyName!);
    dependent.PropertyChanged += (_, e) => childChanges.Add(e.PropertyName!);
    catalog.Visible("Legacy", false).Single().PropertyChanged += (_, _) => ++unrelated;
    catalog.SaveDisabled(false, core);
    Check(coreChanges.Order().SequenceEqual(new[] { "Hint", "IsEnabled", "Label", "Off" }) &&
          childChanges.Order().SequenceEqual(new[] { "Hint", "Label", "Warning" }) && unrelated == 0,
        "仅通知被修改的模组和受影响的依赖项");
    Check(catalog.Visible("Child", true).Single().Label == "依赖被禁用", "禁用依赖");
    Check(File.ReadAllBytes(disabled).SequenceEqual(cp.GetBytes("Broken\r\nMissing\r\n基础\r\n")), "禁用清单编码及保留条目");
    catalog.SaveDisabled(true);
    Check(catalog.EnabledCount == 4 && File.ReadAllText(disabled) == "Missing\r\n", "全部启用");
    catalog.SaveDisabled(false);
    Check(catalog.EnabledCount == 0, "全部禁用");
    coreChanges.Clear();
    childChanges.Clear();
    unrelated = 0;
    File.WriteAllText(disabled, "external\r\n");
    try { catalog.SaveDisabled(true); throw new Exception("覆盖了外部修改"); }
    catch (IOException) { Check(catalog.EnabledCount == 0, "保存失败回滚"); }
    Check(coreChanges.Count == 0 && childChanges.Count == 0 && unrelated == 0, "保存冲突不会发送错误的状态变更通知");
    File.WriteAllText(child, "ModId=Child\nDependModId=core\n");
    await catalog.ScanAsync(root.FullName);
    Check(catalog.Visible("Child", true).Single().Label == "缺少依赖", "依赖 ID 大小写");
    File.WriteAllText(child, "ModId=Child\nDependModId=Core>=2\n");
    await catalog.ScanAsync(root.FullName);
    Check(catalog.Visible("Child", true).Single().Issues.Any(i => i.Kind == ModCatalog.IssueKind.VersionMismatch), "版本约束");
    foreach (var (rule, status) in new[] {
        ("Core[1.2,2)", "正常"), ("Core[1.10,1.10.0]", "正常"), ("Core(,1.10)", "版本不符"),
        ("Core[1,1.10)", "版本不符"), ("?Missing[1,2)", "正常"), ("?Core[3,1]", "依赖无效"),
        ("!Core[1,2)", "模组互斥"), ("!Core>2", "正常"), ("AFTER:Missing", "正常"),
        ("BEFORE:Core[1,2)\nDependModId=AFTER:Core", "循环依赖"), ("BEFORE:Core[2,3)\nDependModId=Core", "正常") })
    {
        File.WriteAllText(child, $"ModId=Child\nDependModId={rule}\n");
        await catalog.ScanAsync(root.FullName);
        Check(catalog.Visible("", false).Single(m => m.ModId == "Child").Label == status, rule);
    }
    File.WriteAllText(child, "ModId=Child\nModVersion=1.0\nUpdateUrl=https://example.org/mod.json\nDependModId=Core[1,2)\n");
    catalog.SaveDisabled(false);
    await catalog.ScanAsync(root.FullName);
    var set = catalog.Visible("", false).Where(m => m.ModId is "Child" or "Core").ToHashSet();
    catalog.ApplyPack(set);
    var bytes9 = catalog.ExportPack();
    var item9 = set.Single(m => m.ModId == "Child");
    Check(ModCatalog.UpdateAddress(item9).Host == "example.org" &&
        ModCatalog.DescribeUpdate(item9, """{"ModId":"Child","ModVersion":"2.0","ChangeLog":"新版"}"""u8.ToArray()).Contains("新版"),
        "离线更新清单");
    catalog.SaveDisabled(false);
    var proposal = catalog.PreviewPack(bytes9);
    Check(catalog.EnabledCount == 0 && proposal.SetEquals(set), "整合包预览不能改变启用状态");
    catalog.ApplyPack(proposal);
    Check(catalog.EnabledCount == 2, "切换整合包");
    try { catalog.PreviewPack(Encoding.UTF8.GetBytes(Encoding.UTF8.GetString(bytes9).Replace("1.10", "2.99"))); throw new Exception("整合包缺失版本未拦截"); }
    catch (InvalidDataException) { Check(catalog.EnabledCount == 2, "导入失败保留清单"); }
    foreach (var invalid in new[] {
                """{"FudimoPack":1,"Mods":[],"Mods":[]}""",
                """{"FudimoPack":1,"Mods":[{"ModId":"Child","ModVersion":"1.0","DataOnly":false}]}""",
                """{"FudimoPack":1,"Mods":[{"ModId":"Core","ModVersion":"1.10","DataOnly":false,"DataPriority":18}]}""",
                """{"FudimoPack":1,"Mods":[{"ModId":"Core","ModVersion":"1.10","DataOnly":false,"ResourcePriority":2147483649}]}"""
            })
            {
                try { catalog.PreviewPack(Encoding.UTF8.GetBytes(invalid)); throw new Exception("整合包清单校验失败"); }
                catch (InvalidDataException) { Check(catalog.EnabledCount == 2, "预览失败保留启用状态"); }
            }
            Check(catalog.PreviewPack(Encoding.UTF8.GetPreamble().Concat(bytes9).ToArray()).SetEquals(set), "清单支持 UTF-8 BOM");
            File.AppendAllText(child, "DataPriority=-12\n");
            try { catalog.ApplyPack(proposal); throw new Exception("应用时未复核优先级"); }
            catch (IOException) { Check(catalog.EnabledCount == 2, "二次确认期间清单变更不应覆盖用户选择"); }
            Console.WriteLine("PASS Launcher API 9: ordering, conflicts, ranges, offline updates, priorities and mod pack selection");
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

    // 同一份模板在有清单和无清单两种情况下，基础信息和可选图片都应保持一致。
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
    Check(current.ModIcon == "images/fudimo_mod_icon.png" && current.ModCover == "images/fudimo_mod_cover.png" &&
          current.ModIcon == legacy.ModIcon && current.ModCover == legacy.ModCover, "静态图片导出与生成清单不一致");
    var originalManifest = File.ReadAllBytes(generated);
    File.WriteAllText(generated, @"ModIcon=images\new.png");
    var partial = ModMetadata.Read(current.DllPath, cp);
    Check(partial.Id == legacy.ModId && partial.Icon == @"images\new.png" && partial.Cover == legacy.ModCover,
        "仅补图标时保留 DLL 的封面和身份");
    File.WriteAllText(generated, "ModId=ExampleMod\nModCover=\n");
    partial = ModMetadata.Read(current.DllPath, cp);
    Check(partial.Cover == "" && partial.Icon == legacy.ModIcon, "显式清空封面与未填写字段的差异");
    File.WriteAllText(generated, "DependModCount=1\nDependModId=AFTER:Core\nResourcePriority=15\n");
            partial = ModMetadata.Read(current.DllPath, cp);
            Check(partial.Id == "ExampleMod" && partial.ResourcePriority == 15 &&
                partial.Dependencies.Contains("AFTER:Core") && partial.Dependencies.Any(d => d.StartsWith("pvz:ModAPI>=")),
                "补充清单应合并 DLL 身份和依赖");
            File.WriteAllText(generated, "ModId=ExampleMod\nModName=局部覆盖\nDependModId=!Other[1,2)\n");
            partial = ModMetadata.Read(current.DllPath, cp);
            Check(partial.Dependencies.Contains("!Other[1,2)") && partial.Dependencies.Any(d => d.StartsWith("pvz:ModAPI>=")),
                "完整清单不能删除 DLL 的最低版本要求");
            File.WriteAllBytes(generated, originalManifest);
    if (args.Length == 3)
    {
        var icon = ModMetadata.ReadResource(args[2], 101, 8 * 1024 * 1024);
        Check(icon.AsSpan(0, 8).SequenceEqual(new byte[] { 137, 80, 78, 71, 13, 10, 26, 10 }), "静态读取 RCDATA 图标");
        foreach (var (id, size) in new[] { (101, 8), (65535, 8 * 1024 * 1024) })
        {
            bool invalid = false;
            try { ModMetadata.ReadResource(args[2], (ushort)id, size); }
            catch (InvalidDataException) { invalid = true; }
            Check(invalid, "缺失或超限的资源编号");
        }
    }
    foreach (var template in new[] { current, legacy })
        Check(template.Dependencies.Any(d => d.ModId == "pvz:ModAPI" && d.Operator == ">=" && d.Version == currentApi.ToString()),
              "新版模板的加载器 API 依赖");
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
    Check(probe.ModIcon.Length == 0 && probe.ModCover.Length == 0, "兼容没有图片导出的 DLL");
    Check(probe.Dependencies.Count == 2 && probe.Dependencies[0].ModId == "ExampleMod" &&
          probe.Dependencies[0].Operator == ">=" && probe.Dependencies[0].Version == "1.0", "依赖格式");
    Check(Environment.GetEnvironmentVariable(marker) == null && Environment.CurrentDirectory == cwd,
          "刷新执行了探针或更改了工作目录");
    using (File.Open(probe.DllPath, FileMode.Open, FileAccess.ReadWrite, FileShare.None)) { }
    var pack = Directory.CreateDirectory(Path.Combine(mods, "Sprout")).FullName;
    var manifest = Path.Combine(pack, ModMetadata.PackName);
    File.WriteAllText(manifest, "ModId=Sprout\nModVersion=1\nPackType=Resources\nResourcePriority=21\nDataPriority=-5\n");
    await catalog.ScanAsync(root.FullName);
    var resources = catalog.Visible("资源包", false).Single(m => m.ModId == "Sprout");
    Check(resources.Kind == "资源包" && resources.ResourcePriority == 21 && resources.DataPriority == -5, "资源包与独立优先级");
    catalog.ApplyPack([resources]);
    var exported = catalog.ExportPack();
    var restore = catalog.PreviewPack(exported);
    Check(restore.SetEquals([resources]), "资源包清单往返");
    catalog.SaveDisabled(false);
    catalog.ApplyPack(restore);
    Check(resources.Enabled && catalog.EnabledCount == 1, "资源包清单恢复启用状态");
    try { catalog.PreviewPack(Encoding.UTF8.GetBytes(Encoding.UTF8.GetString(exported).Replace("Resources", "Data"))); throw new Exception("资源包类型未锁定"); }
    catch (InvalidDataException) { }
    File.AppendAllText(manifest, "DependModId=Absent\n");
    await catalog.ScanAsync(root.FullName);
    try { catalog.ExportPack(); throw new Exception("缺少强制依赖仍可导出"); }
    catch (InvalidDataException) { }
    File.WriteAllText(manifest, "ModId=Sprout\nModName=萌芽\nModIcon=i.png\nModCover=images/c.jpg\nDependModCount=3\n" +
        "DependModId=Core>=1.2\nDependModId=?Probe>=8\nDependModId=?Other\n", Encoding.UTF8);
    File.WriteAllText(child, "ModId=Child\nModVersion=2\nDependModId=Core>=1.10.0\n");
    File.WriteAllText(disabled, "Broken\r\n");
    await catalog.ScanAsync(root.FullName);
    ModCatalog.ModInfo Pack() => catalog.Visible("", false).Single(m => m.FolderName == "Sprout");
    Check(Pack().ModIcon == "i.png" && Pack().ModCover == "images/c.jpg", "数据包清单图片字段");
    Check(Pack().IsPack && Pack().DllPath == manifest && Pack().ModName == "萌芽" && !Pack().HasProblem, "纯数据包、版本与可选依赖");
    Check(catalog.Visible("数据包", false).Any(m => m.IsPack), "数据包搜索");
    Check(!catalog.Visible("", false).Single(m => m.FolderName == "Child").HasProblem, "兼容版本约束被误判");
    catalog.SaveDisabled(false, Pack());
    await catalog.ScanAsync(root.FullName);
    Check(!Pack().Enabled, "禁用数据包");
    catalog.SaveDisabled(true, Pack());

    File.Copy(args[0], Path.Combine(pack, "Sprout.dll"));
    File.WriteAllText(Path.Combine(pack, ModMetadata.ManifestName), "ModId=Wrong\n");
    await catalog.ScanAsync(root.FullName);
    Check(Pack().ModId == "Sprout" && Pack().IsPack && !Pack().LoadFailed, "数据包优先级");
    foreach (var text in new[] { "ModId=pvz", "ModId=bad:id", "ModId=a\nModId=b", "ModId=s\nDependModCount=1", new string('a', 65537) })
    {
        File.WriteAllText(manifest, text);
        await catalog.ScanAsync(root.FullName);
        Check(Pack().LoadFailed && Pack().IsPack, "损坏数据包回退至 DLL");
    }
    File.WriteAllText(manifest, "ModId=Sprout\nModVersion=1\nDependModId=Child@2\n");
    File.WriteAllText(child, "ModId=Child\nModVersion=2\nDependModId=Sprout>=1\n");
    await catalog.ScanAsync(root.FullName);
    Check(Pack().Label == "循环依赖", "带版本的依赖循环");
    File.WriteAllText(child, "ModId=Child\nModVersion=2\nDependModId=?Sprout>=1\n");
    await catalog.ScanAsync(root.FullName);
    Check(!Pack().HasProblem, "可选依赖相互引用");
    Check(Environment.GetEnvironmentVariable(marker) == null, "数据包扫描执行了 DLL");
    for (var required = 1; required <= currentApi; ++required)
    {
        var optional = required == 1 ? "DependModId=?pvz:ModAPI>=999\n" : "";
        File.WriteAllText(manifest, $"ModId=Sprout\nDependModId=pvz:ModAPI>={required}\n{optional}");
        await catalog.ScanAsync(root.FullName);
        Check(!Pack().HasProblem && Pack().DependencyLines[0].Contains($"加载器 API {currentApi}"),
            $"第 {currentApi} 版加载器满足 API {required} 的最低依赖");
    }
    File.WriteAllText(manifest, "ModId=Sprout\nDependModId=pvz:ModAPI>=999\n");
    await catalog.ScanAsync(root.FullName);
    Check(Pack().Issues.Any(x => x.Kind == ModCatalog.IssueKind.VersionMismatch), "未来 API");
    File.Copy(args[0], loader, true);
    File.WriteAllText(manifest, "ModId=Sprout\nDependModId=pvz:ModAPI>=1\n");
    await catalog.ScanAsync(root.FullName);
    Check(Pack().HasProblem && Pack().DependencyLines[0].Contains("未提供扩展 API"), "旧版加载器");
    Check(Environment.GetEnvironmentVariable(marker) == null, "读取加载器版本执行了 DLL");
    File.Delete(loader);
    await catalog.ScanAsync(root.FullName);
    Check(Pack().HasProblem, "加载器缺失");
    File.Copy(source, loader);
    Console.WriteLine("PASS Launcher x86: built-in API, old or missing DLL, optional and newer API requirements");
    // 配置编辑只读写 FudimoConfig.ini，不要求 DLL 能加载。
    string binary = Path.Combine(mods, "Broken", "Broken.dll");
    string cfg = ModConfigFile.FileName(binary);
    var prefix = new UTF8Encoding(true);
    string original = "; test\r\n[Config]\r\n; @Label 显示统计\n; @Fudimo Stats bool 0 1 false\nStats=true\n" +
        "; @Fudimo Every int 0 100 0\r\nEvery = 5  \r\n; @Fudimo Alpha float 0.1 1 0.8\nAlpha=1\n" +
        "; @Fudimo Title string 0 20 Pea shots\nTitle=测试\n; @Fudimo Empty string 0 8 \nEmpty=\n" +
        "[Keys]\n; @Fudimo Switch key 0 255 118\nSwitch=120\n[Other]\nData = unknown#1=2";
    File.WriteAllText(cfg, original, prefix);
    var config = new ModConfigFile(binary);
    var fields = config.Fields;
    Check(fields.Count == 6 && fields[0].Label == "显示统计" && fields[0].Default == "false" && fields[4].Default == "", "配置注释和空默认值");
    Check(!config.Save() && fields[0].Valid("TRUE") && !fields[0].Valid("yes"), "布尔和未修改");
    Check(fields[1].Valid("100") && !fields[1].Valid("101") && !fields[1].Valid("+1"), "整数范围");
    Check(fields[2].Valid("0.125") && !fields[2].Valid("NaN") && !fields[2].Valid("1.2"), "浮点类型");
    Check(!fields[3].Valid("\nFake=1") && fields[3].Valid("Pea = 10") && !fields[3].Valid("012345678901234567890"), "字符串边界");
    Check(!fields[5].Valid("256") && fields[5].Valid("0"), "键位边界");
    fields[1].Value = "-1";
    try { config.Save(); throw new Exception("未拒绝无效配置"); }
    catch (InvalidDataException) { }
    Check(File.ReadAllText(cfg) == original, "失败保留原值");
    fields[1].Value = "20";
    Check(config.Save(), "保存设置");
    var expected = original.Replace("Every = 5  ", "Every = 20  ");
    Check(File.ReadAllBytes(cfg).SequenceEqual(prefix.GetPreamble().Concat(prefix.GetBytes(expected))), "保留 BOM、混合换行和未知字段");
    config = new ModConfigFile(binary);
    config.Reset();
    Check(config.Fields[1].Value == "0" && config.Fields[5].Value == "118" && config.Fields[3].Value == "Pea shots", "恢复默认");
    File.WriteAllText(cfg, "[Config]\nOld=true\n[Keys]\nOld=119\n");
    try { config.Save(); throw new Exception("误覆盖外部修改"); }
    catch (IOException) { }
    config = new ModConfigFile(binary);
    Check(config.Fields.Count == 2 && config.Fields[0].Kind == "bool" && config.Fields[1].Kind == "key", "兼容旧配置");
    foreach (var invalid in new[] { "[Config]\na=1\na=2", "[Config]\nabc", "x\0y", new string('x', 65537) })
    {
        File.WriteAllText(cfg, invalid);
        try { new ModConfigFile(binary); throw new Exception("未拒绝无效文件"); }
        catch (InvalidDataException) { }
    }
    // 与加载器一致，只有已启用的精确 ID 才优先于版本表达式。
    Add("Literal", args[0], "ModId=Core>=1.0\nModVersion=0\n");
    File.WriteAllText(child, "ModId=Child\nDependModId=Core>=1.0\n");
    File.WriteAllText(disabled, "Literal\r\n");
    await catalog.ScanAsync(root.FullName);
    var consumer = catalog.Visible("Child", false).Single(m => m.ModId == "Child");
    var literal = catalog.Visible("Literal", false).Single(m => m.FolderName == "Literal");
    Check(!consumer.HasProblem, "禁用的精确 ID 不应遮住已启用的版本依赖");
    catalog.SaveDisabled(true, literal);
    Check(!consumer.HasProblem && consumer.DependencyLines[0].Contains("0"), "已启用的精确 ID 优先");
    File.WriteAllText(child, "ModId=Child\nDependModId=?Core>=1.0\n");
    File.WriteAllText(disabled, "Literal\r\n");
    await catalog.ScanAsync(root.FullName);
    consumer = catalog.Visible("Child", false).Single(m => m.ModId == "Child");
    Check(consumer.DependencyLines[0].Contains("已启用"), "可选依赖也要按实际启用的 ID 匹配");
    Console.WriteLine("PASS Launcher x86: exact IDs, disabled literal and optional versioned dependencies");

    // 旧版按原样写出目录名，不能在重读时误把同名的另一个 DLL 禁用。
    Add(" Twin", args[0], "ModId=PaddedTwin\n");
    Add("Twin", args[0], "ModId=PlainTwin\n");
    Add("Twin\u3000", args[0], "ModId=WideTwin\n");
    ModCatalog.ModInfo Twin(string folder) => catalog.Visible("Twin", false).Single(m => m.FolderName == folder);
    File.WriteAllText(disabled, "");
    await catalog.ScanAsync(root.FullName);
    catalog.SaveDisabled(false, Twin(" Twin"));
    await catalog.ScanAsync(root.FullName);
    Check(!Twin(" Twin").Enabled && Twin("Twin").Enabled, "目录名前空格在禁用后被丢失");
    catalog.SaveDisabled(false, Twin("Twin\u3000"));
    await catalog.ScanAsync(root.FullName);
    Check(!Twin(" Twin").Enabled && !Twin("Twin\u3000").Enabled && Twin("Twin").Enabled, "保留首尾空白");
    File.WriteAllText(disabled, " Twin\r\n");
    await catalog.ScanAsync(root.FullName);
    Check(!Twin(" Twin").Enabled && !Twin("Twin").Enabled, "兼容旧清单的原名和手工缩进");
    catalog.SaveDisabled(true, Twin("Twin"));
    await catalog.ScanAsync(root.FullName);
    Check(!Twin(" Twin").Enabled && Twin("Twin").Enabled, "分别启用带空格的同名目录");
    File.WriteAllText(disabled, "\" Twin\r\n");
    try { await catalog.ScanAsync(root.FullName); throw new Exception("接受了未闭合的引号"); }
    catch (InvalidDataException) { Check(!Twin(" Twin").Enabled, "损坏引号不能覆盖上次扫描"); }
    Console.WriteLine("PASS Launcher x86: folder names with surrounding spaces and legacy lists");

    Check(Environment.GetEnvironmentVariable(marker) == null, "编辑配置时执行了 DLL");
    Console.WriteLine("PASS Launcher x86: typed settings, key bindings, original formatting, rollback and concurrent edits");
    Console.WriteLine("PASS Launcher x86: metadata, search, sort, dependencies, edits, log, preflight, packs and optional dependencies");
}
finally { root.Delete(true); }
