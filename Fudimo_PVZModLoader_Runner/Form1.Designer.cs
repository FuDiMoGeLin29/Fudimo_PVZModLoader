namespace Fudimo_PVZModLoader_Runner
{
    partial class Form1
    {
        /// <summary>
        /// 必需的设计器变量。
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// 清理所有正在使用的资源。
        /// </summary>
        /// <param name="disposing">如果应释放托管资源，为 true；否则为 false。</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows 窗体设计器生成的代码

        /// <summary>
        /// 设计器支持所需的方法 - 不要修改
        /// 使用代码编辑器修改此方法的内容。
        /// </summary>
        private void InitializeComponent()
        {
            this.components = new System.ComponentModel.Container();
            this.mRootLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mHeaderLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mAppTitleLabel = new System.Windows.Forms.Label();
            this.mStatusLabel = new System.Windows.Forms.Label();
            this.mGamePathLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mGamePathTitleLabel = new System.Windows.Forms.Label();
            this.mGamePathBox = new System.Windows.Forms.TextBox();
            this.mBrowseGameButton = new System.Windows.Forms.Button();
            this.mAutoDetectButton = new System.Windows.Forms.Button();
            this.mMainSplit = new System.Windows.Forms.SplitContainer();
            this.mListPanelLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mFilterLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mFilterTitleLabel = new System.Windows.Forms.Label();
            this.mSearchBox = new System.Windows.Forms.TextBox();
            this.mFilterIssueCheck = new System.Windows.Forms.CheckBox();
            this.mModList = new System.Windows.Forms.ListView();
            this.mColEnabled = new System.Windows.Forms.ColumnHeader();
            this.mColName = new System.Windows.Forms.ColumnHeader();
            this.mColVersion = new System.Windows.Forms.ColumnHeader();
            this.mColAuthor = new System.Windows.Forms.ColumnHeader();
            this.mColModId = new System.Windows.Forms.ColumnHeader();
            this.mColDependencies = new System.Windows.Forms.ColumnHeader();
            this.mColStatus = new System.Windows.Forms.ColumnHeader();
            this.mListButtonsLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mButtonToggleSelected = new System.Windows.Forms.Button();
            this.mButtonEnableAll = new System.Windows.Forms.Button();
            this.mButtonDisableAll = new System.Windows.Forms.Button();
            this.mButtonRefresh = new System.Windows.Forms.Button();
            this.mDetailTabs = new System.Windows.Forms.TabControl();
            this.mDetailPage = new System.Windows.Forms.TabPage();
            this.mDetailScroll = new System.Windows.Forms.Panel();
            this.mDetailLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mDetailNameTitle = new System.Windows.Forms.Label();
            this.mDetailName = new System.Windows.Forms.Label();
            this.mDetailVersionTitle = new System.Windows.Forms.Label();
            this.mDetailVersion = new System.Windows.Forms.Label();
            this.mDetailAuthorTitle = new System.Windows.Forms.Label();
            this.mDetailAuthor = new System.Windows.Forms.Label();
            this.mDetailIdTitle = new System.Windows.Forms.Label();
            this.mDetailId = new System.Windows.Forms.Label();
            this.mDetailFolderTitle = new System.Windows.Forms.Label();
            this.mDetailFolder = new System.Windows.Forms.Label();
            this.mDetailDllTitle = new System.Windows.Forms.Label();
            this.mDetailDll = new System.Windows.Forms.Label();
            this.mDetailStateTitle = new System.Windows.Forms.Label();
            this.mDetailState = new System.Windows.Forms.Label();
            this.mDetailDepsTitle = new System.Windows.Forms.Label();
            this.mDetailDependencies = new System.Windows.Forms.TextBox();
            this.mDetailIssuesTitle = new System.Windows.Forms.Label();
            this.mDetailIssues = new System.Windows.Forms.TextBox();
            this.mDetailDescriptionTitle = new System.Windows.Forms.Label();
            this.mDetailDescription = new System.Windows.Forms.TextBox();
            this.mDetailActions = new System.Windows.Forms.FlowLayoutPanel();
            this.mDetailOpenFolderButton = new System.Windows.Forms.Button();
            this.mDetailCopyIdButton = new System.Windows.Forms.Button();
            this.mDetailCopyPathButton = new System.Windows.Forms.Button();
            this.mLogPage = new System.Windows.Forms.TabPage();
            this.mLogLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mLogToolbar = new System.Windows.Forms.TableLayoutPanel();
            this.mLogPathLabel = new System.Windows.Forms.Label();
            this.mLogRefreshButton = new System.Windows.Forms.Button();
            this.mLogOpenButton = new System.Windows.Forms.Button();
            this.mLogTextBox = new System.Windows.Forms.TextBox();
            this.mLogFooterLabel = new System.Windows.Forms.Label();
            this.mBottomLayout = new System.Windows.Forms.TableLayoutPanel();
            this.mLeftActions = new System.Windows.Forms.FlowLayoutPanel();
            this.mOpenModsFolderButton = new System.Windows.Forms.Button();
            this.mOpenGameFolderButton = new System.Windows.Forms.Button();
            this.mOpenDisableFileButton = new System.Windows.Forms.Button();
            this.mRightActions = new System.Windows.Forms.TableLayoutPanel();
            this.mMinimizeCheck = new System.Windows.Forms.CheckBox();
            this.mButtonLaunch = new System.Windows.Forms.Button();
            this.mStatusStrip = new System.Windows.Forms.StatusStrip();
            this.mStatusGameLabel = new System.Windows.Forms.ToolStripStatusLabel();
            this.mStatusInfoLabel = new System.Windows.Forms.ToolStripStatusLabel();
            this.mToolTip = new System.Windows.Forms.ToolTip(this.components);
            this.mGameMonitorTimer = new System.Windows.Forms.Timer(this.components);
            this.mModMenu = new System.Windows.Forms.ContextMenuStrip(this.components);
            this.mMenuToggle = new System.Windows.Forms.ToolStripMenuItem();
            this.mMenuOpenFolder = new System.Windows.Forms.ToolStripMenuItem();
            this.mMenuSeparator = new System.Windows.Forms.ToolStripSeparator();
            this.mMenuCopyId = new System.Windows.Forms.ToolStripMenuItem();
            this.mMenuCopyPath = new System.Windows.Forms.ToolStripMenuItem();
            this.mRootLayout.SuspendLayout();
            this.mHeaderLayout.SuspendLayout();
            this.mGamePathLayout.SuspendLayout();
            ((System.ComponentModel.ISupportInitialize)(this.mMainSplit)).BeginInit();
            this.mMainSplit.Panel1.SuspendLayout();
            this.mMainSplit.Panel2.SuspendLayout();
            this.mMainSplit.SuspendLayout();
            this.mListPanelLayout.SuspendLayout();
            this.mFilterLayout.SuspendLayout();
            this.mListButtonsLayout.SuspendLayout();
            this.mDetailTabs.SuspendLayout();
            this.mDetailPage.SuspendLayout();
            this.mDetailScroll.SuspendLayout();
            this.mDetailLayout.SuspendLayout();
            this.mDetailActions.SuspendLayout();
            this.mLogPage.SuspendLayout();
            this.mLogLayout.SuspendLayout();
            this.mLogToolbar.SuspendLayout();
            this.mBottomLayout.SuspendLayout();
            this.mLeftActions.SuspendLayout();
            this.mRightActions.SuspendLayout();
            this.mStatusStrip.SuspendLayout();
            this.mModMenu.SuspendLayout();
            this.SuspendLayout();
            // 
            // mRootLayout
            // 
            this.mRootLayout.ColumnCount = 1;
            this.mRootLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mRootLayout.Controls.Add(this.mHeaderLayout, 0, 0);
            this.mRootLayout.Controls.Add(this.mGamePathLayout, 0, 1);
            this.mRootLayout.Controls.Add(this.mMainSplit, 0, 2);
            this.mRootLayout.Controls.Add(this.mBottomLayout, 0, 3);
            this.mRootLayout.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mRootLayout.Location = new System.Drawing.Point(0, 0);
            this.mRootLayout.Margin = new System.Windows.Forms.Padding(0);
            this.mRootLayout.Name = "mRootLayout";
            this.mRootLayout.Padding = new System.Windows.Forms.Padding(12, 10, 12, 8);
            this.mRootLayout.RowCount = 4;
            this.mRootLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 34F));
            this.mRootLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 34F));
            this.mRootLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mRootLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 56F));
            this.mRootLayout.Size = new System.Drawing.Size(1120, 708);
            this.mRootLayout.TabIndex = 0;
            // 
            // mHeaderLayout
            // 
            this.mHeaderLayout.ColumnCount = 2;
            this.mHeaderLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mHeaderLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 360F));
            this.mHeaderLayout.Controls.Add(this.mAppTitleLabel, 0, 0);
            this.mHeaderLayout.Controls.Add(this.mStatusLabel, 1, 0);
            this.mHeaderLayout.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mHeaderLayout.Location = new System.Drawing.Point(12, 10);
            this.mHeaderLayout.Margin = new System.Windows.Forms.Padding(0, 0, 0, 4);
            this.mHeaderLayout.Name = "mHeaderLayout";
            this.mHeaderLayout.RowCount = 1;
            this.mHeaderLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mHeaderLayout.Size = new System.Drawing.Size(1096, 30);
            this.mHeaderLayout.TabIndex = 0;
            // 
            // mAppTitleLabel
            // 
            this.mAppTitleLabel.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mAppTitleLabel.Font = new System.Drawing.Font("Microsoft YaHei UI", 12F, System.Drawing.FontStyle.Bold);
            this.mAppTitleLabel.Location = new System.Drawing.Point(0, 0);
            this.mAppTitleLabel.Margin = new System.Windows.Forms.Padding(0);
            this.mAppTitleLabel.Name = "mAppTitleLabel";
            this.mAppTitleLabel.Size = new System.Drawing.Size(736, 30);
            this.mAppTitleLabel.TabIndex = 0;
            this.mAppTitleLabel.Text = "Fudimo PVZ Mod 管理器";
            this.mAppTitleLabel.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mStatusLabel
            // 
            this.mStatusLabel.AutoEllipsis = true;
            this.mStatusLabel.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mStatusLabel.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mStatusLabel.Location = new System.Drawing.Point(736, 0);
            this.mStatusLabel.Margin = new System.Windows.Forms.Padding(0);
            this.mStatusLabel.Name = "mStatusLabel";
            this.mStatusLabel.Size = new System.Drawing.Size(360, 30);
            this.mStatusLabel.TabIndex = 1;
            this.mStatusLabel.Text = "已启用 0 / 共 0 个 Mod";
            this.mStatusLabel.TextAlign = System.Drawing.ContentAlignment.MiddleRight;
            // 
            // mGamePathLayout
            // 
            this.mGamePathLayout.ColumnCount = 4;
            this.mGamePathLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 66F));
            this.mGamePathLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mGamePathLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 72F));
            this.mGamePathLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 92F));
            this.mGamePathLayout.Controls.Add(this.mGamePathTitleLabel, 0, 0);
            this.mGamePathLayout.Controls.Add(this.mGamePathBox, 1, 0);
            this.mGamePathLayout.Controls.Add(this.mBrowseGameButton, 2, 0);
            this.mGamePathLayout.Controls.Add(this.mAutoDetectButton, 3, 0);
            this.mGamePathLayout.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mGamePathLayout.Location = new System.Drawing.Point(12, 44);
            this.mGamePathLayout.Margin = new System.Windows.Forms.Padding(0, 0, 0, 6);
            this.mGamePathLayout.Name = "mGamePathLayout";
            this.mGamePathLayout.RowCount = 1;
            this.mGamePathLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mGamePathLayout.Size = new System.Drawing.Size(1096, 28);
            this.mGamePathLayout.TabIndex = 1;
            // 
            // mGamePathTitleLabel
            // 
            this.mGamePathTitleLabel.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mGamePathTitleLabel.Location = new System.Drawing.Point(0, 0);
            this.mGamePathTitleLabel.Margin = new System.Windows.Forms.Padding(0, 0, 4, 0);
            this.mGamePathTitleLabel.Name = "mGamePathTitleLabel";
            this.mGamePathTitleLabel.Size = new System.Drawing.Size(62, 28);
            this.mGamePathTitleLabel.TabIndex = 0;
            this.mGamePathTitleLabel.Text = "游戏目录";
            this.mGamePathTitleLabel.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mGamePathBox
            // 
            this.mGamePathBox.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mGamePathBox.Location = new System.Drawing.Point(66, 3);
            this.mGamePathBox.Margin = new System.Windows.Forms.Padding(0, 3, 6, 3);
            this.mGamePathBox.Name = "mGamePathBox";
            this.mGamePathBox.Size = new System.Drawing.Size(932, 23);
            this.mGamePathBox.TabIndex = 1;
            this.mGamePathBox.KeyDown += new System.Windows.Forms.KeyEventHandler(this.mGamePathBox_KeyDown);
            // 
            // mBrowseGameButton
            // 
            this.mBrowseGameButton.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mBrowseGameButton.Location = new System.Drawing.Point(1004, 2);
            this.mBrowseGameButton.Margin = new System.Windows.Forms.Padding(0, 2, 4, 2);
            this.mBrowseGameButton.Name = "mBrowseGameButton";
            this.mBrowseGameButton.Size = new System.Drawing.Size(68, 24);
            this.mBrowseGameButton.TabIndex = 2;
            this.mBrowseGameButton.Text = "浏览…";
            this.mBrowseGameButton.UseVisualStyleBackColor = true;
            this.mBrowseGameButton.Click += new System.EventHandler(this.mBrowseGameButton_Click);
            // 
            // mAutoDetectButton
            // 
            this.mAutoDetectButton.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mAutoDetectButton.Location = new System.Drawing.Point(1076, 2);
            this.mAutoDetectButton.Margin = new System.Windows.Forms.Padding(0, 2, 0, 2);
            this.mAutoDetectButton.Name = "mAutoDetectButton";
            this.mAutoDetectButton.Size = new System.Drawing.Size(92, 24);
            this.mAutoDetectButton.TabIndex = 3;
            this.mAutoDetectButton.Text = "自动探测";
            this.mAutoDetectButton.UseVisualStyleBackColor = true;
            this.mAutoDetectButton.Click += new System.EventHandler(this.mAutoDetectButton_Click);
            // 
            // mMainSplit
            // 
            this.mMainSplit.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mMainSplit.Location = new System.Drawing.Point(12, 78);
            this.mMainSplit.Margin = new System.Windows.Forms.Padding(0);
            this.mMainSplit.Name = "mMainSplit";
            // 
            // mMainSplit.Panel1
            // 
            this.mMainSplit.Panel1.Controls.Add(this.mListPanelLayout);
            this.mMainSplit.Panel1MinSize = 380;
            // 
            // mMainSplit.Panel2
            // 
            this.mMainSplit.Panel2.Controls.Add(this.mDetailTabs);
            this.mMainSplit.Panel2MinSize = 320;
            this.mMainSplit.Size = new System.Drawing.Size(1096, 594);
            this.mMainSplit.SplitterDistance = 660;
            this.mMainSplit.SplitterWidth = 6;
            this.mMainSplit.TabIndex = 2;
            // 
            // mListPanelLayout
            // 
            this.mListPanelLayout.ColumnCount = 1;
            this.mListPanelLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mListPanelLayout.Controls.Add(this.mFilterLayout, 0, 0);
            this.mListPanelLayout.Controls.Add(this.mModList, 0, 1);
            this.mListPanelLayout.Controls.Add(this.mListButtonsLayout, 0, 2);
            this.mListPanelLayout.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mListPanelLayout.Location = new System.Drawing.Point(0, 0);
            this.mListPanelLayout.Margin = new System.Windows.Forms.Padding(0);
            this.mListPanelLayout.Name = "mListPanelLayout";
            this.mListPanelLayout.RowCount = 3;
            this.mListPanelLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 30F));
            this.mListPanelLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mListPanelLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 50F));
            this.mListPanelLayout.Size = new System.Drawing.Size(660, 594);
            this.mListPanelLayout.TabIndex = 0;
            // 
            // mFilterLayout
            // 
            this.mFilterLayout.ColumnCount = 3;
            this.mFilterLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 46F));
            this.mFilterLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mFilterLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 150F));
            this.mFilterLayout.Controls.Add(this.mFilterTitleLabel, 0, 0);
            this.mFilterLayout.Controls.Add(this.mSearchBox, 1, 0);
            this.mFilterLayout.Controls.Add(this.mFilterIssueCheck, 2, 0);
            this.mFilterLayout.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mFilterLayout.Location = new System.Drawing.Point(0, 0);
            this.mFilterLayout.Margin = new System.Windows.Forms.Padding(0);
            this.mFilterLayout.Name = "mFilterLayout";
            this.mFilterLayout.RowCount = 1;
            this.mFilterLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mFilterLayout.Size = new System.Drawing.Size(660, 30);
            this.mFilterLayout.TabIndex = 0;
            // 
            // mFilterTitleLabel
            // 
            this.mFilterTitleLabel.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mFilterTitleLabel.Location = new System.Drawing.Point(0, 0);
            this.mFilterTitleLabel.Margin = new System.Windows.Forms.Padding(0, 0, 4, 0);
            this.mFilterTitleLabel.Name = "mFilterTitleLabel";
            this.mFilterTitleLabel.Size = new System.Drawing.Size(42, 30);
            this.mFilterTitleLabel.TabIndex = 0;
            this.mFilterTitleLabel.Text = "搜索";
            this.mFilterTitleLabel.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mSearchBox
            // 
            this.mSearchBox.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mSearchBox.Location = new System.Drawing.Point(46, 4);
            this.mSearchBox.Margin = new System.Windows.Forms.Padding(0, 4, 6, 4);
            this.mSearchBox.Name = "mSearchBox";
            this.mSearchBox.Size = new System.Drawing.Size(458, 23);
            this.mSearchBox.TabIndex = 1;
            this.mSearchBox.TextChanged += new System.EventHandler(this.mSearchBox_TextChanged);
            // 
            // mFilterIssueCheck
            // 
            this.mFilterIssueCheck.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mFilterIssueCheck.Location = new System.Drawing.Point(510, 0);
            this.mFilterIssueCheck.Margin = new System.Windows.Forms.Padding(0);
            this.mFilterIssueCheck.Name = "mFilterIssueCheck";
            this.mFilterIssueCheck.Size = new System.Drawing.Size(150, 30);
            this.mFilterIssueCheck.TabIndex = 2;
            this.mFilterIssueCheck.Text = "只看有问题的 Mod";
            this.mFilterIssueCheck.UseVisualStyleBackColor = true;
            this.mFilterIssueCheck.CheckedChanged += new System.EventHandler(this.mFilterIssueCheck_CheckedChanged);
            // 
            // mModList
            // 
            this.mModList.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle;
            this.mModList.CheckBoxes = true;
            this.mModList.Columns.AddRange(new System.Windows.Forms.ColumnHeader[] {
            this.mColEnabled,
            this.mColName,
            this.mColVersion,
            this.mColAuthor,
            this.mColModId,
            this.mColDependencies,
            this.mColStatus});
            this.mModList.ContextMenuStrip = this.mModMenu;
            this.mModList.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mModList.FullRowSelect = true;
            this.mModList.HeaderStyle = System.Windows.Forms.ColumnHeaderStyle.Clickable;
            this.mModList.HideSelection = false;
            this.mModList.Location = new System.Drawing.Point(0, 30);
            this.mModList.Margin = new System.Windows.Forms.Padding(0, 0, 0, 6);
            this.mModList.MultiSelect = false;
            this.mModList.Name = "mModList";
            this.mModList.ShowItemToolTips = true;
            this.mModList.Size = new System.Drawing.Size(660, 508);
            this.mModList.TabIndex = 1;
            this.mModList.UseCompatibleStateImageBehavior = false;
            this.mModList.View = System.Windows.Forms.View.Details;
            this.mModList.ColumnClick += new System.Windows.Forms.ColumnClickEventHandler(this.mModList_ColumnClick);
            this.mModList.ItemChecked += new System.Windows.Forms.ItemCheckedEventHandler(this.mModList_ItemChecked);
            this.mModList.SelectedIndexChanged += new System.EventHandler(this.mModList_SelectedIndexChanged);
            this.mModList.DoubleClick += new System.EventHandler(this.mModList_DoubleClick);
            this.mModList.MouseDown += new System.Windows.Forms.MouseEventHandler(this.mModList_MouseDown);
            this.mModList.Resize += new System.EventHandler(this.mModList_Resize);
            // 
            // mColEnabled
            // 
            this.mColEnabled.Text = "启用";
            this.mColEnabled.Width = 70;
            // 
            // mColName
            // 
            this.mColName.Text = "Mod 名称";
            this.mColName.Width = 220;
            // 
            // mColVersion
            // 
            this.mColVersion.Text = "版本";
            this.mColVersion.Width = 90;
            // 
            // mColAuthor
            // 
            this.mColAuthor.Text = "作者";
            this.mColAuthor.Width = 110;
            // 
            // mColModId
            // 
            this.mColModId.Text = "Mod ID";
            this.mColModId.Width = 160;
            // 
            // mColDependencies
            // 
            this.mColDependencies.Text = "依赖";
            this.mColDependencies.Width = 150;
            // 
            // mColStatus
            // 
            this.mColStatus.Text = "状态";
            this.mColStatus.Width = 100;
            // 
            // mListButtonsLayout
            // 
            this.mListButtonsLayout.ColumnCount = 4;
            this.mListButtonsLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 29F));
            this.mListButtonsLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 24F));
            this.mListButtonsLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 24F));
            this.mListButtonsLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 23F));
            this.mListButtonsLayout.Controls.Add(this.mButtonToggleSelected, 0, 0);
            this.mListButtonsLayout.Controls.Add(this.mButtonEnableAll, 1, 0);
            this.mListButtonsLayout.Controls.Add(this.mButtonDisableAll, 2, 0);
            this.mListButtonsLayout.Controls.Add(this.mButtonRefresh, 3, 0);
            this.mListButtonsLayout.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mListButtonsLayout.Location = new System.Drawing.Point(0, 544);
            this.mListButtonsLayout.Margin = new System.Windows.Forms.Padding(0);
            this.mListButtonsLayout.Name = "mListButtonsLayout";
            this.mListButtonsLayout.RowCount = 1;
            this.mListButtonsLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mListButtonsLayout.Size = new System.Drawing.Size(660, 50);
            this.mListButtonsLayout.TabIndex = 2;
            // 
            // mButtonToggleSelected
            // 
            this.mButtonToggleSelected.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mButtonToggleSelected.Location = new System.Drawing.Point(0, 7);
            this.mButtonToggleSelected.Margin = new System.Windows.Forms.Padding(0, 7, 6, 7);
            this.mButtonToggleSelected.Name = "mButtonToggleSelected";
            this.mButtonToggleSelected.Size = new System.Drawing.Size(185, 36);
            this.mButtonToggleSelected.TabIndex = 0;
            this.mButtonToggleSelected.Text = "启用/禁用选中项";
            this.mButtonToggleSelected.UseVisualStyleBackColor = true;
            this.mButtonToggleSelected.Click += new System.EventHandler(this.mButtonToggleSelected_Click);
            // 
            // mButtonEnableAll
            // 
            this.mButtonEnableAll.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mButtonEnableAll.Location = new System.Drawing.Point(191, 7);
            this.mButtonEnableAll.Margin = new System.Windows.Forms.Padding(0, 7, 6, 7);
            this.mButtonEnableAll.Name = "mButtonEnableAll";
            this.mButtonEnableAll.Size = new System.Drawing.Size(152, 36);
            this.mButtonEnableAll.TabIndex = 1;
            this.mButtonEnableAll.Text = "全部启用";
            this.mButtonEnableAll.UseVisualStyleBackColor = true;
            this.mButtonEnableAll.Click += new System.EventHandler(this.mButtonEnableAll_Click);
            // 
            // mButtonDisableAll
            // 
            this.mButtonDisableAll.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mButtonDisableAll.Location = new System.Drawing.Point(349, 7);
            this.mButtonDisableAll.Margin = new System.Windows.Forms.Padding(0, 7, 6, 7);
            this.mButtonDisableAll.Name = "mButtonDisableAll";
            this.mButtonDisableAll.Size = new System.Drawing.Size(152, 36);
            this.mButtonDisableAll.TabIndex = 2;
            this.mButtonDisableAll.Text = "全部禁用";
            this.mButtonDisableAll.UseVisualStyleBackColor = true;
            this.mButtonDisableAll.Click += new System.EventHandler(this.mButtonDisableAll_Click);
            // 
            // mButtonRefresh
            // 
            this.mButtonRefresh.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mButtonRefresh.Location = new System.Drawing.Point(507, 7);
            this.mButtonRefresh.Margin = new System.Windows.Forms.Padding(0, 7, 0, 7);
            this.mButtonRefresh.Name = "mButtonRefresh";
            this.mButtonRefresh.Size = new System.Drawing.Size(153, 36);
            this.mButtonRefresh.TabIndex = 3;
            this.mButtonRefresh.Text = "刷新";
            this.mButtonRefresh.UseVisualStyleBackColor = true;
            this.mButtonRefresh.Click += new System.EventHandler(this.mButtonRefresh_Click);
            // 
            // mDetailTabs
            // 
            this.mDetailTabs.Controls.Add(this.mDetailPage);
            this.mDetailTabs.Controls.Add(this.mLogPage);
            this.mDetailTabs.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailTabs.Location = new System.Drawing.Point(0, 0);
            this.mDetailTabs.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailTabs.Name = "mDetailTabs";
            this.mDetailTabs.SelectedIndex = 0;
            this.mDetailTabs.Size = new System.Drawing.Size(430, 594);
            this.mDetailTabs.TabIndex = 0;
            this.mDetailTabs.SelectedIndexChanged += new System.EventHandler(this.mDetailTabs_SelectedIndexChanged);
            // 
            // mDetailPage
            // 
            this.mDetailPage.Controls.Add(this.mDetailScroll);
            this.mDetailPage.Location = new System.Drawing.Point(4, 26);
            this.mDetailPage.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailPage.Name = "mDetailPage";
            this.mDetailPage.Padding = new System.Windows.Forms.Padding(0);
            this.mDetailPage.Size = new System.Drawing.Size(422, 564);
            this.mDetailPage.TabIndex = 0;
            this.mDetailPage.Text = "Mod 详情";
            this.mDetailPage.UseVisualStyleBackColor = true;
            // 
            // mDetailScroll
            // 
            this.mDetailScroll.AutoScroll = true;
            this.mDetailScroll.Controls.Add(this.mDetailLayout);
            this.mDetailScroll.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailScroll.Location = new System.Drawing.Point(0, 0);
            this.mDetailScroll.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailScroll.Name = "mDetailScroll";
            this.mDetailScroll.Padding = new System.Windows.Forms.Padding(10, 8, 10, 8);
            this.mDetailScroll.Size = new System.Drawing.Size(422, 564);
            this.mDetailScroll.TabIndex = 0;
            // 
            // mDetailLayout
            // 
            this.mDetailLayout.AutoSize = true;
            this.mDetailLayout.AutoSizeMode = System.Windows.Forms.AutoSizeMode.GrowAndShrink;
            this.mDetailLayout.ColumnCount = 2;
            this.mDetailLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 76F));
            this.mDetailLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mDetailLayout.Controls.Add(this.mDetailNameTitle, 0, 0);
            this.mDetailLayout.Controls.Add(this.mDetailName, 1, 0);
            this.mDetailLayout.Controls.Add(this.mDetailVersionTitle, 0, 1);
            this.mDetailLayout.Controls.Add(this.mDetailVersion, 1, 1);
            this.mDetailLayout.Controls.Add(this.mDetailAuthorTitle, 0, 2);
            this.mDetailLayout.Controls.Add(this.mDetailAuthor, 1, 2);
            this.mDetailLayout.Controls.Add(this.mDetailIdTitle, 0, 3);
            this.mDetailLayout.Controls.Add(this.mDetailId, 1, 3);
            this.mDetailLayout.Controls.Add(this.mDetailFolderTitle, 0, 4);
            this.mDetailLayout.Controls.Add(this.mDetailFolder, 1, 4);
            this.mDetailLayout.Controls.Add(this.mDetailDllTitle, 0, 5);
            this.mDetailLayout.Controls.Add(this.mDetailDll, 1, 5);
            this.mDetailLayout.Controls.Add(this.mDetailStateTitle, 0, 6);
            this.mDetailLayout.Controls.Add(this.mDetailState, 1, 6);
            this.mDetailLayout.Controls.Add(this.mDetailDepsTitle, 0, 7);
            this.mDetailLayout.Controls.Add(this.mDetailDependencies, 0, 8);
            this.mDetailLayout.Controls.Add(this.mDetailIssuesTitle, 0, 9);
            this.mDetailLayout.Controls.Add(this.mDetailIssues, 0, 10);
            this.mDetailLayout.Controls.Add(this.mDetailDescriptionTitle, 0, 11);
            this.mDetailLayout.Controls.Add(this.mDetailDescription, 0, 12);
            this.mDetailLayout.Controls.Add(this.mDetailActions, 0, 13);
            this.mDetailLayout.SetColumnSpan(this.mDetailDepsTitle, 2);
            this.mDetailLayout.SetColumnSpan(this.mDetailDependencies, 2);
            this.mDetailLayout.SetColumnSpan(this.mDetailIssuesTitle, 2);
            this.mDetailLayout.SetColumnSpan(this.mDetailIssues, 2);
            this.mDetailLayout.SetColumnSpan(this.mDetailDescriptionTitle, 2);
            this.mDetailLayout.SetColumnSpan(this.mDetailDescription, 2);
            this.mDetailLayout.SetColumnSpan(this.mDetailActions, 2);
            this.mDetailLayout.Dock = System.Windows.Forms.DockStyle.Top;
            this.mDetailLayout.Location = new System.Drawing.Point(10, 8);
            this.mDetailLayout.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailLayout.Name = "mDetailLayout";
            this.mDetailLayout.RowCount = 14;
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 58F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 62F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 24F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 126F));
            this.mDetailLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 34F));
            this.mDetailLayout.Size = new System.Drawing.Size(402, 540);
            this.mDetailLayout.TabIndex = 0;
            // 
            // mDetailNameTitle
            // 
            this.mDetailNameTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailNameTitle.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailNameTitle.Location = new System.Drawing.Point(0, 0);
            this.mDetailNameTitle.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailNameTitle.Name = "mDetailNameTitle";
            this.mDetailNameTitle.Size = new System.Drawing.Size(70, 24);
            this.mDetailNameTitle.TabIndex = 0;
            this.mDetailNameTitle.Text = "名称";
            this.mDetailNameTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailName
            // 
            this.mDetailName.AutoEllipsis = true;
            this.mDetailName.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailName.Location = new System.Drawing.Point(76, 0);
            this.mDetailName.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailName.Name = "mDetailName";
            this.mDetailName.Size = new System.Drawing.Size(326, 24);
            this.mDetailName.TabIndex = 1;
            this.mDetailName.Text = "—";
            this.mDetailName.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailVersionTitle
            // 
            this.mDetailVersionTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailVersionTitle.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailVersionTitle.Location = new System.Drawing.Point(0, 24);
            this.mDetailVersionTitle.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailVersionTitle.Name = "mDetailVersionTitle";
            this.mDetailVersionTitle.Size = new System.Drawing.Size(70, 24);
            this.mDetailVersionTitle.TabIndex = 2;
            this.mDetailVersionTitle.Text = "版本";
            this.mDetailVersionTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailVersion
            // 
            this.mDetailVersion.AutoEllipsis = true;
            this.mDetailVersion.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailVersion.Location = new System.Drawing.Point(76, 24);
            this.mDetailVersion.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailVersion.Name = "mDetailVersion";
            this.mDetailVersion.Size = new System.Drawing.Size(326, 24);
            this.mDetailVersion.TabIndex = 3;
            this.mDetailVersion.Text = "—";
            this.mDetailVersion.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailAuthorTitle
            // 
            this.mDetailAuthorTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailAuthorTitle.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailAuthorTitle.Location = new System.Drawing.Point(0, 48);
            this.mDetailAuthorTitle.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailAuthorTitle.Name = "mDetailAuthorTitle";
            this.mDetailAuthorTitle.Size = new System.Drawing.Size(70, 24);
            this.mDetailAuthorTitle.TabIndex = 4;
            this.mDetailAuthorTitle.Text = "作者";
            this.mDetailAuthorTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailAuthor
            // 
            this.mDetailAuthor.AutoEllipsis = true;
            this.mDetailAuthor.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailAuthor.Location = new System.Drawing.Point(76, 48);
            this.mDetailAuthor.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailAuthor.Name = "mDetailAuthor";
            this.mDetailAuthor.Size = new System.Drawing.Size(326, 24);
            this.mDetailAuthor.TabIndex = 5;
            this.mDetailAuthor.Text = "—";
            this.mDetailAuthor.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailIdTitle
            // 
            this.mDetailIdTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailIdTitle.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailIdTitle.Location = new System.Drawing.Point(0, 72);
            this.mDetailIdTitle.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailIdTitle.Name = "mDetailIdTitle";
            this.mDetailIdTitle.Size = new System.Drawing.Size(70, 24);
            this.mDetailIdTitle.TabIndex = 6;
            this.mDetailIdTitle.Text = "Mod ID";
            this.mDetailIdTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailId
            // 
            this.mDetailId.AutoEllipsis = true;
            this.mDetailId.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailId.Location = new System.Drawing.Point(76, 72);
            this.mDetailId.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailId.Name = "mDetailId";
            this.mDetailId.Size = new System.Drawing.Size(326, 24);
            this.mDetailId.TabIndex = 7;
            this.mDetailId.Text = "—";
            this.mDetailId.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailFolderTitle
            // 
            this.mDetailFolderTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailFolderTitle.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailFolderTitle.Location = new System.Drawing.Point(0, 96);
            this.mDetailFolderTitle.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailFolderTitle.Name = "mDetailFolderTitle";
            this.mDetailFolderTitle.Size = new System.Drawing.Size(70, 24);
            this.mDetailFolderTitle.TabIndex = 8;
            this.mDetailFolderTitle.Text = "文件夹";
            this.mDetailFolderTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailFolder
            // 
            this.mDetailFolder.AutoEllipsis = true;
            this.mDetailFolder.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailFolder.Location = new System.Drawing.Point(76, 96);
            this.mDetailFolder.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailFolder.Name = "mDetailFolder";
            this.mDetailFolder.Size = new System.Drawing.Size(326, 24);
            this.mDetailFolder.TabIndex = 9;
            this.mDetailFolder.Text = "—";
            this.mDetailFolder.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailDllTitle
            // 
            this.mDetailDllTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailDllTitle.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailDllTitle.Location = new System.Drawing.Point(0, 120);
            this.mDetailDllTitle.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailDllTitle.Name = "mDetailDllTitle";
            this.mDetailDllTitle.Size = new System.Drawing.Size(70, 24);
            this.mDetailDllTitle.TabIndex = 10;
            this.mDetailDllTitle.Text = "文件路径";
            this.mDetailDllTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailDll
            // 
            this.mDetailDll.AutoEllipsis = true;
            this.mDetailDll.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailDll.Location = new System.Drawing.Point(76, 120);
            this.mDetailDll.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailDll.Name = "mDetailDll";
            this.mDetailDll.Size = new System.Drawing.Size(326, 24);
            this.mDetailDll.TabIndex = 11;
            this.mDetailDll.Text = "—";
            this.mDetailDll.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailStateTitle
            // 
            this.mDetailStateTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailStateTitle.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailStateTitle.Location = new System.Drawing.Point(0, 144);
            this.mDetailStateTitle.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailStateTitle.Name = "mDetailStateTitle";
            this.mDetailStateTitle.Size = new System.Drawing.Size(70, 24);
            this.mDetailStateTitle.TabIndex = 12;
            this.mDetailStateTitle.Text = "状态";
            this.mDetailStateTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailState
            // 
            this.mDetailState.AutoEllipsis = true;
            this.mDetailState.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailState.Location = new System.Drawing.Point(76, 144);
            this.mDetailState.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailState.Name = "mDetailState";
            this.mDetailState.Size = new System.Drawing.Size(326, 24);
            this.mDetailState.TabIndex = 13;
            this.mDetailState.Text = "—";
            this.mDetailState.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailDepsTitle
            // 
            this.mDetailDepsTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailDepsTitle.Font = new System.Drawing.Font("Microsoft YaHei UI", 9F, System.Drawing.FontStyle.Bold);
            this.mDetailDepsTitle.Location = new System.Drawing.Point(0, 168);
            this.mDetailDepsTitle.Margin = new System.Windows.Forms.Padding(0, 0, 0, 2);
            this.mDetailDepsTitle.Name = "mDetailDepsTitle";
            this.mDetailDepsTitle.Size = new System.Drawing.Size(402, 22);
            this.mDetailDepsTitle.TabIndex = 14;
            this.mDetailDepsTitle.Text = "依赖";
            this.mDetailDepsTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailDependencies
            // 
            this.mDetailDependencies.BackColor = System.Drawing.Color.White;
            this.mDetailDependencies.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle;
            this.mDetailDependencies.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailDependencies.Location = new System.Drawing.Point(0, 192);
            this.mDetailDependencies.Margin = new System.Windows.Forms.Padding(0, 0, 0, 4);
            this.mDetailDependencies.Multiline = true;
            this.mDetailDependencies.Name = "mDetailDependencies";
            this.mDetailDependencies.ReadOnly = true;
            this.mDetailDependencies.ScrollBars = System.Windows.Forms.ScrollBars.Vertical;
            this.mDetailDependencies.Size = new System.Drawing.Size(402, 44);
            this.mDetailDependencies.TabIndex = 15;
            this.mDetailDependencies.TabStop = false;
            this.mDetailDependencies.Text = "—";
            // 
            // mDetailIssuesTitle
            // 
            this.mDetailIssuesTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailIssuesTitle.Font = new System.Drawing.Font("Microsoft YaHei UI", 9F, System.Drawing.FontStyle.Bold);
            this.mDetailIssuesTitle.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailIssuesTitle.Location = new System.Drawing.Point(0, 240);
            this.mDetailIssuesTitle.Margin = new System.Windows.Forms.Padding(0, 0, 0, 2);
            this.mDetailIssuesTitle.Name = "mDetailIssuesTitle";
            this.mDetailIssuesTitle.Size = new System.Drawing.Size(402, 22);
            this.mDetailIssuesTitle.TabIndex = 16;
            this.mDetailIssuesTitle.Text = "依赖检查";
            this.mDetailIssuesTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailIssues
            // 
            this.mDetailIssues.BackColor = System.Drawing.SystemColors.Control;
            this.mDetailIssues.BorderStyle = System.Windows.Forms.BorderStyle.None;
            this.mDetailIssues.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailIssues.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mDetailIssues.Location = new System.Drawing.Point(0, 264);
            this.mDetailIssues.Margin = new System.Windows.Forms.Padding(0, 0, 0, 4);
            this.mDetailIssues.Multiline = true;
            this.mDetailIssues.Name = "mDetailIssues";
            this.mDetailIssues.ReadOnly = true;
            this.mDetailIssues.ScrollBars = System.Windows.Forms.ScrollBars.Vertical;
            this.mDetailIssues.Size = new System.Drawing.Size(402, 52);
            this.mDetailIssues.TabIndex = 17;
            this.mDetailIssues.TabStop = false;
            this.mDetailIssues.Text = "请在上方列表中选择一个 Mod。";
            // 
            // mDetailDescriptionTitle
            // 
            this.mDetailDescriptionTitle.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailDescriptionTitle.Font = new System.Drawing.Font("Microsoft YaHei UI", 9F, System.Drawing.FontStyle.Bold);
            this.mDetailDescriptionTitle.Location = new System.Drawing.Point(0, 320);
            this.mDetailDescriptionTitle.Margin = new System.Windows.Forms.Padding(0, 0, 0, 2);
            this.mDetailDescriptionTitle.Name = "mDetailDescriptionTitle";
            this.mDetailDescriptionTitle.Size = new System.Drawing.Size(402, 22);
            this.mDetailDescriptionTitle.TabIndex = 18;
            this.mDetailDescriptionTitle.Text = "描述";
            this.mDetailDescriptionTitle.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mDetailDescription
            // 
            this.mDetailDescription.BackColor = System.Drawing.Color.White;
            this.mDetailDescription.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle;
            this.mDetailDescription.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailDescription.Location = new System.Drawing.Point(0, 344);
            this.mDetailDescription.Margin = new System.Windows.Forms.Padding(0, 0, 0, 6);
            this.mDetailDescription.Multiline = true;
            this.mDetailDescription.Name = "mDetailDescription";
            this.mDetailDescription.ReadOnly = true;
            this.mDetailDescription.ScrollBars = System.Windows.Forms.ScrollBars.Vertical;
            this.mDetailDescription.Size = new System.Drawing.Size(402, 114);
            this.mDetailDescription.TabIndex = 19;
            this.mDetailDescription.TabStop = false;
            this.mDetailDescription.Text = "请在上方列表中选择一个 Mod 查看详情。";
            // 
            // mDetailActions
            // 
            this.mDetailActions.Controls.Add(this.mDetailOpenFolderButton);
            this.mDetailActions.Controls.Add(this.mDetailCopyIdButton);
            this.mDetailActions.Controls.Add(this.mDetailCopyPathButton);
            this.mDetailActions.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mDetailActions.FlowDirection = System.Windows.Forms.FlowDirection.LeftToRight;
            this.mDetailActions.Location = new System.Drawing.Point(0, 464);
            this.mDetailActions.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailActions.Name = "mDetailActions";
            this.mDetailActions.Size = new System.Drawing.Size(402, 30);
            this.mDetailActions.TabIndex = 20;
            this.mDetailActions.WrapContents = false;
            // 
            // mDetailOpenFolderButton
            // 
            this.mDetailOpenFolderButton.Location = new System.Drawing.Point(0, 0);
            this.mDetailOpenFolderButton.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailOpenFolderButton.Name = "mDetailOpenFolderButton";
            this.mDetailOpenFolderButton.Size = new System.Drawing.Size(104, 28);
            this.mDetailOpenFolderButton.TabIndex = 0;
            this.mDetailOpenFolderButton.Text = "打开文件夹";
            this.mDetailOpenFolderButton.UseVisualStyleBackColor = true;
            this.mDetailOpenFolderButton.Click += new System.EventHandler(this.mDetailOpenFolderButton_Click);
            // 
            // mDetailCopyIdButton
            // 
            this.mDetailCopyIdButton.Location = new System.Drawing.Point(110, 0);
            this.mDetailCopyIdButton.Margin = new System.Windows.Forms.Padding(0, 0, 6, 0);
            this.mDetailCopyIdButton.Name = "mDetailCopyIdButton";
            this.mDetailCopyIdButton.Size = new System.Drawing.Size(86, 28);
            this.mDetailCopyIdButton.TabIndex = 1;
            this.mDetailCopyIdButton.Text = "复制 ID";
            this.mDetailCopyIdButton.UseVisualStyleBackColor = true;
            this.mDetailCopyIdButton.Click += new System.EventHandler(this.mDetailCopyIdButton_Click);
            // 
            // mDetailCopyPathButton
            // 
            this.mDetailCopyPathButton.Location = new System.Drawing.Point(202, 0);
            this.mDetailCopyPathButton.Margin = new System.Windows.Forms.Padding(0);
            this.mDetailCopyPathButton.Name = "mDetailCopyPathButton";
            this.mDetailCopyPathButton.Size = new System.Drawing.Size(92, 28);
            this.mDetailCopyPathButton.TabIndex = 2;
            this.mDetailCopyPathButton.Text = "复制路径";
            this.mDetailCopyPathButton.UseVisualStyleBackColor = true;
            this.mDetailCopyPathButton.Click += new System.EventHandler(this.mDetailCopyPathButton_Click);
            // 
            // mLogPage
            // 
            this.mLogPage.Controls.Add(this.mLogLayout);
            this.mLogPage.Location = new System.Drawing.Point(4, 26);
            this.mLogPage.Margin = new System.Windows.Forms.Padding(0);
            this.mLogPage.Name = "mLogPage";
            this.mLogPage.Padding = new System.Windows.Forms.Padding(8);
            this.mLogPage.Size = new System.Drawing.Size(422, 564);
            this.mLogPage.TabIndex = 1;
            this.mLogPage.Text = "加载器日志";
            this.mLogPage.UseVisualStyleBackColor = true;
            // 
            // mLogLayout
            // 
            this.mLogLayout.ColumnCount = 1;
            this.mLogLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mLogLayout.Controls.Add(this.mLogToolbar, 0, 0);
            this.mLogLayout.Controls.Add(this.mLogTextBox, 0, 1);
            this.mLogLayout.Controls.Add(this.mLogFooterLabel, 0, 2);
            this.mLogLayout.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mLogLayout.Location = new System.Drawing.Point(8, 8);
            this.mLogLayout.Margin = new System.Windows.Forms.Padding(0);
            this.mLogLayout.Name = "mLogLayout";
            this.mLogLayout.RowCount = 3;
            this.mLogLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 32F));
            this.mLogLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mLogLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 22F));
            this.mLogLayout.Size = new System.Drawing.Size(406, 548);
            this.mLogLayout.TabIndex = 0;
            // 
            // mLogToolbar
            // 
            this.mLogToolbar.ColumnCount = 3;
            this.mLogToolbar.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mLogToolbar.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 86F));
            this.mLogToolbar.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 96F));
            this.mLogToolbar.Controls.Add(this.mLogPathLabel, 0, 0);
            this.mLogToolbar.Controls.Add(this.mLogRefreshButton, 1, 0);
            this.mLogToolbar.Controls.Add(this.mLogOpenButton, 2, 0);
            this.mLogToolbar.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mLogToolbar.Location = new System.Drawing.Point(0, 0);
            this.mLogToolbar.Margin = new System.Windows.Forms.Padding(0, 0, 0, 4);
            this.mLogToolbar.Name = "mLogToolbar";
            this.mLogToolbar.RowCount = 1;
            this.mLogToolbar.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mLogToolbar.Size = new System.Drawing.Size(406, 28);
            this.mLogToolbar.TabIndex = 0;
            // 
            // mLogPathLabel
            // 
            this.mLogPathLabel.AutoEllipsis = true;
            this.mLogPathLabel.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mLogPathLabel.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mLogPathLabel.Location = new System.Drawing.Point(0, 0);
            this.mLogPathLabel.Margin = new System.Windows.Forms.Padding(0, 0, 4, 0);
            this.mLogPathLabel.Name = "mLogPathLabel";
            this.mLogPathLabel.Size = new System.Drawing.Size(220, 28);
            this.mLogPathLabel.TabIndex = 0;
            this.mLogPathLabel.Text = "日志：—";
            this.mLogPathLabel.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mLogRefreshButton
            // 
            this.mLogRefreshButton.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mLogRefreshButton.Location = new System.Drawing.Point(224, 2);
            this.mLogRefreshButton.Margin = new System.Windows.Forms.Padding(0, 2, 4, 2);
            this.mLogRefreshButton.Name = "mLogRefreshButton";
            this.mLogRefreshButton.Size = new System.Drawing.Size(82, 24);
            this.mLogRefreshButton.TabIndex = 1;
            this.mLogRefreshButton.Text = "刷新日志";
            this.mLogRefreshButton.UseVisualStyleBackColor = true;
            this.mLogRefreshButton.Click += new System.EventHandler(this.mLogRefreshButton_Click);
            // 
            // mLogOpenButton
            // 
            this.mLogOpenButton.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mLogOpenButton.Location = new System.Drawing.Point(310, 2);
            this.mLogOpenButton.Margin = new System.Windows.Forms.Padding(0, 2, 0, 2);
            this.mLogOpenButton.Name = "mLogOpenButton";
            this.mLogOpenButton.Size = new System.Drawing.Size(96, 24);
            this.mLogOpenButton.TabIndex = 2;
            this.mLogOpenButton.Text = "打开日志文件";
            this.mLogOpenButton.UseVisualStyleBackColor = true;
            this.mLogOpenButton.Click += new System.EventHandler(this.mLogOpenButton_Click);
            // 
            // mLogTextBox
            // 
            this.mLogTextBox.BackColor = System.Drawing.Color.White;
            this.mLogTextBox.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle;
            this.mLogTextBox.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mLogTextBox.Font = new System.Drawing.Font("Consolas", 8.25F);
            this.mLogTextBox.Location = new System.Drawing.Point(0, 32);
            this.mLogTextBox.Margin = new System.Windows.Forms.Padding(0, 0, 0, 4);
            this.mLogTextBox.Multiline = true;
            this.mLogTextBox.Name = "mLogTextBox";
            this.mLogTextBox.ReadOnly = true;
            this.mLogTextBox.ScrollBars = System.Windows.Forms.ScrollBars.Both;
            this.mLogTextBox.Size = new System.Drawing.Size(406, 490);
            this.mLogTextBox.TabIndex = 1;
            this.mLogTextBox.TabStop = false;
            this.mLogTextBox.WordWrap = false;
            // 
            // mLogFooterLabel
            // 
            this.mLogFooterLabel.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mLogFooterLabel.ForeColor = System.Drawing.SystemColors.GrayText;
            this.mLogFooterLabel.Location = new System.Drawing.Point(0, 526);
            this.mLogFooterLabel.Margin = new System.Windows.Forms.Padding(0);
            this.mLogFooterLabel.Name = "mLogFooterLabel";
            this.mLogFooterLabel.Size = new System.Drawing.Size(406, 22);
            this.mLogFooterLabel.TabIndex = 2;
            this.mLogFooterLabel.Text = "加载器日志为 ANSI/GBK 文本，这里只显示文件末尾内容。";
            this.mLogFooterLabel.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mBottomLayout
            // 
            this.mBottomLayout.ColumnCount = 2;
            this.mBottomLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mBottomLayout.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 372F));
            this.mBottomLayout.Controls.Add(this.mLeftActions, 0, 0);
            this.mBottomLayout.Controls.Add(this.mRightActions, 1, 0);
            this.mBottomLayout.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mBottomLayout.Location = new System.Drawing.Point(12, 678);
            this.mBottomLayout.Margin = new System.Windows.Forms.Padding(0);
            this.mBottomLayout.Name = "mBottomLayout";
            this.mBottomLayout.RowCount = 1;
            this.mBottomLayout.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mBottomLayout.Size = new System.Drawing.Size(1096, 56);
            this.mBottomLayout.TabIndex = 3;
            // 
            // mLeftActions
            // 
            this.mLeftActions.Controls.Add(this.mOpenModsFolderButton);
            this.mLeftActions.Controls.Add(this.mOpenGameFolderButton);
            this.mLeftActions.Controls.Add(this.mOpenDisableFileButton);
            this.mLeftActions.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mLeftActions.FlowDirection = System.Windows.Forms.FlowDirection.LeftToRight;
            this.mLeftActions.Location = new System.Drawing.Point(0, 0);
            this.mLeftActions.Margin = new System.Windows.Forms.Padding(0);
            this.mLeftActions.Name = "mLeftActions";
            this.mLeftActions.Padding = new System.Windows.Forms.Padding(0, 12, 0, 0);
            this.mLeftActions.Size = new System.Drawing.Size(724, 56);
            this.mLeftActions.TabIndex = 0;
            this.mLeftActions.WrapContents = false;
            // 
            // mOpenModsFolderButton
            // 
            this.mOpenModsFolderButton.Location = new System.Drawing.Point(0, 12);
            this.mOpenModsFolderButton.Margin = new System.Windows.Forms.Padding(0, 0, 8, 0);
            this.mOpenModsFolderButton.Name = "mOpenModsFolderButton";
            this.mOpenModsFolderButton.Size = new System.Drawing.Size(136, 32);
            this.mOpenModsFolderButton.TabIndex = 0;
            this.mOpenModsFolderButton.Text = "打开 Mod 文件夹";
            this.mOpenModsFolderButton.UseVisualStyleBackColor = true;
            this.mOpenModsFolderButton.Click += new System.EventHandler(this.mOpenModsFolderButton_Click);
            // 
            // mOpenGameFolderButton
            // 
            this.mOpenGameFolderButton.Location = new System.Drawing.Point(144, 12);
            this.mOpenGameFolderButton.Margin = new System.Windows.Forms.Padding(0, 0, 8, 0);
            this.mOpenGameFolderButton.Name = "mOpenGameFolderButton";
            this.mOpenGameFolderButton.Size = new System.Drawing.Size(120, 32);
            this.mOpenGameFolderButton.TabIndex = 1;
            this.mOpenGameFolderButton.Text = "打开游戏目录";
            this.mOpenGameFolderButton.UseVisualStyleBackColor = true;
            this.mOpenGameFolderButton.Click += new System.EventHandler(this.mOpenGameFolderButton_Click);
            // 
            // mOpenDisableFileButton
            // 
            this.mOpenDisableFileButton.Location = new System.Drawing.Point(272, 12);
            this.mOpenDisableFileButton.Margin = new System.Windows.Forms.Padding(0);
            this.mOpenDisableFileButton.Name = "mOpenDisableFileButton";
            this.mOpenDisableFileButton.Size = new System.Drawing.Size(136, 32);
            this.mOpenDisableFileButton.TabIndex = 2;
            this.mOpenDisableFileButton.Text = "编辑禁用清单";
            this.mOpenDisableFileButton.UseVisualStyleBackColor = true;
            this.mOpenDisableFileButton.Click += new System.EventHandler(this.mOpenDisableFileButton_Click);
            // 
            // mRightActions
            // 
            this.mRightActions.ColumnCount = 2;
            this.mRightActions.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mRightActions.ColumnStyles.Add(new System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 186F));
            this.mRightActions.Controls.Add(this.mMinimizeCheck, 0, 0);
            this.mRightActions.Controls.Add(this.mButtonLaunch, 1, 0);
            this.mRightActions.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mRightActions.Location = new System.Drawing.Point(724, 0);
            this.mRightActions.Margin = new System.Windows.Forms.Padding(0);
            this.mRightActions.Name = "mRightActions";
            this.mRightActions.RowCount = 1;
            this.mRightActions.RowStyles.Add(new System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 100F));
            this.mRightActions.Size = new System.Drawing.Size(372, 56);
            this.mRightActions.TabIndex = 1;
            // 
            // mMinimizeCheck
            // 
            this.mMinimizeCheck.Checked = true;
            this.mMinimizeCheck.CheckState = System.Windows.Forms.CheckState.Checked;
            this.mMinimizeCheck.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mMinimizeCheck.Location = new System.Drawing.Point(0, 0);
            this.mMinimizeCheck.Margin = new System.Windows.Forms.Padding(0, 0, 8, 0);
            this.mMinimizeCheck.Name = "mMinimizeCheck";
            this.mMinimizeCheck.Size = new System.Drawing.Size(178, 56);
            this.mMinimizeCheck.TabIndex = 0;
            this.mMinimizeCheck.Text = "启动后最小化窗口";
            this.mMinimizeCheck.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            this.mMinimizeCheck.UseVisualStyleBackColor = true;
            // 
            // mButtonLaunch
            // 
            this.mButtonLaunch.Dock = System.Windows.Forms.DockStyle.Fill;
            this.mButtonLaunch.Font = new System.Drawing.Font("Microsoft YaHei UI", 10F, System.Drawing.FontStyle.Bold);
            this.mButtonLaunch.Location = new System.Drawing.Point(186, 6);
            this.mButtonLaunch.Margin = new System.Windows.Forms.Padding(0, 6, 0, 6);
            this.mButtonLaunch.Name = "mButtonLaunch";
            this.mButtonLaunch.Size = new System.Drawing.Size(186, 44);
            this.mButtonLaunch.TabIndex = 1;
            this.mButtonLaunch.Text = "启动游戏";
            this.mButtonLaunch.UseVisualStyleBackColor = true;
            this.mButtonLaunch.Click += new System.EventHandler(this.mButtonLaunch_Click);
            // 
            // mStatusStrip
            // 
            this.mStatusStrip.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.mStatusGameLabel,
            this.mStatusInfoLabel});
            this.mStatusStrip.Location = new System.Drawing.Point(0, 708);
            this.mStatusStrip.Name = "mStatusStrip";
            this.mStatusStrip.Size = new System.Drawing.Size(1120, 22);
            this.mStatusStrip.SizingGrip = false;
            this.mStatusStrip.TabIndex = 1;
            // 
            // mStatusGameLabel
            // 
            this.mStatusGameLabel.AutoSize = false;
            this.mStatusGameLabel.Spring = true;
            this.mStatusGameLabel.Text = "游戏目录：未选择";
            this.mStatusGameLabel.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
            // 
            // mStatusInfoLabel
            // 
            this.mStatusInfoLabel.AutoSize = false;
            this.mStatusInfoLabel.Size = new System.Drawing.Size(360, 17);
            this.mStatusInfoLabel.Text = "就绪";
            this.mStatusInfoLabel.TextAlign = System.Drawing.ContentAlignment.MiddleRight;
            // 
            // mToolTip
            // 
            this.mToolTip.AutoPopDelay = 20000;
            this.mToolTip.InitialDelay = 350;
            this.mToolTip.ReshowDelay = 100;
            this.mToolTip.ShowAlways = true;
            // 
            // mGameMonitorTimer
            // 
            this.mGameMonitorTimer.Interval = 700;
            this.mGameMonitorTimer.Tick += new System.EventHandler(this.mGameMonitorTimer_Tick);
            // 
            // mModMenu
            // 
            this.mModMenu.Items.AddRange(new System.Windows.Forms.ToolStripItem[] {
            this.mMenuToggle,
            this.mMenuOpenFolder,
            this.mMenuSeparator,
            this.mMenuCopyId,
            this.mMenuCopyPath});
            this.mModMenu.Name = "mModMenu";
            this.mModMenu.Size = new System.Drawing.Size(196, 98);
            this.mModMenu.Opening += new System.ComponentModel.CancelEventHandler(this.mModMenu_Opening);
            // 
            // mMenuToggle
            // 
            this.mMenuToggle.Name = "mMenuToggle";
            this.mMenuToggle.Size = new System.Drawing.Size(195, 22);
            this.mMenuToggle.Text = "启用/禁用";
            this.mMenuToggle.Click += new System.EventHandler(this.mMenuToggle_Click);
            // 
            // mMenuOpenFolder
            // 
            this.mMenuOpenFolder.Name = "mMenuOpenFolder";
            this.mMenuOpenFolder.Size = new System.Drawing.Size(195, 22);
            this.mMenuOpenFolder.Text = "打开 Mod 文件夹";
            this.mMenuOpenFolder.Click += new System.EventHandler(this.mMenuOpenFolder_Click);
            // 
            // mMenuSeparator
            // 
            this.mMenuSeparator.Name = "mMenuSeparator";
            this.mMenuSeparator.Size = new System.Drawing.Size(192, 6);
            // 
            // mMenuCopyId
            // 
            this.mMenuCopyId.Name = "mMenuCopyId";
            this.mMenuCopyId.Size = new System.Drawing.Size(195, 22);
            this.mMenuCopyId.Text = "复制 Mod ID";
            this.mMenuCopyId.Click += new System.EventHandler(this.mMenuCopyId_Click);
            // 
            // mMenuCopyPath
            // 
            this.mMenuCopyPath.Name = "mMenuCopyPath";
            this.mMenuCopyPath.Size = new System.Drawing.Size(195, 22);
            this.mMenuCopyPath.Text = "复制 DLL 路径";
            this.mMenuCopyPath.Click += new System.EventHandler(this.mMenuCopyPath_Click);
            // 
            // Form1
            // 
            this.AutoScaleDimensions = new System.Drawing.SizeF(7F, 17F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(1120, 730);
            this.Controls.Add(this.mRootLayout);
            this.Controls.Add(this.mStatusStrip);
            this.Font = new System.Drawing.Font("Microsoft YaHei UI", 9F);
            this.KeyPreview = true;
            this.MinimumSize = new System.Drawing.Size(960, 620);
            this.Name = "Form1";
            this.StartPosition = System.Windows.Forms.FormStartPosition.CenterScreen;
            this.Text = "Fudimo_PVZModLoader Mod 管理器";
            this.FormClosing += new System.Windows.Forms.FormClosingEventHandler(this.Form1_FormClosing);
            this.Load += new System.EventHandler(this.Form1_Load);
            this.KeyDown += new System.Windows.Forms.KeyEventHandler(this.Form1_KeyDown);
            this.mRootLayout.ResumeLayout(false);
            this.mRootLayout.PerformLayout();
            this.mHeaderLayout.ResumeLayout(false);
            this.mGamePathLayout.ResumeLayout(false);
            this.mGamePathLayout.PerformLayout();
            this.mMainSplit.Panel1.ResumeLayout(false);
            this.mMainSplit.Panel2.ResumeLayout(false);
            ((System.ComponentModel.ISupportInitialize)(this.mMainSplit)).EndInit();
            this.mMainSplit.ResumeLayout(false);
            this.mListPanelLayout.ResumeLayout(false);
            this.mFilterLayout.ResumeLayout(false);
            this.mFilterLayout.PerformLayout();
            this.mListButtonsLayout.ResumeLayout(false);
            this.mDetailTabs.ResumeLayout(false);
            this.mDetailPage.ResumeLayout(false);
            this.mDetailScroll.ResumeLayout(false);
            this.mDetailScroll.PerformLayout();
            this.mDetailLayout.ResumeLayout(false);
            this.mDetailLayout.PerformLayout();
            this.mDetailActions.ResumeLayout(false);
            this.mLogPage.ResumeLayout(false);
            this.mLogLayout.ResumeLayout(false);
            this.mLogLayout.PerformLayout();
            this.mLogToolbar.ResumeLayout(false);
            this.mLogToolbar.PerformLayout();
            this.mBottomLayout.ResumeLayout(false);
            this.mLeftActions.ResumeLayout(false);
            this.mRightActions.ResumeLayout(false);
            this.mStatusStrip.ResumeLayout(false);
            this.mStatusStrip.PerformLayout();
            this.mModMenu.ResumeLayout(false);
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.TableLayoutPanel mRootLayout;
        private System.Windows.Forms.TableLayoutPanel mHeaderLayout;
        private System.Windows.Forms.Label mAppTitleLabel;
        private System.Windows.Forms.Label mStatusLabel;
        private System.Windows.Forms.TableLayoutPanel mGamePathLayout;
        private System.Windows.Forms.Label mGamePathTitleLabel;
        private System.Windows.Forms.TextBox mGamePathBox;
        private System.Windows.Forms.Button mBrowseGameButton;
        private System.Windows.Forms.Button mAutoDetectButton;
        private System.Windows.Forms.SplitContainer mMainSplit;
        private System.Windows.Forms.TableLayoutPanel mListPanelLayout;
        private System.Windows.Forms.TableLayoutPanel mFilterLayout;
        private System.Windows.Forms.Label mFilterTitleLabel;
        private System.Windows.Forms.TextBox mSearchBox;
        private System.Windows.Forms.CheckBox mFilterIssueCheck;
        private System.Windows.Forms.ListView mModList;
        private System.Windows.Forms.ColumnHeader mColEnabled;
        private System.Windows.Forms.ColumnHeader mColName;
        private System.Windows.Forms.ColumnHeader mColVersion;
        private System.Windows.Forms.ColumnHeader mColAuthor;
        private System.Windows.Forms.ColumnHeader mColModId;
        private System.Windows.Forms.ColumnHeader mColDependencies;
        private System.Windows.Forms.ColumnHeader mColStatus;
        private System.Windows.Forms.TableLayoutPanel mListButtonsLayout;
        private System.Windows.Forms.Button mButtonToggleSelected;
        private System.Windows.Forms.Button mButtonEnableAll;
        private System.Windows.Forms.Button mButtonDisableAll;
        private System.Windows.Forms.Button mButtonRefresh;
        private System.Windows.Forms.TabControl mDetailTabs;
        private System.Windows.Forms.TabPage mDetailPage;
        private System.Windows.Forms.Panel mDetailScroll;
        private System.Windows.Forms.TableLayoutPanel mDetailLayout;
        private System.Windows.Forms.Label mDetailNameTitle;
        private System.Windows.Forms.Label mDetailName;
        private System.Windows.Forms.Label mDetailVersionTitle;
        private System.Windows.Forms.Label mDetailVersion;
        private System.Windows.Forms.Label mDetailAuthorTitle;
        private System.Windows.Forms.Label mDetailAuthor;
        private System.Windows.Forms.Label mDetailIdTitle;
        private System.Windows.Forms.Label mDetailId;
        private System.Windows.Forms.Label mDetailFolderTitle;
        private System.Windows.Forms.Label mDetailFolder;
        private System.Windows.Forms.Label mDetailDllTitle;
        private System.Windows.Forms.Label mDetailDll;
        private System.Windows.Forms.Label mDetailStateTitle;
        private System.Windows.Forms.Label mDetailState;
        private System.Windows.Forms.Label mDetailDepsTitle;
        private System.Windows.Forms.TextBox mDetailDependencies;
        private System.Windows.Forms.Label mDetailIssuesTitle;
        private System.Windows.Forms.TextBox mDetailIssues;
        private System.Windows.Forms.Label mDetailDescriptionTitle;
        private System.Windows.Forms.TextBox mDetailDescription;
        private System.Windows.Forms.FlowLayoutPanel mDetailActions;
        private System.Windows.Forms.Button mDetailOpenFolderButton;
        private System.Windows.Forms.Button mDetailCopyIdButton;
        private System.Windows.Forms.Button mDetailCopyPathButton;
        private System.Windows.Forms.TabPage mLogPage;
        private System.Windows.Forms.TableLayoutPanel mLogLayout;
        private System.Windows.Forms.TableLayoutPanel mLogToolbar;
        private System.Windows.Forms.Label mLogPathLabel;
        private System.Windows.Forms.Button mLogRefreshButton;
        private System.Windows.Forms.Button mLogOpenButton;
        private System.Windows.Forms.TextBox mLogTextBox;
        private System.Windows.Forms.Label mLogFooterLabel;
        private System.Windows.Forms.TableLayoutPanel mBottomLayout;
        private System.Windows.Forms.FlowLayoutPanel mLeftActions;
        private System.Windows.Forms.Button mOpenModsFolderButton;
        private System.Windows.Forms.Button mOpenGameFolderButton;
        private System.Windows.Forms.Button mOpenDisableFileButton;
        private System.Windows.Forms.TableLayoutPanel mRightActions;
        private System.Windows.Forms.CheckBox mMinimizeCheck;
        private System.Windows.Forms.Button mButtonLaunch;
        private System.Windows.Forms.StatusStrip mStatusStrip;
        private System.Windows.Forms.ToolStripStatusLabel mStatusGameLabel;
        private System.Windows.Forms.ToolStripStatusLabel mStatusInfoLabel;
        private System.Windows.Forms.ToolTip mToolTip;
        private System.Windows.Forms.Timer mGameMonitorTimer;
        private System.Windows.Forms.ContextMenuStrip mModMenu;
        private System.Windows.Forms.ToolStripMenuItem mMenuToggle;
        private System.Windows.Forms.ToolStripMenuItem mMenuOpenFolder;
        private System.Windows.Forms.ToolStripSeparator mMenuSeparator;
        private System.Windows.Forms.ToolStripMenuItem mMenuCopyId;
        private System.Windows.Forms.ToolStripMenuItem mMenuCopyPath;
    }
}
