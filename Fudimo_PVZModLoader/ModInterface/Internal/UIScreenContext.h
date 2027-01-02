#pragma once

class LawnApp;
namespace Sexy
{
	class Widget;
	class WidgetManager;
	class Dialog;
}

/// <summary>
/// 选择接入 Mod 控件的游戏界面或覆盖层。
/// </summary>
/// <remarks>Any 匹配主界面和对话框。独立覆盖层需显式指定。</remarks>
enum class UIScreen : int
{
	/// <summary>匹配普通主界面和对话框。</summary>
	Any,
	/// <summary>匹配所有对话框。</summary>
	AllDialogs,
	/// <summary>标题和加载界面。</summary>
	TitleScreen,
	/// <summary>主菜单的普通控件层。</summary>
	GameSelector,
	/// <summary>关卡场地。</summary>
	Board,
	/// <summary>选卡界面。</summary>
	SeedChooserScreen,
	/// <summary>小游戏、生存和解谜等选关界面。</summary>
	ChallengeScreen,
	/// <summary>奖励界面。</summary>
	AwardScreen,
	/// <summary>制作人员名单界面。</summary>
	CreditScreen,
	/// <summary>通用对话框。</summary>
	Dialog,
	/// <summary>游戏风格的 LawnDialog 对话框。</summary>
	LawnDialog,
	/// <summary>游戏选项对话框。</summary>
	NewOptionsDialog,
	/// <summary>玩家档案选择对话框。</summary>
	UserDialog,
	/// <summary>新建玩家档案对话框。</summary>
	NewUserDialog,
	/// <summary>继续游戏对话框。</summary>
	ContinueDialog,
	/// <summary>游戏结束对话框。</summary>
	GameOverDialog,
	/// <summary>商店的普通控件层。</summary>
	StoreScreen,
	/// <summary>图鉴界面。</summary>
	AlmanacDialog,
	/// <summary>模仿者的选卡对话框。</summary>
	ImitaterDialog,
	/// <summary>主菜单前景覆盖层，可用于需要显示在草丛上方的控件。</summary>
	GameSelectorOverlay,
	/// <summary>制作人员名单的前景覆盖层。</summary>
	CreditsOverlay,
	/// <summary>商店的前景覆盖层。</summary>
	StoreScreenOverlay,
	/// <summary>Mod 注册的独立全屏界面，具体类型见 mApp-&gt;mGameScene。</summary>
	GameScene,
};

/// <summary>
/// 提供界面回调期间可访问的宿主、控件管理器和对话框信息。
/// </summary>
/// <remarks>上下文仅在本次回调期间有效。新增子控件使用相对 mHost 的坐标。</remarks>
struct UIScreenContext
{
	/// <summary>实际触发回调的界面或覆盖层类别。</summary>
	UIScreen mType;
	/// <summary>创建当前界面的游戏实例。</summary>
	LawnApp* mApp;
	/// <summary>负责分发输入和管理控件的管理器。</summary>
	Sexy::WidgetManager* mWidgetManager;
	/// <summary>挂载子控件的宿主，子控件以其左上角为坐标原点。</summary>
	Sexy::Widget* mHost;
	/// <summary>当前对话框对象，普通界面为 nullptr。</summary>
	Sexy::Dialog* mDialog;
	/// <summary>对话框的编号，原版值见 Dialogs。普通界面为 -1。</summary>
	int mDialogId;
};
