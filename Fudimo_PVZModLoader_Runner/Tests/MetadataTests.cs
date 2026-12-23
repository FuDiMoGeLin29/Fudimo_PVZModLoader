// Build as an x86 console program referencing the launcher. No game is started.
using System;
using System.Collections;
using System.IO;
using System.Reflection;
using System.Text;
using Fudimo_PVZModLoader_Runner;

class MetadataTests
{
    private static readonly string Root = Path.Combine(Path.GetTempPath(), "FudimoScan-" + Guid.NewGuid().ToString("N"));
    private const BindingFlags Instance = BindingFlags.NonPublic | BindingFlags.Public | BindingFlags.Instance;
    private const string Marker = "FUDIMO_TEST_MOD_EXECUTED";

    private static object Field(object target, string name)
    {
        return target.GetType().GetField(name, Instance).GetValue(target);
    }

    private static void Check(bool ok, string message)
    {
        if (!ok) throw new Exception(message);
    }

    private static string Add(string name, string file)
    {
        string dir = Directory.CreateDirectory(Path.Combine(Root, "mods", name)).FullName;
        File.Copy(file, Path.Combine(dir, name + ".dll"));
        return Path.Combine(dir, "FudimoMod.ini");
    }

    [STAThread]
    public static void Main(string[] args)
    {
        Check(args.Length == 3, "Expected Probe.dll, original ModTemplete.dll, and newly built ModTemplete.dll");
        Environment.SetEnvironmentVariable(Marker, null);
        string cwd = Environment.CurrentDirectory;
        string enabled = Add("Enabled", args[0]);
        Add("Disabled", args[0]);
        Add("Legacy", args[1]);
        string manifest = Add("Generated", args[2]);
        File.Copy(Path.Combine(Path.GetDirectoryName(args[2]), "FudimoMod.ini"), manifest);
        string bad = Add("Bad", args[0]);
        File.WriteAllText(bad, "ModId=Bad\nDependModCount=1\n", Encoding.UTF8);
        string broken = Directory.CreateDirectory(Path.Combine(Root, "mods", "Broken")).FullName;
        File.WriteAllBytes(Path.Combine(broken, "Broken.dll"), new byte[] { 77, 90 });
        File.WriteAllText(Path.Combine(Root, "Fudimo_PVZModLoader_DisableMods.txt"), "Disabled\r\n", Encoding.ASCII);

        using (var form = new Form1())
        {
            typeof(Form1).GetField("mGameDirectory", Instance).SetValue(form, Root);
            var reload = typeof(Form1).GetMethod("ReloadMods", Instance);
            reload.Invoke(form, null);
            var mods = (IDictionary)Field(form, "mModsByFolder");
            Check(mods.Count == 6, "Incomplete scan");
            Check((bool)Field(mods["Enabled"], "Enabled") && !(bool)Field(mods["Disabled"], "Enabled"), "Disable list");
            foreach (string name in new[] { "Enabled", "Disabled", "Broken", "Bad" })
                Check((bool)Field(mods[name], "LoadFailed"), "Expected static read failure: " + name);
            foreach (string name in new[] { "Legacy", "Generated" })
            {
                object mod = mods[name];
                Check(!(bool)Field(mod, "LoadFailed"), name + ": " + Field(mod, "ErrorMessage"));
                Check((string)Field(mod, "ModId") == "ExampleMod", "ID");
                Check((string)Field(mod, "ModName") == "测试模组", "Chinese name");
                Check((string)Field(mod, "ModVersion") == "114.514.1919.810", "Version");
                Check((string)Field(mod, "ModAuthor") == "Johnson", "Author");
                Check((string)Field(mod, "ModDescription") == "这是一个测试模组", "Description");
                Check(((IList)Field(mod, "Dependencies")).Count == 0, "Empty dependency list");
            }
            Check(Environment.GetEnvironmentVariable(Marker) == null, "DLL executed during first scan");

            File.WriteAllText(enabled, "ModId=Probe\nModName=清单\nModDescription=A=B\\nC\\\\D\n" +
                "DependModCount=2\nDependModId=ExampleMod>=1.0\nDependModId=Other\n", Encoding.UTF8);
            reload.Invoke(form, null);
            object probe = mods["Enabled"];
            Check(!(bool)Field(probe, "LoadFailed"), (string)Field(probe, "ErrorMessage"));
            Check((string)Field(probe, "ModDescription") == "A=B" + Environment.NewLine + "C\\D", "Escaping");
            var deps = (IList)Field(probe, "Dependencies");
            Check(deps.Count == 2 && (string)Field(deps[0], "ModId") == "ExampleMod", "Dependency IDs");
            Check((string)Field(deps[0], "Operator") == ">=" && (string)Field(deps[0], "Version") == "1.0", "Constraint");
            Check(Environment.GetEnvironmentVariable(Marker) == null && Environment.CurrentDirectory == cwd, "Refresh executed DLL or changed cwd");
            using (File.Open(Path.Combine(Root, "mods", "Enabled", "Enabled.dll"), FileMode.Open, FileAccess.ReadWrite, FileShare.None)) {}
        }
        Console.WriteLine("PASS: startup scan, refresh, enabled/disabled, no DLL execution, INI, old exports, malformed input, dependency checks");
    }
}
