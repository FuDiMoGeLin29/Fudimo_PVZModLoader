using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;

namespace Fudimo_PVZModLoader_Runner
{
    public partial class Form1 : Form
    {
        #region Win32 互操作

        // 保留原来的启动逻辑：调用 RunGameAndInjectDll.dll 的导出函数。
        [DllImport("RunGameAndInjectDll.dll")]
        public static extern bool RunGameAndInjectDll();

        private const uint DontResolveDllReferences = 0x00000001;
        private const int EmSetCueBanner = 0x1501;
        private const int LvmSetExtendedListViewStyle = 0x1036;
        private const int LvsExDoubleBuffer = 0x00010000;
        private const int LvsExFullRowSelect = 0x00000020;
        private const uint SemFailCriticalErrors = 0x0001;
        private const uint SemNoOpenFileErrorBox = 0x8000;

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern IntPtr LoadLibrary(string lpFileName);

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern IntPtr LoadLibraryEx(string lpFileName, IntPtr hFile, uint dwFlags);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern IntPtr GetProcAddress(IntPtr hModule, string lpProcName);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool FreeLibrary(IntPtr hModule);

        [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
        private static extern bool SetDllDirectory(string lpPathName);

        [DllImport("kernel32.dll")]
        private static extern uint SetErrorMode(uint uMode);

        [DllImport("user32.dll", CharSet = CharSet.Unicode)]
        private static extern IntPtr SendMessage(IntPtr hWnd, int msg, IntPtr wParam, string lParam);

        [DllImport("user32.dll", CharSet = CharSet.Unicode)]
        private static extern IntPtr SendMessage(IntPtr hWnd, int msg, IntPtr wParam, IntPtr lParam);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate IntPtr ModStringExport();

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void ModDependenciesExport(out IntPtr outIds, out int outCount);

        #endregion

        #region 常量

        private const string DisableModsFileName = "Fudimo_PVZModLoader_DisableMods.txt";
        private const string ModsDirectoryName = "mods";
        private const string LoaderDllName = "Fudimo_PVZModLoader.dll";
        private const string InjectorDllName = "RunGameAndInjectDll.dll";
        private const string GameExeName = "PlantsVsZombies.exe";
        private const string LogFileName = "Fudimo_PVZModLoader_latest.log";
        private const string GameProcessName = "PlantsVsZombies";

        private const int MaxLogBytes = 128 * 1024;
        private const int MaxDependencyProblemsShown = 20;
        private const int GameStartTimeoutSeconds = 25;

        #endregion

        #region 数据结构

        private enum IssueKind
        {
            MissingDependency,
            VersionMismatch,
            DependencyDisabled,
            DuplicateVersion,
            DuplicateFolder
        }

        private sealed class ModIssue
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
        private sealed class DependencyRef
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

        private sealed class ModInfo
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
            public Color StatusColor;
            public ListViewItem ListItem;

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
                StatusColor = SystemColors.ControlText;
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

        #endregion

        #region 字段

        private static readonly string[] ColumnTitles =
        {
            "启用",
            "Mod 名称",
            "版本",
            "作者",
            "Mod ID",
            "依赖",
            "状态"
        };

        private readonly List<ModInfo> mMods = new List<ModInfo>();

        private readonly Dictionary<string, ModInfo> mModsByFolder =
            new Dictionary<string, ModInfo>(StringComparer.OrdinalIgnoreCase);

        private SortedSet<string> mDisabledMods =
            new SortedSet<string>(StringComparer.OrdinalIgnoreCase);

        private static readonly Encoding sAnsiEncoding = CreateAnsiEncoding();

        private static IntPtr sPreloadedLoader;

        private string mGameDirectory = string.Empty;
        private string mSavedGameDirectory = string.Empty;
        private int mPreferredSplitterDistance;

        private bool mUpdatingList;
        private bool mLaunching;
        private bool mClampingSplitter;
        private bool mColumnAdjustPosted;
        private bool mGameProcessSeen;
        private bool mMinimizedByLauncher;
        private DateTime mLaunchStartedAt;

        private int mSortColumn = 1;
        private bool mSortAscending = true;

        #endregion

        public Form1()
        {
            InitializeComponent();
            Resize += new EventHandler(this.Form1_Resize);
        }

        #region 路径与编码

        private static Encoding CreateAnsiEncoding()
        {
            try
            {
                // 加载器的 ReadDisableMods 用 std::ifstream + std::getline 读取并按字节比较，
                // 所以这里必须写系统 ANSI（简体中文为 CP936/GBK）且不能带 BOM。
                return Encoding.GetEncoding(936);
            }
            catch
            {
                return Encoding.Default;
            }
        }

        private string ModsDirectoryPath
        {
            get
            {
                return string.IsNullOrEmpty(mGameDirectory)
                    ? string.Empty
                    : Path.Combine(mGameDirectory, ModsDirectoryName);
            }
        }

        private string DisableModsFilePath
        {
            get
            {
                return string.IsNullOrEmpty(mGameDirectory)
                    ? string.Empty
                    : Path.Combine(mGameDirectory, DisableModsFileName);
            }
        }

        private string LoaderDllPath
        {
            get
            {
                return string.IsNullOrEmpty(mGameDirectory)
                    ? string.Empty
                    : Path.Combine(mGameDirectory, LoaderDllName);
            }
        }

        private string InjectorDllPath
        {
            get
            {
                return string.IsNullOrEmpty(mGameDirectory)
                    ? string.Empty
                    : Path.Combine(mGameDirectory, InjectorDllName);
            }
        }

        private string LogFilePath
        {
            get
            {
                return string.IsNullOrEmpty(mGameDirectory)
                    ? string.Empty
                    : Path.Combine(mGameDirectory, LogFileName);
            }
        }

        private static string SettingsFilePath
        {
            get
            {
                string directory = Path.Combine(
                    Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
                    "Fudimo_PVZModLoader_Runner");
                return Path.Combine(directory, "settings.ini");
            }
        }

        #endregion

        #region 窗体事件

        private void Form1_Load(object sender, EventArgs e)
        {
            LoadSettings();
            ApplyToolTips();
            ApplyCueBanners();
            ApplyListViewStyles();
            UpdateSortIndicators();
            AdjustColumnWidths();
            ClampSplitterDistance();

            string detected = DetectGameDirectory();
            if (!string.IsNullOrEmpty(detected))
            {
                ApplyGameDirectory(detected, false, true);
                mStatusInfoLabel.Text = "已自动找到游戏目录";
            }
            else
            {
                mGameDirectory = string.Empty;
                mGamePathBox.Text = string.Empty;
                UpdateGamePathStatus();
                UpdateStatus();
                UpdateDetail();
                UpdateActionStates();
                RefreshLogView();
                mStatusInfoLabel.Text = "请选择包含 PlantsVsZombies.exe 的游戏目录";
            }

            ClampSplitterDistance();

            if (mModList.Items.Count > 0)
                mModList.Focus();
            else
                mBrowseGameButton.Focus();

            // 窗体显示后重新设置焦点，避免游戏路径输入框里的文字一开始就处于全选状态。
            BeginInvoke((MethodInvoker)delegate
            {
                mGamePathBox.SelectionLength = 0;
                if (mModList.Items.Count > 0)
                    mModList.Focus();
                else
                    mBrowseGameButton.Focus();
            });
        }

        private void Form1_FormClosing(object sender, FormClosingEventArgs e)
        {
            mGameMonitorTimer.Stop();
            SaveSettings();
        }

        private void Form1_Resize(object sender, EventArgs e)
        {
            ClampSplitterDistance();
        }

        private void Form1_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.F5)
            {
                e.Handled = true;
                e.SuppressKeyPress = true;
                ReloadMods();
            }
            else if (e.Control && e.KeyCode == Keys.F)
            {
                e.Handled = true;
                e.SuppressKeyPress = true;
                mSearchBox.Focus();
                mSearchBox.SelectAll();
            }
        }

        #endregion

        #region 设置读写

        private void LoadSettings()
        {
            Dictionary<string, string> values = ReadSettingsFile();

            string minimize = GetSetting(values, "MinimizeAfterLaunch");
            if (minimize.Length > 0)
                mMinimizeCheck.Checked = IsTrue(minimize);

            mSavedGameDirectory = GetSetting(values, "GameDirectory");

            int width;
            int height;
            if (int.TryParse(GetSetting(values, "WindowWidth"), out width) &&
                int.TryParse(GetSetting(values, "WindowHeight"), out height) &&
                width >= 640 && height >= 480)
            {
                Rectangle workingArea = Screen.PrimaryScreen.WorkingArea;
                width = Math.Min(width, workingArea.Width);
                height = Math.Min(height, workingArea.Height);
                ClientSize = new Size(width, height);
            }

            int splitter;
            if (int.TryParse(GetSetting(values, "SplitterDistance"), out splitter) && splitter > 0)
                mPreferredSplitterDistance = splitter;
        }

        private void SaveSettings()
        {
            try
            {
                string path = SettingsFilePath;
                string directory = Path.GetDirectoryName(path);
                if (!string.IsNullOrEmpty(directory))
                    Directory.CreateDirectory(directory);

                StringBuilder builder = new StringBuilder();
                builder.AppendLine("# Fudimo_PVZModLoader_Runner 设置文件，可以手动编辑");
                builder.AppendLine("GameDirectory=" + (mGameDirectory ?? string.Empty));
                builder.AppendLine("MinimizeAfterLaunch=" + (mMinimizeCheck.Checked ? "1" : "0"));
                builder.AppendLine("WindowWidth=" + ClientSize.Width);
                builder.AppendLine("WindowHeight=" + ClientSize.Height);
                int splitter = 0;
                try
                {
                    splitter = mMainSplit.SplitterDistance;
                }
                catch
                {
                }
                if (splitter > 0)
                    builder.AppendLine("SplitterDistance=" + splitter);

                File.WriteAllText(path, builder.ToString(), new UTF8Encoding(false));
            }
            catch
            {
                // 设置写入失败不影响主功能。
            }
        }

        private static Dictionary<string, string> ReadSettingsFile()
        {
            Dictionary<string, string> result =
                new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);

            try
            {
                string path = SettingsFilePath;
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

        private static bool IsTrue(string value)
        {
            return string.Equals(value, "1", StringComparison.OrdinalIgnoreCase) ||
                   string.Equals(value, "true", StringComparison.OrdinalIgnoreCase) ||
                   string.Equals(value, "yes", StringComparison.OrdinalIgnoreCase);
        }

        #endregion

        #region 游戏目录

        private static bool HasGameExecutable(string directory)
        {
            return !string.IsNullOrEmpty(directory) &&
                   File.Exists(Path.Combine(directory, GameExeName));
        }

        private string DetectGameDirectory()
        {
            List<string> candidates = new List<string>();
            AddDirectoryCandidate(candidates, mSavedGameDirectory);
            AddDirectoryCandidate(candidates, Environment.CurrentDirectory);

            string baseDirectory = AppDomain.CurrentDomain.BaseDirectory;
            AddDirectoryCandidate(candidates, baseDirectory);
            AddDirectoryCandidate(candidates, Path.Combine(baseDirectory, "game"));

            string parent = GetParentDirectory(baseDirectory);
            if (!string.IsNullOrEmpty(parent))
            {
                AddDirectoryCandidate(candidates, parent);
                AddDirectoryCandidate(candidates, Path.Combine(parent, "game"));

                string grandParent = GetParentDirectory(parent);
                if (!string.IsNullOrEmpty(grandParent))
                {
                    AddDirectoryCandidate(candidates, grandParent);
                    AddDirectoryCandidate(candidates, Path.Combine(grandParent, "game"));
                }
            }

            foreach (string candidate in candidates)
            {
                if (HasGameExecutable(candidate))
                    return Path.GetFullPath(candidate);
            }

            return string.Empty;
        }

        private static string GetParentDirectory(string directory)
        {
            if (string.IsNullOrEmpty(directory))
                return string.Empty;

            try
            {
                string trimmed = directory.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
                return Path.GetDirectoryName(trimmed);
            }
            catch
            {
                return string.Empty;
            }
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

        private void ApplyGameDirectory(string directory, bool persist, bool reloadMods)
        {
            if (mLaunching)
                return;

            string trimmed = (directory ?? string.Empty).Trim().Trim('"');
            if (trimmed.Length == 0)
            {
                MessageBox.Show(this, "请先选择游戏目录。", "游戏目录",
                    MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            string full;
            try
            {
                full = Path.GetFullPath(trimmed);
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "无效的游戏目录：\r\n" + ex.Message,
                    "游戏目录", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }

            if (full.Length == 0 || !Directory.Exists(full))
            {
                MessageBox.Show(this, "游戏目录不存在：\r\n" + full,
                    "游戏目录", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }

            mGameDirectory = full;
            mGamePathBox.Text = full;

            try
            {
                // RunGameAndInjectDll.dll 用 GetCurrentDirectory 定位游戏与加载器，
                // 所以切换目录后同步进程工作目录。
                Directory.SetCurrentDirectory(full);
            }
            catch
            {
            }

            if (persist)
                SaveSettings();

            UpdateGamePathStatus();

            if (reloadMods)
                ReloadMods();
            else
                ClearMods();

            UpdateActionStates();
        }

        private void UpdateGamePathStatus()
        {
            if (string.IsNullOrEmpty(mGameDirectory))
            {
                mStatusGameLabel.Text = "游戏目录：未选择";
                mStatusGameLabel.ToolTipText = "请选择包含 " + GameExeName + " 的游戏目录";
                return;
            }

            string suffix = string.Empty;
            if (!HasGameExecutable(mGameDirectory))
                suffix = "  （缺少 " + GameExeName + "）";
            else if (!File.Exists(LoaderDllPath))
                suffix = "  （缺少 " + LoaderDllName + "）";
            else if (!File.Exists(InjectorDllPath))
                suffix = "  （缺少 " + InjectorDllName + "）";
            else if (!Directory.Exists(ModsDirectoryPath))
                suffix = "  （缺少 mods 文件夹）";

            mStatusGameLabel.Text = "游戏目录：" + mGameDirectory + suffix;
            mStatusGameLabel.ToolTipText = mGameDirectory;
        }

        private void ClampSplitterDistance()
        {
            if (mClampingSplitter || mMainSplit.Width <= 0)
                return;

            mClampingSplitter = true;
            try
            {
                int minimum = mMainSplit.Panel1MinSize;
                int maximum = mMainSplit.Width - mMainSplit.Panel2MinSize - mMainSplit.SplitterWidth;
                if (maximum < minimum)
                    return;

                int desired = mPreferredSplitterDistance > 0
                    ? mPreferredSplitterDistance
                    : mMainSplit.SplitterDistance;

                if (desired < minimum)
                    desired = minimum;
                if (desired > maximum)
                    desired = maximum;

                if (mMainSplit.SplitterDistance != desired)
                    mMainSplit.SplitterDistance = desired;
                mPreferredSplitterDistance = 0;
            }
            catch (ArgumentException)
            {
            }
            catch (InvalidOperationException)
            {
            }
            finally
            {
                mClampingSplitter = false;
            }
        }

        private void mBrowseGameButton_Click(object sender, EventArgs e)
        {
            if (mLaunching)
                return;

            using (FolderBrowserDialog dialog = new FolderBrowserDialog())
            {
                dialog.Description = "请选择《植物大战僵尸》游戏目录（其中应包含 " + GameExeName + "）";
                dialog.ShowNewFolderButton = false;

                string start = !string.IsNullOrEmpty(mGameDirectory) && Directory.Exists(mGameDirectory)
                    ? mGameDirectory
                    : Environment.CurrentDirectory;
                if (Directory.Exists(start))
                    dialog.SelectedPath = start;

                if (dialog.ShowDialog(this) != DialogResult.OK)
                    return;

                string selected = dialog.SelectedPath;
                if (!HasGameExecutable(selected))
                {
                    DialogResult confirm = MessageBox.Show(this,
                        "所选目录中没有找到 " + GameExeName + "。\r\n\r\n仍要把这个目录作为游戏目录使用吗？",
                        "确认游戏目录", MessageBoxButtons.YesNo, MessageBoxIcon.Warning,
                        MessageBoxDefaultButton.Button2);
                    if (confirm != DialogResult.Yes)
                        return;
                }

                ApplyGameDirectory(selected, true, true);
            }
        }

        private void mAutoDetectButton_Click(object sender, EventArgs e)
        {
            if (mLaunching)
                return;

            string detected = DetectGameDirectory();
            if (string.IsNullOrEmpty(detected))
            {
                MessageBox.Show(this,
                    "未能自动找到游戏目录。\r\n\r\n自动探测会检查：当前目录、启动器所在目录及其上级目录、已保存的设置。\r\n请用“浏览…”手动选择包含 " +
                    GameExeName + " 的目录。",
                    "自动探测", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            if (string.Equals(detected, mGameDirectory, StringComparison.OrdinalIgnoreCase))
            {
                mStatusInfoLabel.Text = "已在当前目录：" + detected;
                return;
            }

            ApplyGameDirectory(detected, true, true);
            mStatusInfoLabel.Text = "已自动找到游戏目录：" + detected;
        }

        private void mGamePathBox_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter)
            {
                e.Handled = true;
                e.SuppressKeyPress = true;
                ApplyGameDirectory(mGamePathBox.Text, true, true);
            }
            else if (e.KeyCode == Keys.Escape)
            {
                mGamePathBox.Text = mGameDirectory;
            }
        }

        #endregion

        #region Mod 扫描与元信息

        private void ReloadMods()
        {
            if (mLaunching)
                return;

            string previousFolder = GetSelectedFolderName();

            mUpdatingList = true;
            UseWaitCursor = true;
            try
            {
                mStatusLabel.Text = "正在读取 Mod 信息…";
                mStatusInfoLabel.Text = "正在扫描 mods 文件夹…";
                Refresh();

                mDisabledMods = ReadDisabledMods();
                mMods.Clear();
                mModsByFolder.Clear();

                string modsDirectory = ModsDirectoryPath;
                if (!string.IsNullOrEmpty(modsDirectory) && Directory.Exists(modsDirectory))
                {
                    PreloadLoaderWithUnresolvedImports();
                    try
                    {
                        string[] directories = Directory.GetDirectories(modsDirectory);
                        Array.Sort(directories, StringComparer.OrdinalIgnoreCase);
                        foreach (string directory in directories)
                            AddModFromFolder(modsDirectory, Path.GetFileName(directory));
                    }
                    finally
                    {
                        ReleasePreloadedLoader();
                    }
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "读取 Mod 列表失败：\r\n" + ex.Message,
                    "错误", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            finally
            {
                mUpdatingList = false;
                UseWaitCursor = false;
            }

            RecomputeDependencyStates();
            RebuildModListItems(previousFolder);
            UpdateStatus();
            UpdateDetail();
            UpdateActionStates();
            UpdateGamePathStatus();

            if (string.IsNullOrEmpty(mGameDirectory))
                mStatusInfoLabel.Text = "请先选择游戏目录";
            else if (mMods.Count == 0)
                mStatusInfoLabel.Text = Directory.Exists(ModsDirectoryPath)
                    ? "mods 文件夹中没有 Mod"
                    : "未找到 mods 文件夹（" + ModsDirectoryPath + "）";
            else
                mStatusInfoLabel.Text = string.Format("已扫描 {0} 个 Mod · {1:HH:mm:ss}",
                    mMods.Count, DateTime.Now);
        }

        private void AddModFromFolder(string modsDirectory, string folderName)
        {
            ModInfo info = ReadModMetadata(modsDirectory, folderName);
            info.Enabled = !mDisabledMods.Contains(folderName);
            mMods.Add(info);
            mModsByFolder[folderName] = info;
        }

        private void ClearMods()
        {
            mDisabledMods = new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
            mMods.Clear();
            mModsByFolder.Clear();

            bool previous = mUpdatingList;
            mUpdatingList = true;
            try
            {
                mModList.Items.Clear();
            }
            finally
            {
                mUpdatingList = previous;
            }

            UpdateStatus();
            UpdateDetail();
            UpdateActionStates();
            RefreshLogView();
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

            IntPtr module = IntPtr.Zero;
            try
            {
                // 损坏 / 位数不符的 DLL 会让 Windows 弹出“损坏的映像”系统对话框，
                // 这里临时关闭错误弹窗，由我们自己的中文提示代替。
                uint previousErrorMode = SetErrorMode(SemFailCriticalErrors | SemNoOpenFileErrorBox);
                try
                {
                    module = LoadLibrary(info.DllPath);
                }
                finally
                {
                    SetErrorMode(previousErrorMode);
                }

                if (module == IntPtr.Zero)
                {
                    int errorCode = Marshal.GetLastWin32Error();
                    MarkLoadFailed(info, BuildLoadLibraryError(errorCode));
                    return info;
                }

                List<string> missingExports = new List<string>();
                info.ModId = (ReadStringExport(module, "ModId", missingExports) ?? string.Empty).Trim();
                info.ModName = ReadStringExport(module, "ModName", missingExports);
                info.ModDescription = ReadStringExport(module, "ModDescription", missingExports);
                info.ModAuthor = ReadStringExport(module, "ModAuthor", missingExports);
                info.ModVersion = (ReadStringExport(module, "ModVersion", missingExports) ?? string.Empty).Trim();
                info.Dependencies = ReadDependenciesExport(module, missingExports);

                if (missingExports.Count > 0)
                {
                    MarkLoadFailed(info,
                        "缺少导出函数：" + string.Join("、", missingExports.ToArray()));
                }
            }
            catch (Exception ex)
            {
                MarkLoadFailed(info, "读取 DLL 元信息时发生异常：" + ex.Message);
            }
            finally
            {
                if (module != IntPtr.Zero)
                    FreeLibrary(module);
            }

            return info;
        }

        private static string ReadStringExport(IntPtr module, string exportName, List<string> missingExports)
        {
            IntPtr address = GetProcAddress(module, exportName);
            if (address == IntPtr.Zero)
            {
                missingExports.Add(exportName);
                return string.Empty;
            }

            ModStringExport export = (ModStringExport)Marshal.GetDelegateForFunctionPointer(
                address, typeof(ModStringExport));
            IntPtr text = export();
            if (text == IntPtr.Zero)
                return string.Empty;

            return Marshal.PtrToStringAnsi(text) ?? string.Empty;
        }

        private static List<DependencyRef> ReadDependenciesExport(IntPtr module, List<string> missingExports)
        {
            List<DependencyRef> result = new List<DependencyRef>();

            IntPtr address = GetProcAddress(module, "DependModIds");
            if (address == IntPtr.Zero)
            {
                missingExports.Add("DependModIds");
                return result;
            }

            ModDependenciesExport export = (ModDependenciesExport)Marshal.GetDelegateForFunctionPointer(
                address, typeof(ModDependenciesExport));

            IntPtr ids;
            int count;
            export(out ids, out count);

            if (count < 0 || count > 4096)
                throw new InvalidOperationException("DependModIds 返回的依赖数量无效：" + count);

            if (count == 0)
                return result;

            if (ids == IntPtr.Zero)
                throw new InvalidOperationException("DependModIds 返回了空的依赖数组指针。");

            for (int i = 0; i < count; i++)
            {
                IntPtr text = Marshal.ReadIntPtr(ids, i * IntPtr.Size);
                if (text == IntPtr.Zero)
                    continue;

                string raw = Marshal.PtrToStringAnsi(text);
                if (string.IsNullOrWhiteSpace(raw))
                    continue;

                DependencyRef dependency = ParseDependency(raw);
                if (dependency.ModId.Length == 0)
                    continue;

                bool exists = false;
                foreach (DependencyRef existing in result)
                {
                    if (string.Equals(existing.Raw, dependency.Raw, StringComparison.OrdinalIgnoreCase))
                    {
                        exists = true;
                        break;
                    }
                }

                if (!exists)
                    result.Add(dependency);
            }

            return result;
        }

        private static void MarkLoadFailed(ModInfo info, string message)
        {
            info.LoadFailed = true;
            info.ErrorMessage = message;
            info.ModDescription = "读取失败：" + message + Environment.NewLine + "DLL：" + info.DllPath;
        }

        private static string BuildLoadLibraryError(int errorCode)
        {
            string systemMessage;
            try
            {
                systemMessage = new Win32Exception(errorCode).Message;
            }
            catch
            {
                systemMessage = "未知错误";
            }

            return "LoadLibrary 失败（错误 " + errorCode + "：" + systemMessage + "）。" +
                   "请确认 Mod DLL 是 32 位，并且它依赖的文件（例如 " + LoaderDllName + "）都在游戏目录中。";
        }

        // Mod DLL 会导入 Fudimo_PVZModLoader.dll。该加载器的 DllMain 只适合在游戏进程里运行，
        // 在启动器里正常 LoadLibrary 会触发它的初始化。这里先以 DONT_RESOLVE_DLL_REFERENCES
        // 把加载器映射进来（不执行 DllMain），随后 LoadLibrary(mod) 就能解析 Mod 的导入表，
        // 而不会运行加载器代码。读取完元信息后立即释放。
        private void PreloadLoaderWithUnresolvedImports()
        {
            if (sPreloadedLoader != IntPtr.Zero)
                return;

            string loaderPath = LoaderDllPath;
            if (string.IsNullOrEmpty(loaderPath) || !File.Exists(loaderPath))
                return;

            sPreloadedLoader = LoadLibraryEx(loaderPath, IntPtr.Zero, DontResolveDllReferences);
        }

        private static void ReleasePreloadedLoader()
        {
            if (sPreloadedLoader == IntPtr.Zero)
                return;

            FreeLibrary(sPreloadedLoader);
            sPreloadedLoader = IntPtr.Zero;
        }

        #endregion

        #region 禁用清单

        private void EnsureDisableFile()
        {
            if (string.IsNullOrEmpty(mGameDirectory))
                return;

            try
            {
                string path = DisableModsFilePath;
                if (!File.Exists(path))
                {
                    using (FileStream stream = File.Create(path))
                    {
                    }
                }
            }
            catch
            {
            }
        }

        private SortedSet<string> ReadDisabledMods()
        {
            SortedSet<string> result = new SortedSet<string>(StringComparer.OrdinalIgnoreCase);
            if (string.IsNullOrEmpty(mGameDirectory))
                return result;

            EnsureDisableFile();

            string path = DisableModsFilePath;
            if (!File.Exists(path))
                return result;

            try
            {
                string text = File.ReadAllText(path, sAnsiEncoding);
                if (text.Length > 0 && text[0] == '\uFEFF')
                    text = text.Substring(1);

                string[] lines = text.Split(new string[] { "\r\n", "\n", "\r" }, StringSplitOptions.None);
                foreach (string raw in lines)
                {
                    string line = raw.Trim();
                    if (line.Length == 0)
                        continue;
                    result.Add(line);
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "读取禁用清单失败：\r\n" + ex.Message,
                    "错误", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            }

            return result;
        }

        private bool SaveDisabledMods()
        {
            if (string.IsNullOrEmpty(mGameDirectory))
                return false;

            try
            {
                string path = DisableModsFilePath;
                using (StreamWriter writer = new StreamWriter(path, false, sAnsiEncoding))
                {
                    writer.NewLine = "\r\n";
                    foreach (string folderName in mDisabledMods)
                        writer.WriteLine(folderName);
                }

                mStatusInfoLabel.Text = "禁用清单已保存 " + DateTime.Now.ToString("HH:mm:ss");
                return true;
            }
            catch (Exception ex)
            {
                MessageBox.Show(this,
                    "写入禁用清单失败：\r\n" + DisableModsFilePath + "\r\n\r\n" + ex.Message,
                    "错误", MessageBoxButtons.OK, MessageBoxIcon.Error);
                mStatusInfoLabel.Text = "写入禁用清单失败";
                return false;
            }
        }

        #endregion

        #region 依赖解析与检查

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
                new Dictionary<string, List<ModInfo>>(StringComparer.OrdinalIgnoreCase);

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
                    if (!modsById.TryGetValue(dependency.ModId, out candidates))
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

                    if (dependency.Operator.Length > 0)
                    {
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

            foreach (ModInfo info in mMods)
                ComputeModStatus(info);
        }

        private static void ComputeModStatus(ModInfo info)
        {
            if (info.LoadFailed)
            {
                info.StatusText = "读取失败";
                info.StatusColor = Color.Firebrick;
                return;
            }

            if (!info.Enabled)
            {
                info.StatusText = "已禁用";
                info.StatusColor = SystemColors.GrayText;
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
                info.StatusColor = Color.Firebrick;
            }
            else if (versionMismatch)
            {
                info.StatusText = "版本不符";
                info.StatusColor = Color.Firebrick;
            }
            else if (duplicateVersion)
            {
                info.StatusText = "ID 冲突";
                info.StatusColor = Color.Firebrick;
            }
            else if (duplicateFolder)
            {
                info.StatusText = "ID 重复";
                info.StatusColor = Color.FromArgb(150, 80, 0);
            }
            else if (dependencyDisabled)
            {
                info.StatusText = "依赖被禁用";
                info.StatusColor = Color.FromArgb(150, 80, 0);
            }
            else
            {
                info.StatusText = "正常";
                info.StatusColor = SystemColors.ControlText;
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

        private List<string> CollectLaunchProblems()
        {
            List<string> problems = new List<string>();

            foreach (ModInfo info in mMods)
            {
                if (info.LoadFailed || !info.Enabled)
                    continue;

                foreach (ModIssue issue in info.Issues)
                {
                    if (issue.Kind == IssueKind.MissingDependency ||
                        issue.Kind == IssueKind.VersionMismatch ||
                        issue.Kind == IssueKind.DependencyDisabled)
                    {
                        problems.Add("• 「" + info.DisplayName + "」（文件夹：" + info.FolderName + "）：" +
                                     issue.Message);
                    }
                }
            }

            return problems;
        }

        #endregion

        #region 列表构建与排序

        private string GetSelectedFolderName()
        {
            ModInfo info = GetSelectedMod();
            return info == null ? string.Empty : info.FolderName;
        }

        private ModInfo GetSelectedMod()
        {
            if (mModList.SelectedItems.Count == 0)
                return null;

            return mModList.SelectedItems[0].Tag as ModInfo;
        }

        private List<ModInfo> GetVisibleSortedMods()
        {
            List<ModInfo> result = new List<ModInfo>();

            string keyword = (mSearchBox.Text ?? string.Empty).Trim();
            bool onlyProblems = mFilterIssueCheck.Checked;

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

        private void UpdateSortIndicators()
        {
            for (int i = 0; i < mModList.Columns.Count && i < ColumnTitles.Length; i++)
            {
                string suffix = string.Empty;
                if (i == mSortColumn)
                    suffix = mSortAscending ? " ▲" : " ▼";
                mModList.Columns[i].Text = ColumnTitles[i] + suffix;
            }
        }

        private void RebuildModListItems(string previousFolder)
        {
            bool previousUpdating = mUpdatingList;
            mUpdatingList = true;
            mModList.BeginUpdate();
            try
            {
                mModList.Items.Clear();

                foreach (ModInfo info in GetVisibleSortedMods())
                {
                    ListViewItem item = new ListViewItem(info.Enabled ? "启用" : "禁用");
                    item.SubItems.Add(info.LoadFailed ? "读取失败" : info.DisplayName);
                    item.SubItems.Add(info.LoadFailed ? "—" : DisplayOrDash(info.ModVersion));
                    item.SubItems.Add(info.LoadFailed ? "—" : DisplayOrDash(info.ModAuthor));
                    item.SubItems.Add(info.LoadFailed ? "—" : DisplayOrDash(info.ModId));
                    item.SubItems.Add(BuildDependencySummary(info));
                    item.SubItems.Add(info.StatusText);
                    item.Tag = info;
                    item.ForeColor = info.StatusColor;
                    item.ToolTipText = BuildItemToolTip(info);

                    mModList.Items.Add(item);
                    item.Checked = info.Enabled;
                    info.ListItem = item;
                }
            }
            finally
            {
                mModList.EndUpdate();
                mUpdatingList = previousUpdating;
            }

            AdjustColumnWidths();

            if (!SelectModByFolder(previousFolder))
                SelectFirstVisible();

            UpdateDetail();
        }

        private bool SelectModByFolder(string folderName)
        {
            if (string.IsNullOrEmpty(folderName))
                return false;

            foreach (ListViewItem item in mModList.Items)
            {
                ModInfo info = item.Tag as ModInfo;
                if (info != null &&
                    string.Equals(info.FolderName, folderName, StringComparison.OrdinalIgnoreCase))
                {
                    item.Selected = true;
                    item.Focused = true;
                    item.EnsureVisible();
                    return true;
                }
            }

            return false;
        }

        private void SelectFirstVisible()
        {
            if (mModList.Items.Count == 0)
                return;

            ListViewItem item = mModList.Items[0];
            item.Selected = true;
            item.Focused = true;
        }

        private void AdjustColumnWidths()
        {
            if (mModList.Columns.Count < 7)
                return;

            int available = mModList.ClientSize.Width - 12;
            if (available < 320)
                available = 320;

            // 窗口较窄时压缩固定列，尽量让 7 列完整显示；有额外空间时按比例加宽名称和 ID。
            bool compact = available < 700;

            int enabledWidth = compact ? 56 : 58;
            int versionWidth = compact ? 64 : 82;
            int authorWidth = compact ? 72 : 94;
            int dependenciesWidth = compact ? 68 : 104;
            int statusWidth = compact ? 76 : 92;

            int fixedWidth = enabledWidth + versionWidth + authorWidth + dependenciesWidth + statusWidth;
            int flexible = available - fixedWidth;
            if (flexible < 170)
                flexible = 170;

            int nameWidth = (int)(flexible * 0.64);
            int idWidth = flexible - nameWidth;

            if (nameWidth < 120)
            {
                nameWidth = 120;
                idWidth = flexible - nameWidth;
            }
            if (idWidth < 70)
            {
                idWidth = 70;
                nameWidth = flexible - idWidth;
            }
            if (nameWidth < 110)
                nameWidth = 110;

            mColEnabled.Width = enabledWidth;
            mColName.Width = nameWidth;
            mColVersion.Width = versionWidth;
            mColAuthor.Width = authorWidth;
            mColModId.Width = idWidth;
            mColDependencies.Width = dependenciesWidth;
            mColStatus.Width = statusWidth;
        }

        private static string DisplayOrDash(string value)
        {
            return string.IsNullOrWhiteSpace(value) ? "—" : value;
        }

        private static string BuildDependencySummary(ModInfo info)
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

        private static string BuildDependencyText(ModInfo info)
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

        private static string BuildIssueText(ModInfo info)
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

        private static bool HasErrorIssue(ModInfo info)
        {
            foreach (ModIssue issue in info.Issues)
            {
                if (issue.IsError)
                    return true;
            }

            return false;
        }

        private static string BuildDescriptionText(ModInfo info)
        {
            if (info.LoadFailed)
                return info.ModDescription;
            if (string.IsNullOrWhiteSpace(info.ModDescription))
                return "（该 Mod 没有提供描述）";

            return info.ModDescription;
        }

        private static string BuildItemToolTip(ModInfo info)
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

        #endregion

        #region 状态与详情

        private void UpdateStatus()
        {
            int total = mMods.Count;
            int enabled = 0;
            int failed = 0;
            int broken = 0;

            foreach (ModInfo info in mMods)
            {
                if (info.Enabled)
                    enabled++;
                if (info.LoadFailed)
                    failed++;
                else if (info.Issues.Count > 0)
                    broken++;
            }

            int visible = GetVisibleSortedMods().Count;

            string text;
            if (string.IsNullOrEmpty(mGameDirectory))
            {
                text = "未选择游戏目录";
            }
            else if (!Directory.Exists(ModsDirectoryPath))
            {
                text = "未找到 mods 文件夹";
            }
            else if (total == 0)
            {
                text = "mods 文件夹中没有 Mod";
            }
            else
            {
                text = string.Format("已启用 {0} / 共 {1} 个 Mod", enabled, total);
                if (broken > 0)
                    text += "，依赖异常 " + broken + " 个";
                if (failed > 0)
                    text += "，读取失败 " + failed + " 个";
                if (visible != total)
                    text += "（筛选显示 " + visible + " 个）";
            }

            if (mLaunching)
                text = "游戏运行中 · " + text;

            mStatusLabel.Text = text;
        }

        private void UpdateDetail()
        {
            ModInfo info = GetSelectedMod();
            if (info == null)
            {
                SetDetailPlaceholder();
                return;
            }

            mDetailName.Text = info.LoadFailed ? "读取失败" : DisplayOrDash(info.ModName);
            mDetailVersion.Text = info.LoadFailed ? "—" : DisplayOrDash(info.ModVersion);
            mDetailAuthor.Text = info.LoadFailed ? "—" : DisplayOrDash(info.ModAuthor);
            mDetailId.Text = info.LoadFailed ? "—" : DisplayOrDash(info.ModId);
            mDetailFolder.Text = @"mods\" + info.FolderName;
            mDetailDll.Text = info.DllPath;
            mDetailState.Text = info.LoadFailed ? "读取失败" : (info.Enabled ? "已启用" : "已禁用");
            mDetailState.ForeColor = info.StatusColor;

            mDetailDependencies.Text = BuildDependencyText(info);
            mDetailIssues.Text = BuildIssueText(info);

            if (info.LoadFailed || HasErrorIssue(info))
                mDetailIssues.ForeColor = Color.Firebrick;
            else if (info.Issues.Count > 0)
                mDetailIssues.ForeColor = Color.FromArgb(150, 80, 0);
            else
                mDetailIssues.ForeColor = Color.FromArgb(0, 110, 60);

            mDetailDescription.Text = BuildDescriptionText(info);

            mToolTip.SetToolTip(mDetailName, mDetailName.Text);
            mToolTip.SetToolTip(mDetailVersion, mDetailVersion.Text);
            mToolTip.SetToolTip(mDetailAuthor, mDetailAuthor.Text);
            mToolTip.SetToolTip(mDetailId, mDetailId.Text);
            mToolTip.SetToolTip(mDetailFolder, Path.GetDirectoryName(info.DllPath));
            mToolTip.SetToolTip(mDetailDll, info.DllPath);
            mToolTip.SetToolTip(mDetailState, mDetailState.Text);
            mToolTip.SetToolTip(mDetailDependencies, mDetailDependencies.Text);
            mToolTip.SetToolTip(mDetailIssues, mDetailIssues.Text);
            mToolTip.SetToolTip(mDetailDescription, Shorten(mDetailDescription.Text, 400));

            UpdateActionStates();
        }

        private void SetDetailPlaceholder()
        {
            mDetailName.Text = "—";
            mDetailVersion.Text = "—";
            mDetailAuthor.Text = "—";
            mDetailId.Text = "—";
            mDetailFolder.Text = "—";
            mDetailDll.Text = "—";
            mDetailState.Text = "—";
            mDetailState.ForeColor = SystemColors.GrayText;
            mDetailDependencies.Text = "—";
            mDetailIssues.Text = "请在上方列表中选择一个 Mod。";
            mDetailIssues.ForeColor = SystemColors.GrayText;
            mDetailDescription.Text = "选中列表中的 Mod 后，这里会显示名称、版本、作者、Mod ID、依赖、文件路径和描述。";

            mToolTip.SetToolTip(mDetailName, string.Empty);
            mToolTip.SetToolTip(mDetailVersion, string.Empty);
            mToolTip.SetToolTip(mDetailAuthor, string.Empty);
            mToolTip.SetToolTip(mDetailId, string.Empty);
            mToolTip.SetToolTip(mDetailFolder, string.Empty);
            mToolTip.SetToolTip(mDetailDll, string.Empty);
            mToolTip.SetToolTip(mDetailState, string.Empty);
            mToolTip.SetToolTip(mDetailDependencies, string.Empty);
            mToolTip.SetToolTip(mDetailIssues, string.Empty);
            mToolTip.SetToolTip(mDetailDescription, string.Empty);

            mDetailOpenFolderButton.Enabled = false;
            mDetailCopyIdButton.Enabled = false;
            mDetailCopyPathButton.Enabled = false;
        }

        private void UpdateActionStates()
        {
            bool hasGameDirectory = !string.IsNullOrEmpty(mGameDirectory);
            bool canLaunch = !mLaunching &&
                             hasGameDirectory &&
                             HasGameExecutable(mGameDirectory) &&
                             File.Exists(LoaderDllPath) &&
                             File.Exists(InjectorDllPath) &&
                             Directory.Exists(ModsDirectoryPath);

            mButtonLaunch.Enabled = canLaunch;
            if (!mLaunching)
                mButtonLaunch.Text = "启动游戏";

            mBrowseGameButton.Enabled = !mLaunching;
            mAutoDetectButton.Enabled = !mLaunching;
            mGamePathBox.ReadOnly = mLaunching;

            bool canEditMods = !mLaunching && hasGameDirectory && mMods.Count > 0;
            mButtonToggleSelected.Enabled = canEditMods;
            mButtonEnableAll.Enabled = canEditMods;
            mButtonDisableAll.Enabled = canEditMods;
            mButtonRefresh.Enabled = !mLaunching && hasGameDirectory;

            mModList.Enabled = !mLaunching;
            mSearchBox.Enabled = !mLaunching;
            mFilterIssueCheck.Enabled = !mLaunching;

            mOpenModsFolderButton.Enabled = hasGameDirectory;
            mOpenGameFolderButton.Enabled = hasGameDirectory;
            mOpenDisableFileButton.Enabled = hasGameDirectory;

            ModInfo selected = GetSelectedMod();
            bool hasSelection = selected != null;
            mDetailOpenFolderButton.Enabled = hasSelection;
            mDetailCopyIdButton.Enabled = hasSelection;
            mDetailCopyPathButton.Enabled = hasSelection;

            mToolTip.SetToolTip(mButtonLaunch, canLaunch ? "启动 PlantsVsZombies.exe 并注入 " + LoaderDllName
                                                                  : BuildLaunchDisabledReason());
        }

        private string BuildLaunchDisabledReason()
        {
            if (mLaunching)
                return "游戏正在运行，等待它退出";
            if (string.IsNullOrEmpty(mGameDirectory))
                return "请先选择游戏目录";
            if (!HasGameExecutable(mGameDirectory))
                return "游戏目录中缺少 " + GameExeName;
            if (!File.Exists(LoaderDllPath))
                return "游戏目录中缺少 " + LoaderDllName;
            if (!File.Exists(InjectorDllPath))
                return "游戏目录中缺少 " + InjectorDllName;
            if (!Directory.Exists(ModsDirectoryPath))
                return "游戏目录中缺少 mods 文件夹";

            return "启动游戏并注入加载器";
        }

        #endregion

        #region 启用 / 禁用

        private void ToggleSelectedMod()
        {
            if (mLaunching || mUpdatingList)
                return;

            ModInfo info = GetSelectedMod();
            if (info == null)
                return;

            SetModEnabled(info, !info.Enabled);

            if (info.ListItem != null)
            {
                info.ListItem.Selected = true;
                info.ListItem.Focused = true;
            }
        }

        private bool SetModEnabled(ModInfo info, bool enabled)
        {
            if (info == null || mLaunching)
                return false;
            if (info.Enabled == enabled)
                return true;

            bool previous = info.Enabled;
            info.Enabled = enabled;

            if (enabled)
                mDisabledMods.Remove(info.FolderName);
            else
                mDisabledMods.Add(info.FolderName);

            if (!SaveDisabledMods())
            {
                info.Enabled = previous;
                if (previous)
                    mDisabledMods.Remove(info.FolderName);
                else
                    mDisabledMods.Add(info.FolderName);

                RefreshVisibleItemTexts();
                return false;
            }

            RecomputeDependencyStates();
            if (mFilterIssueCheck.Checked)
                RebuildModListItems(info.FolderName);
            else
                RefreshVisibleItemTexts();

            UpdateStatus();
            UpdateDetail();
            UpdateActionStates();
            return true;
        }

        private void SetAllMods(bool enabled)
        {
            if (mLaunching || mUpdatingList || mMods.Count == 0)
                return;

            bool changed = false;
            foreach (ModInfo info in mMods)
            {
                if (info.Enabled != enabled)
                    changed = true;
            }

            if (!changed)
                return;

            SortedSet<string> previousDisabled =
                new SortedSet<string>(mDisabledMods, StringComparer.OrdinalIgnoreCase);

            foreach (ModInfo info in mMods)
            {
                info.Enabled = enabled;
                if (enabled)
                    mDisabledMods.Remove(info.FolderName);
                else
                    mDisabledMods.Add(info.FolderName);
            }

            if (!SaveDisabledMods())
            {
                mDisabledMods = previousDisabled;
                foreach (ModInfo info in mMods)
                    info.Enabled = !mDisabledMods.Contains(info.FolderName);
            }

            RecomputeDependencyStates();
            if (mFilterIssueCheck.Checked)
                RebuildModListItems(GetSelectedFolderName());
            else
                RefreshVisibleItemTexts();

            UpdateStatus();
            UpdateDetail();
            UpdateActionStates();
        }

        private void RefreshVisibleItemTexts()
        {
            bool previous = mUpdatingList;
            mUpdatingList = true;
            try
            {
                foreach (ListViewItem item in mModList.Items)
                {
                    ModInfo info = item.Tag as ModInfo;
                    if (info == null || info.ListItem != item)
                        continue;

                    ApplyItemAppearanceCore(item, info);
                    if (item.Checked != info.Enabled)
                        item.Checked = info.Enabled;
                }
            }
            finally
            {
                mUpdatingList = previous;
            }
        }

        private static void ApplyItemAppearanceCore(ListViewItem item, ModInfo info)
        {
            if (item.SubItems.Count < 7)
                return;

            item.Text = info.Enabled ? "启用" : "禁用";
            item.SubItems[1].Text = info.LoadFailed ? "读取失败" : info.DisplayName;
            item.SubItems[2].Text = info.LoadFailed ? "—" : DisplayOrDash(info.ModVersion);
            item.SubItems[3].Text = info.LoadFailed ? "—" : DisplayOrDash(info.ModAuthor);
            item.SubItems[4].Text = info.LoadFailed ? "—" : DisplayOrDash(info.ModId);
            item.SubItems[5].Text = BuildDependencySummary(info);
            item.SubItems[6].Text = info.StatusText;
            item.ForeColor = info.StatusColor;
            item.ToolTipText = BuildItemToolTip(info);
        }

        private void mButtonToggleSelected_Click(object sender, EventArgs e)
        {
            ToggleSelectedMod();
        }

        private void mButtonEnableAll_Click(object sender, EventArgs e)
        {
            SetAllMods(true);
        }

        private void mButtonDisableAll_Click(object sender, EventArgs e)
        {
            SetAllMods(false);
        }

        private void mButtonRefresh_Click(object sender, EventArgs e)
        {
            ReloadMods();
        }

        private void mModList_ItemChecked(object sender, ItemCheckedEventArgs e)
        {
            if (mUpdatingList || mLaunching)
                return;

            ModInfo info = e.Item.Tag as ModInfo;
            if (info == null)
                return;

            if (e.Item.Checked == info.Enabled)
            {
                ApplyItemAppearanceCore(e.Item, info);
                return;
            }

            SetModEnabled(info, e.Item.Checked);
        }

        private void mModList_SelectedIndexChanged(object sender, EventArgs e)
        {
            if (mUpdatingList)
                return;

            UpdateDetail();
            UpdateActionStates();
        }

        private void mModList_DoubleClick(object sender, EventArgs e)
        {
            if (mUpdatingList || mLaunching)
                return;

            Point location = mModList.PointToClient(Cursor.Position);
            ListViewHitTestInfo hit = mModList.HitTest(location);
            if (hit.Item == null)
                return;

            // 点在复选框上时交给 ListView 自己处理，避免双击把它又切回去。
            if ((hit.Location & ListViewHitTestLocations.StateImage) != 0)
                return;

            hit.Item.Selected = true;
            hit.Item.Focused = true;
            ModInfo info = hit.Item.Tag as ModInfo;
            if (info != null)
                SetModEnabled(info, !info.Enabled);
        }

        private void mModList_MouseDown(object sender, MouseEventArgs e)
        {
            if (e.Button != MouseButtons.Right)
                return;

            ListViewHitTestInfo hit = mModList.HitTest(e.Location);
            if (hit.Item == null)
                return;

            hit.Item.Selected = true;
            hit.Item.Focused = true;
        }

        private void mModList_ColumnClick(object sender, ColumnClickEventArgs e)
        {
            if (e.Column == mSortColumn)
                mSortAscending = !mSortAscending;
            else
            {
                mSortColumn = e.Column;
                mSortAscending = true;
            }

            UpdateSortIndicators();
            RebuildModListItems(GetSelectedFolderName());
            UpdateStatus();
        }

        private void mModList_Resize(object sender, EventArgs e)
        {
            // 在 Resize 事件里立刻改列宽时，ListView 的原生滚动条状态不会马上重算，
            // 会让已经放得下的 7 列仍挂着横向滚动条。延后到布局完成后调整即可。
            if (mColumnAdjustPosted)
                return;

            mColumnAdjustPosted = true;
            try
            {
                BeginInvoke((MethodInvoker)delegate
                {
                    mColumnAdjustPosted = false;
                    AdjustColumnWidths();
                });
            }
            catch (InvalidOperationException)
            {
                mColumnAdjustPosted = false;
                AdjustColumnWidths();
            }
        }

        private void mSearchBox_TextChanged(object sender, EventArgs e)
        {
            if (mUpdatingList)
                return;

            RebuildModListItems(GetSelectedFolderName());
            UpdateStatus();
        }

        private void mFilterIssueCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (mUpdatingList)
                return;

            RebuildModListItems(GetSelectedFolderName());
            UpdateStatus();
        }

        #endregion

        #region 启动游戏

        private bool ValidateLaunchEnvironment(out string message)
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

        private void mButtonLaunch_Click(object sender, EventArgs e)
        {
            if (mLaunching)
                return;

            string errorMessage;
            if (!ValidateLaunchEnvironment(out errorMessage))
            {
                MessageBox.Show(this, errorMessage, "无法启动",
                    MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }

            // 启动前把界面上的启用状态落盘，保证加载器读到的就是当前勾选结果。
            if (!SaveDisabledMods())
            {
                DialogResult saveResult = MessageBox.Show(this,
                    "禁用清单写入失败，游戏可能读取到旧的启用状态。\r\n\r\n仍要启动游戏吗？",
                    "禁用清单", MessageBoxButtons.YesNo, MessageBoxIcon.Warning,
                    MessageBoxDefaultButton.Button2);
                if (saveResult != DialogResult.Yes)
                    return;
            }

            List<string> problems = CollectLaunchProblems();
            if (problems.Count > 0)
            {
                StringBuilder message = new StringBuilder();
                message.AppendLine("以下已启用 Mod 的依赖存在问题：");
                message.AppendLine();

                int displayed = Math.Min(problems.Count, MaxDependencyProblemsShown);
                for (int i = 0; i < displayed; i++)
                    message.AppendLine(problems[i]);

                if (problems.Count > displayed)
                {
                    message.AppendLine("……");
                    message.AppendLine("（共 " + problems.Count + " 项问题，仅显示前 " +
                                       MaxDependencyProblemsShown + " 项）");
                }

                message.AppendLine();
                message.AppendLine("仍要启动游戏吗？缺少依赖的 Mod 可能失效，或导致加载失败。");
                message.AppendLine("选择“是”仍然启动，选择“否”返回修改。");

                DialogResult result = MessageBox.Show(this, message.ToString(), "依赖检查",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2);
                if (result != DialogResult.Yes)
                    return;
            }

            Process[] running = GetGameProcesses();
            try
            {
                if (running.Length > 0)
                {
                    DialogResult result = MessageBox.Show(this,
                        "检测到 PlantsVsZombies 进程已经在运行（PID " + running[0].Id + "）。\r\n\r\n" +
                        "是否仍要再启动一个游戏实例？",
                        "游戏已在运行", MessageBoxButtons.YesNo, MessageBoxIcon.Question,
                        MessageBoxDefaultButton.Button2);
                    if (result != DialogResult.Yes)
                        return;
                }
            }
            finally
            {
                DisposeProcesses(running);
            }

            LaunchGame();
        }

        private void LaunchGame()
        {
            mLaunchStartedAt = DateTime.Now;
            mGameProcessSeen = false;
            mMinimizedByLauncher = false;

            SetLaunchingUi(true);

            try
            {
                // 加载器与游戏都按当前工作目录定位文件。
                Directory.SetCurrentDirectory(mGameDirectory);
                SetDllDirectory(mGameDirectory);

                IntPtr injector = LoadLibrary(InjectorDllPath);
                if (injector == IntPtr.Zero)
                {
                    int errorCode = Marshal.GetLastWin32Error();
                    throw new InvalidOperationException(
                        "无法加载 " + InjectorDllName + "（错误 " + errorCode + "：" +
                        DescribeWin32Error(errorCode) + "）。");
                }

                bool started = RunGameAndInjectDll();
                if (!started)
                {
                    SetLaunchingUi(false);
                    MessageBox.Show(this,
                        "游戏启动失败！\r\n\r\n请确认：\r\n" +
                        "• 游戏目录中有 " + GameExeName + "\r\n" +
                        "• 游戏是可被该注入器识别的版本（30 中文版 1.0.0.1051）\r\n" +
                        "• 启动器是 32 位进程\r\n\r\n" +
                        "可以切换到“加载器日志”查看详细信息。",
                        "启动失败", MessageBoxButtons.OK, MessageBoxIcon.Error);
                    RefreshLogView();
                    return;
                }

                mGameMonitorTimer.Start();
                mStatusLabel.Text = "游戏运行中…";
                mStatusInfoLabel.Text = "已注入 " + LoaderDllName + "，等待游戏进程…";
            }
            catch (Exception ex)
            {
                SetLaunchingUi(false);
                MessageBox.Show(this,
                    "启动游戏时发生错误：\r\n\r\n" + ex.Message + "\r\n\r\n" +
                    "请确认 " + InjectorDllName + " 与游戏目录中的文件完整，且启动器为 32 位。",
                    "启动失败", MessageBoxButtons.OK, MessageBoxIcon.Error);
                RefreshLogView();
            }
        }

        private static string DescribeWin32Error(int errorCode)
        {
            try
            {
                return new Win32Exception(errorCode).Message;
            }
            catch
            {
                return "未知错误";
            }
        }

        private void SetLaunchingUi(bool launching)
        {
            mLaunching = launching;

            if (!launching)
                mGameMonitorTimer.Stop();

            UpdateActionStates();
            UpdateStatus();

            if (launching)
            {
                mStatusLabel.Text = "正在启动游戏…";
                mStatusInfoLabel.Text = "正在注入 " + LoaderDllName + "…";
                mButtonLaunch.Text = "运行中…";
            }

            UpdateDetail();
        }

        private static Process[] GetGameProcesses()
        {
            try
            {
                return Process.GetProcessesByName(GameProcessName);
            }
            catch
            {
                return new Process[0];
            }
        }

        private static void DisposeProcesses(Process[] processes)
        {
            if (processes == null)
                return;

            foreach (Process process in processes)
            {
                try
                {
                    process.Dispose();
                }
                catch
                {
                }
            }
        }

        private void mGameMonitorTimer_Tick(object sender, EventArgs e)
        {
            if (!mLaunching)
            {
                mGameMonitorTimer.Stop();
                return;
            }

            Process[] processes = GetGameProcesses();
            try
            {
                if (processes.Length > 0)
                {
                    if (!mGameProcessSeen)
                    {
                        mGameProcessSeen = true;
                        mStatusInfoLabel.Text = "游戏进程已启动（PID " + processes[0].Id + "）";
                    }

                    TimeSpan elapsed = DateTime.Now - mLaunchStartedAt;
                    mButtonLaunch.Text = "运行中 " + FormatShortDuration(elapsed);
                    mStatusLabel.Text = "游戏运行中（" + FormatDuration(elapsed) + "）";

                    if (mMinimizeCheck.Checked && !mMinimizedByLauncher && elapsed.TotalSeconds >= 1.5)
                    {
                        mMinimizedByLauncher = true;
                        WindowState = FormWindowState.Minimized;
                    }
                }
                else if (mGameProcessSeen)
                {
                    GameExited();
                }
                else if ((DateTime.Now - mLaunchStartedAt).TotalSeconds > GameStartTimeoutSeconds)
                {
                    mGameMonitorTimer.Stop();
                    SetLaunchingUi(false);
                    mStatusLabel.Text = "未检测到游戏进程";
                    mStatusInfoLabel.Text = "请查看加载器日志确认启动是否失败";
                    RefreshLogView();
                    MessageBox.Show(this,
                        "已调用启动器，但没有检测到 PlantsVsZombies 进程。\r\n\r\n" +
                        "游戏可能启动失败或立刻退出，请切换到“加载器日志”查看原因。",
                        "提示", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                }
            }
            finally
            {
                DisposeProcesses(processes);
            }
        }

        private void GameExited()
        {
            mGameMonitorTimer.Stop();
            TimeSpan elapsed = DateTime.Now - mLaunchStartedAt;

            SetLaunchingUi(false);
            mStatusLabel.Text = "游戏已退出（运行 " + FormatDuration(elapsed) + "）";
            mStatusInfoLabel.Text = "已恢复启动按钮，可查看加载器日志";
            RefreshLogView();

            if (mMinimizedByLauncher)
            {
                mMinimizedByLauncher = false;
                if (WindowState == FormWindowState.Minimized)
                    WindowState = FormWindowState.Normal;
                Activate();
            }
        }

        private static string FormatShortDuration(TimeSpan duration)
        {
            int totalSeconds = (int)Math.Floor(duration.TotalSeconds);
            int minutes = totalSeconds / 60;
            int seconds = totalSeconds % 60;
            return string.Format("{0:00}:{1:00}", minutes, seconds);
        }

        private static string FormatDuration(TimeSpan duration)
        {
            if (duration.TotalSeconds < 1)
                return "不到 1 秒";

            int totalSeconds = (int)Math.Floor(duration.TotalSeconds);
            int hours = totalSeconds / 3600;
            int minutes = (totalSeconds % 3600) / 60;
            int seconds = totalSeconds % 60;

            if (hours > 0)
                return string.Format("{0} 小时 {1} 分 {2} 秒", hours, minutes, seconds);
            if (minutes > 0)
                return string.Format("{0} 分 {1} 秒", minutes, seconds);

            return string.Format("{0} 秒", seconds);
        }

        #endregion

        #region 日志

        private void RefreshLogView()
        {
            if (string.IsNullOrEmpty(mGameDirectory))
            {
                mLogPathLabel.Text = "日志：未选择游戏目录";
                mLogTextBox.Text = "请先选择游戏目录。";
                mLogFooterLabel.Text = "加载器日志位于游戏目录中的 " + LogFileName + "。";
                return;
            }

            string path = LogFilePath;
            mToolTip.SetToolTip(mLogPathLabel, path);
            mToolTip.SetToolTip(mLogTextBox, path);
            if (!File.Exists(path))
            {
                mLogPathLabel.Text = "日志：" + LogFileName + "（尚未生成）";
                mLogTextBox.Text = "尚未找到日志文件：" + Environment.NewLine + path +
                                   Environment.NewLine + Environment.NewLine +
                                   "启动一次游戏后，加载器会在这个位置写入日志。";
                mLogFooterLabel.Text = "加载器日志位于游戏目录中的 " + LogFileName + "。";
                return;
            }

            try
            {
                FileInfo fileInfo = new FileInfo(path);
                mLogTextBox.Text = ReadLogTail(path, MaxLogBytes);
                mLogTextBox.SelectionStart = mLogTextBox.TextLength;
                mLogTextBox.ScrollToCaret();

                mLogPathLabel.Text = "日志：" + LogFileName + " · " +
                                     FormatFileSize(fileInfo.Length) + " · " +
                                     fileInfo.LastWriteTime.ToString("MM-dd HH:mm:ss");
                mLogFooterLabel.Text = "这里显示日志末尾 " + FormatFileSize(MaxLogBytes) +
                                       "，完整内容请点“打开日志文件”。";
            }
            catch (Exception ex)
            {
                mLogTextBox.Text = "读取日志失败：" + ex.Message;
                mLogFooterLabel.Text = path;
            }
        }

        private static string ReadLogTail(string path, int maxBytes)
        {
            using (FileStream stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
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

        private static string FormatFileSize(long bytes)
        {
            if (bytes < 1024)
                return bytes + " B";
            if (bytes < 1024 * 1024)
                return string.Format("{0:0.0} KB", bytes / 1024.0);

            return string.Format("{0:0.0} MB", bytes / (1024.0 * 1024.0));
        }

        private void mLogRefreshButton_Click(object sender, EventArgs e)
        {
            RefreshLogView();
            mStatusInfoLabel.Text = "日志已刷新 " + DateTime.Now.ToString("HH:mm:ss");
        }

        private void mLogOpenButton_Click(object sender, EventArgs e)
        {
            string path = LogFilePath;
            if (string.IsNullOrEmpty(path) || !File.Exists(path))
            {
                MessageBox.Show(this, "日志文件还不存在：\r\n" + path,
                    "打开日志", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            OpenFileWithShell(path);
        }

        private void mDetailTabs_SelectedIndexChanged(object sender, EventArgs e)
        {
            if (mDetailTabs.SelectedTab == mLogPage)
                RefreshLogView();
        }

        #endregion

        #region 外部打开 / 复制 / 菜单

        private void OpenSelectedModFolder()
        {
            ModInfo info = GetSelectedMod();
            if (info == null)
                return;

            string folder = Path.GetDirectoryName(info.DllPath);
            OpenDirectoryInExplorer(folder);
        }

        private void OpenDirectoryInExplorer(string directory)
        {
            if (string.IsNullOrEmpty(directory) || !Directory.Exists(directory))
            {
                MessageBox.Show(this, "目录不存在：\r\n" + directory,
                    "打开目录", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            try
            {
                Process.Start(new ProcessStartInfo
                {
                    FileName = "explorer.exe",
                    Arguments = "\"" + directory + "\"",
                    UseShellExecute = true
                });
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "无法打开目录：\r\n" + ex.Message,
                    "打开目录", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void OpenFileWithShell(string path)
        {
            if (string.IsNullOrEmpty(path) || !File.Exists(path))
            {
                MessageBox.Show(this, "文件不存在：\r\n" + path,
                    "打开文件", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            try
            {
                Process.Start(new ProcessStartInfo
                {
                    FileName = path,
                    UseShellExecute = true
                });
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "无法打开文件：\r\n" + ex.Message,
                    "打开文件", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void CopyToClipboard(string text, string label)
        {
            if (string.IsNullOrEmpty(text))
            {
                mStatusInfoLabel.Text = "没有可复制的" + label;
                return;
            }

            try
            {
                Clipboard.SetText(text);
                mStatusInfoLabel.Text = "已复制" + label + "：" + Shorten(text, 80);
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "复制到剪贴板失败：\r\n" + ex.Message,
                    "复制", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void mOpenModsFolderButton_Click(object sender, EventArgs e)
        {
            OpenDirectoryInExplorer(ModsDirectoryPath);
        }

        private void mOpenGameFolderButton_Click(object sender, EventArgs e)
        {
            OpenDirectoryInExplorer(mGameDirectory);
        }

        private void mOpenDisableFileButton_Click(object sender, EventArgs e)
        {
            if (string.IsNullOrEmpty(mGameDirectory))
                return;

            EnsureDisableFile();
            string path = DisableModsFilePath;
            if (!File.Exists(path))
            {
                MessageBox.Show(this, "禁用清单还不存在：\r\n" + path,
                    "禁用清单", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            OpenFileWithShell(path);
            mStatusInfoLabel.Text = "每行一个 Mod 文件夹名；编辑后请点“刷新”";
        }

        private void mDetailOpenFolderButton_Click(object sender, EventArgs e)
        {
            OpenSelectedModFolder();
        }

        private void mDetailCopyIdButton_Click(object sender, EventArgs e)
        {
            ModInfo info = GetSelectedMod();
            if (info == null)
                return;

            CopyToClipboard(info.ModId, " Mod ID");
        }

        private void mDetailCopyPathButton_Click(object sender, EventArgs e)
        {
            ModInfo info = GetSelectedMod();
            if (info == null)
                return;

            CopyToClipboard(info.DllPath, " DLL 路径");
        }

        private void mModMenu_Opening(object sender, System.ComponentModel.CancelEventArgs e)
        {
            ModInfo info = GetSelectedMod();
            if (info == null)
            {
                e.Cancel = true;
                return;
            }

            mMenuToggle.Enabled = !mLaunching;
            mMenuToggle.Text = info.Enabled ? "禁用该 Mod" : "启用该 Mod";
            mMenuOpenFolder.Enabled = true;
            mMenuCopyId.Enabled = !string.IsNullOrEmpty(info.ModId);
            mMenuCopyPath.Enabled = true;
        }

        private void mMenuToggle_Click(object sender, EventArgs e)
        {
            ToggleSelectedMod();
        }

        private void mMenuOpenFolder_Click(object sender, EventArgs e)
        {
            OpenSelectedModFolder();
        }

        private void mMenuCopyId_Click(object sender, EventArgs e)
        {
            ModInfo info = GetSelectedMod();
            if (info == null)
                return;

            CopyToClipboard(info.ModId, " Mod ID");
        }

        private void mMenuCopyPath_Click(object sender, EventArgs e)
        {
            ModInfo info = GetSelectedMod();
            if (info == null)
                return;

            CopyToClipboard(info.DllPath, " DLL 路径");
        }

        #endregion

        #region 界面辅助

        private void ApplyToolTips()
        {
            mToolTip.SetToolTip(mGamePathBox, "当前游戏目录。修改后按回车生效，按 Esc 取消。");
            mToolTip.SetToolTip(mBrowseGameButton, "选择包含 " + GameExeName + " 的游戏目录");
            mToolTip.SetToolTip(mAutoDetectButton,
                "从当前目录、启动器目录及其上级目录、已保存的设置中自动查找游戏目录");
            mToolTip.SetToolTip(mSearchBox, "按名称、Mod ID、作者、版本或文件夹名筛选（Ctrl+F）");
            mToolTip.SetToolTip(mFilterIssueCheck, "只显示读取失败或依赖有问题的 Mod");
            mToolTip.SetToolTip(mButtonToggleSelected,
                "切换选中 Mod 的启用状态（也可以双击、按空格或使用右键菜单）");
            mToolTip.SetToolTip(mButtonEnableAll, "启用所有 Mod，并立即写回禁用清单");
            mToolTip.SetToolTip(mButtonDisableAll, "禁用所有 Mod，并立即写回禁用清单");
            mToolTip.SetToolTip(mButtonRefresh, "重新扫描 mods 文件夹并读取 Mod DLL 信息（F5）");
            mToolTip.SetToolTip(mMinimizeCheck, "启动游戏后最小化本窗口，游戏退出后自动恢复");
            mToolTip.SetToolTip(mOpenModsFolderButton, "在资源管理器中打开 mods 文件夹");
            mToolTip.SetToolTip(mOpenGameFolderButton, "在资源管理器中打开游戏目录");
            mToolTip.SetToolTip(mOpenDisableFileButton,
                "打开 " + DisableModsFileName + "（每行一个 Mod 文件夹名）");
            mToolTip.SetToolTip(mDetailOpenFolderButton, "在资源管理器中打开该 Mod 的文件夹");
            mToolTip.SetToolTip(mDetailCopyIdButton, "复制该 Mod 的 Mod ID");
            mToolTip.SetToolTip(mDetailCopyPathButton, "复制该 Mod 的 DLL 完整路径");
            mToolTip.SetToolTip(mLogRefreshButton, "重新读取加载器日志末尾");
            mToolTip.SetToolTip(mLogOpenButton, "用系统默认程序打开完整日志文件");
        }

        private void ApplyCueBanners()
        {
            try
            {
                SendMessage(mSearchBox.Handle, EmSetCueBanner, (IntPtr)1,
                    "搜索名称 / Mod ID / 作者 / 版本 / 文件夹");
                SendMessage(mGamePathBox.Handle, EmSetCueBanner, (IntPtr)1,
                    "游戏目录（包含 " + GameExeName + "）");
            }
            catch
            {
            }
        }

        private void ApplyListViewStyles()
        {
            try
            {
                IntPtr style = (IntPtr)(LvsExDoubleBuffer | LvsExFullRowSelect);
                SendMessage(mModList.Handle, LvmSetExtendedListViewStyle, style, style);
            }
            catch
            {
            }
        }

        #endregion
    }
}
