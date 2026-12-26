#pragma once

class LawnApp;
namespace Sexy
{
	class Widget;
	class WidgetManager;
	class Dialog;
}

// Any 匹配所有主界面和对话框。独立覆盖层仅在明确指定时创建。
enum class UIScreen : int
{
	Any,
	AllDialogs,
	TitleScreen,
	GameSelector,
	Board,
	SeedChooserScreen,
	ChallengeScreen,
	AwardScreen,
	CreditScreen,
	Dialog,
	LawnDialog,
	NewOptionsDialog,
	UserDialog,
	NewUserDialog,
	ContinueDialog,
	GameOverDialog,
	StoreScreen,
	AlmanacDialog,
	ImitaterDialog,
	GameSelectorOverlay,
	CreditsOverlay,
	StoreScreenOverlay,
	GameScene,          // Mod 注册的独立全屏界面，具体类型见 mApp->mGameScene
};

// 仅在回调期间有效。mHost 是当前界面的原版对象，子控件坐标相对 mHost。
struct UIScreenContext
{
	UIScreen mType;
	LawnApp* mApp;
	Sexy::WidgetManager* mWidgetManager;
	Sexy::Widget* mHost;
	Sexy::Dialog* mDialog;   // 普通界面为 nullptr
	int mDialogId;           // 普通界面为 -1，原版对话框见 Dialogs
};
