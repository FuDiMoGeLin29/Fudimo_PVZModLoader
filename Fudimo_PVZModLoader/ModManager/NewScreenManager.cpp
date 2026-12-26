#include "../PVZ/PVZ.h"
#include "NewScreenManager.h"
#include "HookInstaller.h"

namespace NewScreenManager
{
	static NewTypeTable<INewAlmanacPage, ModType::AlmanacPage, ALMANAC_PAGE_ZOMBIES + 1> gPages;
	static NewTypeTable<INewAwardScreen, ModType::Award, AWARD_PRECREDITS_ZOMBIENOTE + 1> gAwards;
	// 原版 0~50 外，框架层还会打开 10008 等内部窗口。
	static NewTypeTable<INewDialog, ModType::Dialog, 0x10000> gDialogs;
	static AlmanacDialog* gOpen = nullptr;
	static NewTypeTable<INewGameScene, ModType::GameScene, SCENE_CHALLENGE + 1> gGameScenes;
	struct GameScene
	{
		LawnApp* mApp;
		Sexy::Widget* mWidget;
		GameScenes mType;
	};
	static GameScene gActive;
	static bool gSwitching;

	GameScenes Register(INewGameScene* scene, ModInformation* mod)
	{
		return (GameScenes)gGameScenes.Register(mod, scene);
	}

	bool NeedsUIHooks() { return !gDialogs.Empty() || !gAwards.Empty() || !gGameScenes.Empty(); }
	bool IsGameScene(const Sexy::Widget* widget) { return widget && widget == gActive.mWidget; }

	// 在回调之前清空当前界面，防止 RemoveWidget 引发的通知再次关闭同一对象。
	static void Removed(Sexy::Widget* widget)
	{
		if (!IsGameScene(widget)) return;
		auto previous = gActive;
		gActive = {};
		if (auto e = gGameScenes.Find(previous.mType))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->OnRemoved(previous.mApp, widget);
		}
	}

	static void Detach(LawnApp* app)
	{
		auto widget = gActive.mWidget;
		app->mWidgetManager->RemoveWidget(widget);
		Removed(widget);
		app->SafeDeleteWidget(widget);
	}


	AlmanacPage Register(INewAlmanacPage* page, ModInformation* mod)
	{
		return (AlmanacPage)gPages.Register(mod, page);
	}

	AwardType Register(INewAwardScreen* screen, ModInformation* mod)
	{
		return (AwardType)gAwards.Register(mod, screen);
	}

	Dialogs Register(INewDialog* dialog, ModInformation* mod)
	{
		return (Dialogs)gDialogs.Register(mod, dialog);
	}

	static void Notify(const UIScreenContext& context, bool added)
	{
		if (context.mType == UIScreen::AwardScreen)
		{
			auto screen = static_cast<AwardScreen*>(context.mHost);
			if (auto e = gAwards.Find(screen->mAwardType))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				if (added) e->mObject->Initialize(screen);
				else e->mObject->Removed(screen);
			}
		}
		else if (context.mDialog)
		{
			if (auto e = gDialogs.Find(context.mDialogId))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				if (added) e->mObject->Initialize(context.mDialog);
				else e->mObject->Removed(context.mDialog);
			}
		}
	}

	void Added(const UIScreenContext& context) { Notify(context, true); }
	void Removing(const UIScreenContext& context)
	{
		if (context.mType == UIScreen::GameScene) Removed(context.mHost);
		else Notify(context, false);
	}

	void Leave(AlmanacDialog* dialog)
	{
		if (dialog != gOpen) return;
		gOpen = nullptr;
		if (auto e = gPages.Find(dialog->mOpenPage))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Leave(dialog);
		}
	}

	void Update(AlmanacDialog* dialog)
	{
		if (auto e = gPages.Find(dialog->mOpenPage))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Update(dialog);
		}
	}

	bool MouseUp(AlmanacDialog* dialog, int x, int y, int count)
	{
		auto e = gPages.Find(dialog->mOpenPage);
		if (!e) return false;
		ModResourceFiles::Scope scope(*e->mMod);
		e->mObject->MouseUp(dialog, x, y, count);
		return true;
	}

	bool Init()
	{
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		if (!gPages.Empty())
		{
			hooks.Add(0x401BEA, [](R& r) { Leave((AlmanacDialog*)r.esi); });
			hooks.Add(0x401BF7, [](R& r) {
				auto dialog = (AlmanacDialog*)r.esi;
				if (auto e = gPages.Find(dialog->mOpenPage))
				{
					// 已清理上页的植物和僵尸，沿用原版内容页的按钮显隐。
					gOpen = dialog;
					ModResourceFiles::Scope scope(*e->mMod);
					e->mObject->Enter(dialog);
					r.ebx = 0;
					r.eip = gOpen == dialog ? 0x401CF9 : 0x401D1F;
				}
			});
			hooks.Add(0x403843, [](R& r) {
				auto dialog = (AlmanacDialog*)r.ebx;
				if (auto e = gPages.Find(dialog->mOpenPage))
				{
					auto g = (Sexy::Graphics*)r.edi;
					ModResourceFiles::Scope scope(*e->mMod);
					g->PushState();
					e->mObject->Draw(dialog, g);
					g->PopState();
					r.eip = 0x403870;
				}
			});
		}
		if (!gAwards.Empty())
		{
			hooks.Add(0x406903, [](R& r) {
				auto screen = (AwardScreen*)r.edx;
				if (auto e = gAwards.Find(screen->mAwardType))
				{
					auto g = (Sexy::Graphics*)r.esi;
					ModResourceFiles::Scope scope(*e->mMod);
					g->PushState();
					e->mObject->Draw(screen, g);
					g->PopState();
					r.eip = 0x4075C0;
				}
			});
			hooks.Add(0x407727, [](R& r) {
				auto screen = (AwardScreen*)r.edi;
				if (auto e = gAwards.Find(screen->mAwardType))
				{
					ModResourceFiles::Scope scope(*e->mMod);
					e->mObject->Update(screen);
				}
			});
			hooks.Add(0x40779F, [](R& r) {
				auto screen = (AwardScreen*)r.ebp;
				if (auto e = gAwards.Find(screen->mAwardType))
				{
					ModResourceFiles::Scope scope(*e->mMod);
					// 默认复用帮助纸条返回主菜单分支，绝不推进冒险进度。
					if (e->mObject->StartButtonPressed(screen)) r.eip = 0x4079B5;
					else r.eax = AWARD_HELP_ZOMBIENOTE;
				}
			}, OriginalCodeLocation_Front);
		}
		if (!gDialogs.Empty())
			hooks.Add(0x5464A0, [](R& r) {
				int id = *(int*)(r.esp + 4);
				if (auto e = gDialogs.Find(id))
				{
					// DialogListener 是 SexyAppBase 的第二个基类。截在按钮编号加 2000/3000 之前。
					auto app = (LawnApp*)(r.ecx - 4);
					if (auto dialog = app->GetDialog(id))
					{
						ModResourceFiles::Scope scope(*e->mMod);
						bool close = e->mObject->ButtonDepress(dialog, *(int*)(r.esp + 8));
						if (app->GetDialog(id) == dialog)
						{
							if (close) app->KillDialog(id);
							else dialog->mResult = -1;
						}
					}
					r.eip = Asm_Ret(8);
				}
			});
		return hooks.Finish();
	}
}
Sexy::Widget* LawnApp::GetGameSceneWidget() const
{
	auto& active = NewScreenManager::gActive;
	return active.mApp == this ? active.mWidget : nullptr;
}

Sexy::Widget* LawnApp::ShowGameScene(GameScenes type)
{
	using namespace NewScreenManager;
	auto entry = gGameScenes.Find(type);
	auto manager = mWidgetManager;
	if (!entry || !manager || gSwitching || mShutdown || mBoard || manager->mBaseModalWidget) return nullptr;
	auto current = GetGameSceneWidget();
	if (!current && (!mGameSelector || mGameScene != SCENE_MENU)) return nullptr;
	if (current && type == gActive.mType) return current;

	gSwitching = true;
	struct Guard { ~Guard() { gSwitching = false; } } guard;
	ModResourceFiles::Scope scope(*entry->mMod);
	auto widget = entry->mObject->CreateWidget(this);
	if (!widget || widget->mParent || widget->mWidgetManager) return nullptr;

	if (current) Detach(this);
	else KillGameSelector();
	mGameScene = type;
	gActive = { this, widget, type };
	widget->Resize(0, 0, manager->mWidth, manager->mHeight);
	manager->AddWidget(widget);
	if (!IsGameScene(widget)) return nullptr;
	manager->SetFocus(widget);
	return GetGameSceneWidget();
}

bool LawnApp::KillGameScene(bool returnToMenu)
{
	using namespace NewScreenManager;
	if (!GetGameSceneWidget() || !mWidgetManager || gSwitching) return false;
	gSwitching = true;
	Detach(this);
	mGameScene = SCENE_MENU;
	if (returnToMenu && !mShutdown) ShowGameSelector();
	gSwitching = false;
	return true;
}
