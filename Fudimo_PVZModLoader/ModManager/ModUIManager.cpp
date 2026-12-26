#include "ModUIManager.h"
#include "NewScreenManager.h"
#include "ModResourceFiles.h"
#include "ModLoaderLogger.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include <algorithm>
#include <map>
#include <vector>

namespace ModUIManager
{
	using namespace HookAsm;
	using Sexy::Widget;
	static_assert(offsetof(Widget, mWidgetManager) == 0x10 && offsetof(Widget, mParent) == 0x14);
	static_assert(offsetof(Sexy::WidgetManager, mApp) == 0x5C && offsetof(Sexy::Dialog, mId) == 0x13C);

	struct Registration
	{
		UIScreen mType;
		IUIExtension* mExtension;
		ModInformation* mMod;
	};

	struct Child
	{
		const Registration* mRegistration;
		Widget* mWidget;
	};

	struct Screen
	{
		UIScreenContext mContext;
		size_t mInstance;
		std::vector<Child> mChildren;
		bool mRemoving = false;
	};

	static std::vector<Registration> gRegistrations;
	static std::map<Sexy::WidgetContainer*, Screen> gScreens;
	static size_t gNextInstance = 0;
	static bool gClosed = false;

	// 1051 的主虚表指针。含 ButtonListener 的界面还会写入第二张表，不能用它识别 Widget。
	static UIScreen GetType(uintptr_t theTable)
	{
		switch (theTable)
		{
		case 0x66DD90: return UIScreen::TitleScreen;
		case 0x665540: return UIScreen::GameSelector;
		case 0x656CA8: return UIScreen::Board;
		case 0x66D578: return UIScreen::SeedChooserScreen;
		case 0x657A18: return UIScreen::ChallengeScreen;
		case 0x655B90: return UIScreen::AwardScreen;
		case 0x658168: return UIScreen::CreditScreen;
		case 0x66F9D4: return UIScreen::Dialog;
		case 0x667ED0: return UIScreen::LawnDialog;
		case 0x6686B8: return UIScreen::NewOptionsDialog;
		case 0x66E4F8: return UIScreen::UserDialog;
		case 0x668840: return UIScreen::NewUserDialog;
		case 0x657E28: return UIScreen::ContinueDialog;
		case 0x668140: return UIScreen::GameOverDialog;
		case 0x66DAF0: return UIScreen::StoreScreen;
		case 0x6555C0: return UIScreen::AlmanacDialog;
		case 0x66D698: return UIScreen::ImitaterDialog;
		case 0x665678: return UIScreen::GameSelectorOverlay;
		case 0x6582A0: return UIScreen::CreditsOverlay;
		case 0x66DC40: return UIScreen::StoreScreenOverlay;
		default: return UIScreen::Any;
		}
	}

	static bool Matches(UIScreen theFilter, const UIScreenContext& theContext)
	{
		if (theFilter == UIScreen::Any)
			return theContext.mType < UIScreen::GameSelectorOverlay || theContext.mType == UIScreen::GameScene;
		if (theFilter == UIScreen::AllDialogs)
			return theContext.mDialog != nullptr;
		return theFilter == theContext.mType;
	}

	bool Register(UIScreen theType, IUIExtension* theExtension, ModInformation* theMod)
	{
		if (gClosed || !theMod || !theExtension || theExtension->GetVTableVersion() != 1 ||
			theType < UIScreen::Any || theType > UIScreen::GameScene)
			return false;

		for (const auto& aRegistration : gRegistrations)
			if (aRegistration.mExtension == theExtension && aRegistration.mType == theType)
				return false;

		gRegistrations.push_back({ theType, theExtension, theMod });
		return true;
	}

	static void Attach(Widget* theHost, UIScreen aType)
	{
		if (!theHost || !theHost->mWidgetManager || !theHost->mWidgetManager->mApp)
			return;
		if (aType == UIScreen::Any || gScreens.contains(theHost))
			return;

		auto aManager = theHost->mWidgetManager;
		auto aDialog = aType >= UIScreen::Dialog && aType <= UIScreen::ImitaterDialog ?
			static_cast<Sexy::Dialog*>(theHost) : nullptr;
		UIScreenContext aContext = { aType, static_cast<LawnApp*>(aManager->mApp), aManager,
			theHost, aDialog, aDialog ? aDialog->mId : -1 };
		// 必须在回调前登记。CreateWidget 和 AddWidget 都可能再次触发界面事件。
		auto anInstance = ++gNextInstance;
		gScreens.emplace(theHost, Screen{ aContext, anInstance });
		NewScreenManager::Added(aContext);
		auto current = gScreens.find(theHost);
		if (current == gScreens.end() || current->second.mInstance != anInstance) return;
		for (const auto& aRegistration : gRegistrations)
		{
			if (!Matches(aRegistration.mType, aContext))
				continue;

			ModResourceFiles::Scope aScope(*aRegistration.mMod);
			Widget* aChild = aRegistration.mExtension->CreateWidget(aContext);
			auto aScreen = gScreens.find(theHost);
			if (aChild && (aChild == theHost || aChild->mParent || aChild->mWidgetManager))
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s 的 UI 控件已挂接，跳过重复添加", aRegistration.mMod->mModId.c_str());
				aChild = nullptr;
			}
			if (aScreen == gScreens.end() || aScreen->second.mInstance != anInstance)
			{
				if (aChild)
				{
					aRegistration.mExtension->OnRemoved(aContext, aChild);
					aContext.mApp->SafeDeleteWidget(aChild);
				}
				return;
			}
			if (!aChild)
				continue;

			aScreen->second.mChildren.push_back({ &aRegistration, aChild });
			theHost->AddWidget(aChild);
			aScreen = gScreens.find(theHost);
			if (aScreen == gScreens.end() || aScreen->second.mInstance != anInstance)
				return;
		}
	}

	static void Added(Widget* theHost)
	{
		if (theHost)
			Attach(theHost, NewScreenManager::IsGameScene(theHost) ? UIScreen::GameScene :
				GetType(*reinterpret_cast<uintptr_t*>(theHost)));
	}

	static void Removing(Widget* theHost)
	{
		// RemoveAllWidgets 可能在界面关闭前就已移除并释放某个控件，此处不能再排队删除。
		auto aParent = gScreens.find(theHost->mParent);
		if (aParent != gScreens.end())
		{
			auto& aChildren = aParent->second.mChildren;
			auto it = std::find_if(aChildren.begin(), aChildren.end(),
				[theHost](const Child& child) { return child.mWidget == theHost; });
			if (it != aChildren.end())
			{
				auto aRegistration = it->mRegistration;
				auto aContext = aParent->second.mContext;
				aChildren.erase(it);
				ModResourceFiles::Scope aScope(*aRegistration->mMod);
				aRegistration->mExtension->OnRemoved(aContext, theHost);
			}
		}

		auto aScreen = gScreens.find(theHost);
		if (aScreen == gScreens.end() || aScreen->second.mRemoving)
			return;
		auto& aState = aScreen->second;
		aState.mRemoving = true;
		NewScreenManager::Removing(aState.mContext);

		// 在原版遍历 mWidgets 之前解除父子关系。按钮回调也能关闭界面，不能在调用栈中直接 delete。
		while (!aState.mChildren.empty())
		{
			auto aChild = aState.mChildren.back();
			aState.mChildren.pop_back();
			ModResourceFiles::Scope aScope(*aChild.mRegistration->mMod);
			theHost->RemoveWidget(aChild.mWidget);
			aChild.mRegistration->mExtension->OnRemoved(aState.mContext, aChild.mWidget);
			aState.mContext.mApp->SafeDeleteWidget(aChild.mWidget);
		}
		gScreens.erase(aScreen);
	}

	bool Init()
	{
		if (gClosed) return false;
		gClosed = true;
		if (gRegistrations.empty() && !NewScreenManager::NeedsUIHooks()) return true;

		// WidgetRemovedHelper 也会递归处理已存在的子界面。先保证移除路径可用。
		if (HookBegin((LPVOID)0x5397E0, [](HookAsm::Register& r) { Removing((Widget*)r.ecx); }) != ErrorOk)
			return false;

		// AddWidget 中 AddedToManager 返回，此时 mParent 和 mWidgetManager 均已赋值。
		if (HookBegin((LPVOID)0x537138, [](HookAsm::Register& r) { Added((Widget*)r.ebx); }) != ErrorOk)
			return false;

		// 父容器加入管理器时，原先就存在的子界面走 WidgetContainer::AddedToManager。
		return HookBegin((LPVOID)0x537B2B, [](HookAsm::Register& r) {
			Added(*(Widget**)(r.esi + 8));
			}, OriginalCodeLocation_Front) == ErrorOk;
	}
}
