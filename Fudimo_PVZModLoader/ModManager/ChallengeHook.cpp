#include "ChallengeHook.h"
#include "ReanimatorCacheHook.h"
#include "ChallengeDefinitions.h"
#include "NewChallengePageManager.h"
#include "ChallengePageTabs.h"
#include "GameCalls.h"
#include "MiniGameManager.h"
#include "ModResourceManager.h"
#include "ModUiStrings.h"
#include "../ModInterface/IModResource.h"
#include "../PVZ/PVZ.h"
#include "../PVZ/Lawn/ChallengeScreen.h"
#include "../PVZ/SexyAppFramework/Graphics.h"
#include "../PVZ/Lawn/Resources.h"
#include "../PVZ/SexyAppFramework/Image.h"
#include "../PVZ/SexyAppFramework/MemoryImage.h"
#include "../PVZ/SexyAppFramework/Rect.h"
#include "../PVZ/TodLib/TodCommon.h"
#include "../HookAsm/HookAsm.h"
#include "../PatchFunction.h"
#include <stdio.h>
#include <algorithm>
#include <new>

// ChallengeScreen keeps the vanilla grid. The tab strip selects vanilla or
// registered pages. MiniGameManager owns the in-game state.
namespace
{
	constexpr DWORD APP_GLOBAL = 0x6A9EC0;

	Sexy::Font*& FONT_DWARVENTODCRAFT12 = *(Sexy::Font**)0x6A72EC;

	// ChallengeScreen::ButtonDepress(this = listener at screen+0x88, id at [esp+4])
	constexpr DWORD CHALLENGE_SCREEN_BUTTONDEPRESS = 0x42F740;
	constexpr DWORD CHALLENGE_SCREEN_ADD_PAGES = 0x42F684;
	constexpr DWORD CHALLENGE_SCREEN_REMOVED = 0x42F6B0;
	constexpr DWORD LAWN_APP_UPDATEFRAMES = 0x452650;

	constexpr int CARD_FIRST_ID = 200;
	constexpr int CARD_LAST_ID = 271;
	constexpr int PAGE_BUTTON_FIRST_ID = 300;
	constexpr int PAGE_BUTTON_COUNT = ChallengePageTabs::MOD_TABS_PER_GROUP;
	constexpr int PREV_GROUP_ID = PAGE_BUTTON_FIRST_ID + PAGE_BUTTON_COUNT;
	constexpr int NEXT_GROUP_ID = PREV_GROUP_ID + 1;
	constexpr int ENTRIES_PER_PAGE = ChallengeDefinitions::SLOTS;

	constexpr int VANILLA_PAGES = ChallengePageTabs::VANILLA_PAGES;
	static_assert(VANILLA_PAGES == MAX_CHALLANGE_PAGES);

	ChallengeScreen* gScreen = nullptr;
	int gBank = 0;                    // 0 = vanilla pages, 1 = mod pages
	int gModPage = 0;                 // global mod page index (0 based)
	ChallengePageTabs gPageTabs;
	int gFirstCard = -1;
	Sexy::ButtonWidget* gExtraTabs[PAGE_BUTTON_COUNT - VANILLA_PAGES] = {};
	Sexy::ButtonWidget* gPrevGroup = nullptr;
	Sexy::ButtonWidget* gNextGroup = nullptr;
	Sexy::MemoryImage* gLeftArrow = nullptr;
	Sexy::MemoryImage* gCovers[ENTRIES_PER_PAGE] = {};

	// Button states saved while the mod pages are active, restored on exit.
	bool gSavedCardDisabled[NUM_CHALLENGE_MODES] = {};
	bool gSavedCardFinger[NUM_CHALLENGE_MODES] = {};
	bool gButtonStatesSaved = false;

	// Card clicks are deferred to the next frame (LawnApp::UpdateFrames) so the
	// challenge screen is not destroyed from inside its own mouse handler.
	int gLaunchRequest = -1;
	bool gDebugUi = false;

	LawnApp* GetLawnApp()
	{
		return *(LawnApp**)APP_GLOBAL;
	}

	int GetModCount()
	{
		return (int)ModResourceManager::GetMiniGames().size();
	}

	ChallengeDefinitions gDefinitions;

	bool InitChallengeDefinitions()
	{
		// 1051 按 GameMode 查定义时以表前一项为基址，选关按钮按下标从 0 开始。
		// 原版四页的按钮和奖杯遍历仍只处理前 72 项，避免越过固定大小的控件数组。
		static_assert(sizeof(ChallengeDefinition) == 0x18 && offsetof(ChallengeDefinition, mChallengeName) == 0x14);
		constexpr int aStride = sizeof(ChallengeDefinition);
		constexpr int aPage = offsetof(ChallengeDefinition, mPage);
		constexpr int aEnd = NUM_CHALLENGE_MODES * aStride;
		struct TableReference
		{
			DWORD mAddress;
			int mOffset;
		};
		constexpr TableReference aReferences[] = {
			// Board::DrawLevel、CutScene::StartLevelIntro、LawnGetCurrentLevelName、GameOverDialog
			{ 0x417F10, -aStride }, { 0x417F38, -aStride }, { 0x41802D, -aStride },
			{ 0x43B0ED, -aStride }, { 0x43B180, -aStride }, { 0x457D0E, -aStride },
			{ 0x417F09, -4 }, { 0x43B0E6, -4 }, { 0x45602E, -4 }, { 0x457D07, -4 },
			// ChallengeScreen、LawnApp::GetNumTrophies
			{ 0x42DF7A, aPage }, { 0x42E066, aEnd + aPage },
			{ 0x42E3E4, 0 }, { 0x42E425, aEnd }, { 0x42E459, 0 },
			{ 0x42E515, 0 }, { 0x42E541, aEnd }, { 0x42E5AA, 0 }, { 0x42E5D1, aEnd },
			{ 0x42E720, aPage + aStride }, { 0x42E7C9, aEnd + aPage + aStride },
			{ 0x42E8B6, 0 }, { 0x42E965, 0 }, { 0x42F834, 0 }, { 0x42F963, aEnd },
			{ 0x455BA6, 0 }, { 0x455C08, aEnd }
		};
		for (const auto& aRef : aReferences)
		{
			if (ReadMemoryType<DWORD>(aRef.mAddress) != 0x6A2BA0u + aRef.mOffset)
				return false;
		}

		// 1051 小游戏页的二十个 ButtonWidget 按行排列，Mod 页复用这一组。
		for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
		{
			if (gChallengeDefs[i].mPage == CHALLENGE_PAGE_CHALLENGE)
			{
				gFirstCard = i;
				break;
			}
		}
		if (gFirstCard < 0 || gFirstCard + ENTRIES_PER_PAGE > NUM_CHALLENGE_MODES)
			return false;
		for (int i = 0; i < ENTRIES_PER_PAGE; i++)
		{
			const auto& aDef = gChallengeDefs[gFirstCard + i];
			if (aDef.mPage != CHALLENGE_PAGE_CHALLENGE || aDef.mRow != i / ChallengeDefinitions::COLUMNS ||
				aDef.mCol != i % ChallengeDefinitions::COLUMNS)
				return false;
		}

		gDefinitions.Build(gChallengeDefs, ModResourceManager::GetMiniGames(), NewChallengePageManager::Count());
		gPageTabs = ChallengePageTabs(gDefinitions.GetModPageCount());
		DWORD aBase = (DWORD)gDefinitions.GetDefinitions();
		for (const auto& aRef : aReferences)
			WriteMemoryType(aRef.mAddress, aBase + aRef.mOffset);
		FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
		return true;
	}

	int GetEntryIndex(int theSlot)
	{
		return gDefinitions.GetEntryIndex(gModPage, theSlot);
	}

	// 直接在游戏堆上调用原版完整构造函数，避免重复构造 Widget 和字符串成员。
	Sexy::ButtonWidget* NewPageButton(ChallengeScreen* theScreen, int theId)
	{
		static_assert(sizeof(Sexy::ButtonWidget) == 0x120);
		using Constructor = Sexy::ButtonWidget* (__stdcall*)(void*, int, Sexy::ButtonListener*);
		auto aButton = ((Constructor)0x53F200)(::operator new(sizeof(Sexy::ButtonWidget)), theId, theScreen);
		aButton->mDoFinger = true;
		return aButton;
	}

	// 在创建控件或切换关卡页时准备单帧资源。后续由原版 Widget 和 DrawButton 使用。
	Sexy::MemoryImage* MakeButtonImage(int theWidth, int theHeight)
	{
		// 窗口渲染器可以没有 DirectDraw 设备。临时图只分配像素，避免创建 DD 表面。
		static_assert(sizeof(Sexy::MemoryImage) == 0x6C);
		using Constructor = Sexy::MemoryImage* (__stdcall*)(void*);
		auto aImage = ((Constructor)0x5900F0)(::operator new(sizeof(Sexy::MemoryImage)));
		aImage->Create(theWidth, theHeight);
		return aImage;
	}

	Sexy::MemoryImage* MakeLeftArrow(Sexy::MemoryImage* theArrow)
	{
		// 1051 的 MemoryImage 沿用 Image::BltMirror 空实现。逐行复制保留原始颜色和透明度。
		auto aSrc = theArrow->GetBits();
		if (!aSrc)
			return nullptr;
		int aWidth = theArrow->mWidth;
		auto aImage = MakeButtonImage(aWidth, theArrow->mHeight);
		auto aDest = aImage->GetBits();
		if (!aDest)
		{
			delete aImage;
			return nullptr;
		}
		for (int y = 0; y < theArrow->mHeight; y++)
		{
			std::reverse_copy(aSrc, aSrc + aWidth, aDest);
			aSrc += aWidth;
			aDest += aWidth;
		}
		aImage->BitsChanged();
		return aImage;
	}

	Sexy::MemoryImage* MakeCover(Sexy::Image* theImage, int theWidth, int theHeight)
	{
		if (theWidth <= 0 || theHeight <= 0 || theImage->mWidth <= 0 || theImage->mHeight <= 0)
			return nullptr;
		auto aImage = MakeButtonImage(theWidth, theHeight);
		Sexy::Rect aSrc(0, 0, theImage->mWidth, theImage->mHeight);
		Sexy::Rect aDest(0, 0, theWidth, theHeight);
		aImage->StretchBlt(theImage, aDest, aSrc, aDest, Sexy::Color::White, Sexy::Graphics::DRAWMODE_NORMAL, false);
		return aImage;
	}

	void ClearCovers()
	{
		for (auto& aCover : gCovers)
		{
			delete aCover;
			aCover = nullptr;
		}
	}

	int GetCurrentTab(ChallengeScreen* theScreen)
	{
		return gBank ? VANILLA_PAGES + gModPage : (int)theScreen->mPageIndex;
	}

	void UpdatePageButtons(ChallengeScreen* theScreen)
	{
		int aCurrent = GetCurrentTab(theScreen);
		for (int i = 0; i < PAGE_BUTTON_COUNT; i++)
		{
			auto aButton = i < VANILLA_PAGES ? theScreen->mPageButton[i] : gExtraTabs[i - VANILLA_PAGES];
			int aTab = gPageTabs.GetButtonTab(i);
			aButton->SetVisible(aTab >= 0);
			if (aTab < 0)
				continue;

			char aLabel[48];
			ModUiStrings::FormatPageTab(aLabel, sizeof(aLabel), aTab);
			// std_string_PVZ 没有深拷贝赋值运算符，按游戏的字符串生命周期更新。
			aButton->mLabel.~std_string_PVZ();
			auto label = NewChallengePageManager::Label(aTab);
			new (&aButton->mLabel) std_string_PVZ(label ? label : aLabel);
			aButton->SetColor(Sexy::ButtonWidget::COLOR_LABEL,
				aTab == aCurrent ? Sexy::Color(64, 64, 64) : Sexy::Color(255, 240, 0));
			aButton->SetDisabled(aTab == aCurrent);
			// 与原版页码的中心线一致，缩小命中区，避开最后一行关卡。
			int aCenter = gPageTabs.GetCenterX(i);
			int aLeft = aCenter - 30;
			int aRight = aCenter + 30;
			if (gPrevGroup)
				aLeft = (std::max)(aLeft, gPrevGroup->mX + gPrevGroup->mWidth);
			if (gNextGroup)
				aRight = (std::min)(aRight, gNextGroup->mX);
			aButton->Resize(aCenter - 30, 565, 60, 25);
			aButton->mMouseInsets.mLeft = aLeft - (aCenter - 30);
			aButton->mMouseInsets.mRight = aCenter + 30 - aRight;
		}
	}

	Sexy::ButtonWidget* AddArrow(ChallengeScreen* theScreen, int theId, int theX, Sexy::Image* theImage)
	{
		auto aButton = NewPageButton(theScreen, theId);
		aButton->mButtonImage = theImage;
		// 不指定独立按下图，ButtonWidget 自动偏移普通贴图。
		aButton->Resize(theX, ChallengePageTabs::ARROW_Y, theImage->mWidth, theImage->mHeight);
		theScreen->AddWidget(aButton);
		return aButton;
	}

	void AddPageButtons(ChallengeScreen* theScreen)
	{
		if (gScreen == theScreen)
			return;
		gScreen = theScreen;
		for (int i = VANILLA_PAGES; i < PAGE_BUTTON_COUNT; i++)
		{
			auto aButton = NewPageButton(theScreen, PAGE_BUTTON_FIRST_ID + i);
			gExtraTabs[i - VANILLA_PAGES] = aButton;
			aButton->mButtonImage = aButton->mOverImage = aButton->mDownImage = Sexy::IMAGE_BLANK;
			aButton->SetFont(Sexy::FONT_BRIANNETOD12);
			aButton->SetColor(Sexy::ButtonWidget::COLOR_LABEL_HILITE, Sexy::Color(220, 220, 0));
			theScreen->AddWidget(aButton);
		}
		auto aArrow = Sexy::IMAGE_ZEN_NEXTGARDEN;
		if (aArrow && aArrow->mWidth > 0 && aArrow->mHeight > 0)
		{
			gLeftArrow = MakeLeftArrow(static_cast<Sexy::MemoryImage*>(aArrow));
			if (gLeftArrow)
				gPrevGroup = AddArrow(theScreen, PREV_GROUP_ID, ChallengePageTabs::ARROW_LEFT_X, gLeftArrow);
			gNextGroup = AddArrow(theScreen, NEXT_GROUP_ID, ChallengePageTabs::ARROW_RIGHT_X, aArrow);
		}
		UpdatePageButtons(theScreen);
	}

	void SaveButtonStates(ChallengeScreen* theScreen)
	{
		if (theScreen == nullptr || gButtonStatesSaved)
		{
			return;
		}
		for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
		{
			Sexy::ButtonWidget* aButton = theScreen->mChallengeButtons[i];
			gSavedCardDisabled[i] = aButton->mDisabled;
			gSavedCardFinger[i] = aButton->mDoFinger;
		}
		gButtonStatesSaved = true;
	}

	void RestoreButtonStates(ChallengeScreen* theScreen)
	{
		if (theScreen == nullptr || !gButtonStatesSaved)
		{
			return;
		}
		for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
		{
			Sexy::ButtonWidget* aButton = theScreen->mChallengeButtons[i];
			aButton->mDisabled = gSavedCardDisabled[i];
			aButton->mDoFinger = gSavedCardFinger[i];
		}
		gButtonStatesSaved = false;
	}

	void RemovePageButtons(ChallengeScreen* theScreen)
	{
		if (theScreen != gScreen)
			return;
		if (gBank) NewChallengePageManager::Notify(theScreen, GetCurrentTab(theScreen), false);
		if (theScreen != gScreen) return;
		gScreen = nullptr;
		auto RemoveButton = [theScreen](Sexy::ButtonWidget*& theButton) {
			if (!theButton)
				return;
			theScreen->RemoveWidget(theButton);
			delete theButton;
			theButton = nullptr;
		};
		for (auto& aButton : gExtraTabs)
			RemoveButton(aButton);
		RemoveButton(gPrevGroup);
		RemoveButton(gNextGroup);
		delete gLeftArrow;
		gLeftArrow = nullptr;
		ClearCovers();
		gPageTabs.Reset();
		gBank = gModPage = 0;
		gLaunchRequest = -1;
		if (gButtonStatesSaved)
		{
			GameCalls::UpdateChallengeScreenButtons(theScreen);
			RestoreButtonStates(theScreen);
		}
	}

	void SelectTab(ChallengeScreen* theScreen, int theTab)
	{
		if (theTab < 0 || theTab >= gPageTabs.GetTabCount() || NewChallengePageManager::Notifying(theScreen))
			return;

		int previous = GetCurrentTab(theScreen);
		if (previous != theTab) NewChallengePageManager::Notify(theScreen, previous, false);
		if (theScreen != gScreen) return;
		ClearCovers();
		if (theTab < VANILLA_PAGES)
		{
			gBank = gModPage = 0;
			theScreen->mPageIndex = (ChallengePage)theTab;
			GameCalls::UpdateChallengeScreenButtons(theScreen);
			RestoreButtonStates(theScreen);
		}
		else
		{
			SaveButtonStates(theScreen);
			gBank = 1;
			gModPage = theTab - VANILLA_PAGES;
			theScreen->mPageIndex = CHALLENGE_PAGE_CHALLENGE;
			GameCalls::UpdateChallengeScreenButtons(theScreen);
			auto aSheet = Sexy::IMAGE_CHALLENGE_THUMBNAILS;
			for (int i = 0; i < ENTRIES_PER_PAGE; i++)
			{
				auto aButton = theScreen->mChallengeButtons[gFirstCard + i];
				int aEntry = GetEntryIndex(i);
				aButton->mVisible = aEntry >= 0;
				aButton->mDisabled = aEntry < 0;
				aButton->mDoFinger = aEntry >= 0;
				if (aEntry < 0 || !aSheet)
					continue;
				auto aCover = ModResourceManager::GetMiniGames()[aEntry].GetCoverImage();
				if (aCover)
					gCovers[i] = MakeCover(aCover, aSheet->GetCelWidth(), aSheet->GetCelHeight());
			}
		}
		UpdatePageButtons(theScreen);
		if (theTab != previous) NewChallengePageManager::Notify(theScreen, theTab, true);
	}

	void StartModMiniGameNow(int theEntry)
	{
		LawnApp* aApp = GetLawnApp();
		if (aApp == nullptr || theEntry < 0 || theEntry >= GetModCount())
		{
			return;
		}
		if (!gScreen || aApp->mChallengeScreen != gScreen)
		{
			return;
		}
		const auto aTabs = gPageTabs;
		const int aPage = gModPage;
		MiniGameManager::StartGame(aApp, theEntry);
		// 取消清理或读档失败时，游戏已重新创建选关窗口。
		if (gScreen && aApp->mChallengeScreen == gScreen && !aApp->mBoard)
		{
			gPageTabs = aTabs;
			SelectTab(aApp->mChallengeScreen, VANILLA_PAGES + aPage);
		}
	}
}

// 新增关卡复用当前页的 20 个控件。其他页没有对应的 Widget，不能返回错误页的按钮。
int ChallengeHook::GetModButtonIndex(ChallengeScreen* theScreen, int theEntry)
{
	if (!gBank || gScreen != theScreen || gFirstCard < 0 || theEntry < 0) return -1;
	for (int i = 0; i < ENTRIES_PER_PAGE; ++i)
		if (GetEntryIndex(i) == theEntry) return gFirstCard + i;
	return -1;
}

Sexy::ButtonWidget** ChallengeHook::GetPageButton(ChallengeScreen* screen, int page)
{
	if (!screen) return nullptr;
	if (screen != gScreen)
		return (unsigned)page < VANILLA_PAGES ? &screen->mPageButton[page] : nullptr;
	int i = gPageTabs.GetButtonIndex(page);
	if (i < 0) return nullptr;
	return i < VANILLA_PAGES ? &screen->mPageButton[i] : &gExtraTabs[i - VANILLA_PAGES];
}

ChallengePage ChallengeScreen::GetCurrentPage() const
{
	return this == gScreen && gBank ? (ChallengePage)(VANILLA_PAGES + gModPage) : mPageIndex;
}

bool ChallengeScreen::SetPage(ChallengePage page)
{
	if (this != gScreen || page < 0 || page >= gPageTabs.GetTabCount() || NewChallengePageManager::Notifying(this)) return false;
	gPageTabs.Reveal(page);
	SelectTab(this, page);
	return this == gScreen && GetCurrentPage() == page;
}

void ChallengeHook::InitHooks()
{
	if (ModResourceManager::GetMiniGames().empty() && !NewChallengePageManager::Count())
	{
		// 冒险、生存等模式可以单独使用全局事件，不创建小游戏页和按钮。
		if (MiniGameManager::NeedsBoardHooks() && !MiniGameManager::InitHooks())
			MessageBoxA(nullptr, "关卡事件初始化失败，请检查游戏版本和其他 Mod。", "Fudimo", MB_ICONERROR);
		return;
	}

	char aDebugValue[8] = {};
	gDebugUi = GetEnvironmentVariableA("FUDIMO_DEBUG_UI", aDebugValue, sizeof(aDebugValue)) > 0;
	if (!InitChallengeDefinitions() || !MiniGameManager::InitHooks())
	{
		MessageBoxA(nullptr, "小游戏初始化失败，已停用 Mod 关卡。请检查游戏版本和其他 Mod。", "Fudimo", MB_ICONERROR);
		return;
	}

	// ShowChallengeScreen 的参数保留实际页号。只改传给原版构造函数的副本，
	// 等 Widget 全部加入后再切到指定页，避免原版按页号访问固定数组。
	HookBegin((LPVOID)0x44FC6C, [](Register& reg) {
		if (*(int*)reg.esp >= VANILLA_PAGES) *(int*)reg.esp = CHALLENGE_PAGE_CHALLENGE;
		}, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x44FCE4, [](Register& reg) {
		auto page = *(ChallengePage*)(reg.esp + 0x14);
		if (gScreen && page >= VANILLA_PAGES) gScreen->SetPage(page);
		});

	// AddedToManager 已经加入关卡卡片，接下来原版会加入自己的四个页码。
	HookBegin((LPVOID)CHALLENGE_SCREEN_ADD_PAGES, [](Register& reg) {
		AddPageButtons((ChallengeScreen*)reg.esi);
		});
	HookBegin((LPVOID)CHALLENGE_SCREEN_REMOVED, [](Register& reg) {
		RemovePageButtons((ChallengeScreen*)reg.ecx);
		});

	// 所有控件共用 ChallengeScreen 的 ButtonListener，按下、音效和取消由游戏处理。
	HookBegin((LPVOID)CHALLENGE_SCREEN_BUTTONDEPRESS, [](Register& reg) {
		auto aScreen = static_cast<ChallengeScreen*>((Sexy::ButtonListener*)reg.ecx);
		if (!gScreen || aScreen != gScreen)
			return;

		int aId = *(int*)(reg.esp + 4);
		if (aId == PREV_GROUP_ID || aId == NEXT_GROUP_ID)
		{
			gPageTabs.Scroll(aId == PREV_GROUP_ID ? -1 : 1);
			UpdatePageButtons(aScreen);
		}
		else if (aId >= PAGE_BUTTON_FIRST_ID && aId < PAGE_BUTTON_FIRST_ID + PAGE_BUTTON_COUNT)
		{
			SelectTab(aScreen, gPageTabs.GetButtonTab(aId - PAGE_BUTTON_FIRST_ID));
		}
		else if (gBank && aId >= CARD_FIRST_ID && aId <= CARD_LAST_ID)
		{
			// 等 ButtonWidget::MouseUp 返回后再销毁选关窗口。
			if (gLaunchRequest < 0)
				gLaunchRequest = GetEntryIndex(aId - CARD_FIRST_ID - gFirstCard);
		}
		else
			return;
		reg.eip = Asm_Ret(4);
		});

	// 1051 DrawButton 已从 mChallengeButtons 取得可见控件、位置和按下偏移。
	// 将本次绘制的定义换成 Mod 关卡，跳过原版模板的解锁判断。
	HookBegin((LPVOID)0x42E998, [](Register& reg) {
		if (!gBank || (ChallengeScreen*)reg.edi != gScreen)
			return;
		int aEntry = GetEntryIndex((int)reg.esi - gFirstCard);
		if (aEntry < 0)
		{
			reg.eip = 0x42F142;
			return;
		}
		int aIndex = ModResourceManager::GetMiniGames()[aEntry].mGameMode - 1;
		*(ChallengeDefinition**)(reg.esp + 0x1C) = &gChallengeDefs[aIndex];
		// 后面两处按索引判断是否正在解锁。此时已经完成对固定控件数组的访问。
		reg.esi = aIndex;
		*(int*)(reg.esp + 0xD4) = aIndex;
		reg.eip = 0x42EA2F;
		});

	// 原版 DrawImageCel 的图集在 ECX，列号在栈上。自定义封面使用单帧图集。
	HookBegin((LPVOID)0x42EA6C, [](Register& reg) {
		if (!gBank || (ChallengeScreen*)reg.edi != gScreen)
			return;
		auto aDef = *(ChallengeDefinition**)(reg.esp + 0x24);
		int aSlot = aDef->mRow * ChallengeDefinitions::COLUMNS + aDef->mCol;
		if (aSlot >= 0 && aSlot < ENTRIES_PER_PAGE && gCovers[aSlot])
		{
			reg.ecx = (DWORD)gCovers[aSlot];
			*(int*)(reg.esp + 4) = 0;
		}
		}, OriginalCodeLocation_Front);

	// 在访问 PlayerInfo 的定长记录数组之前分流，继续使用原版奖杯和字符串清理代码。
	HookBegin((LPVOID)0x42ED43, [](Register& reg) {
		if (!gBank || (ChallengeScreen*)reg.edi != gScreen)
			return;
		auto aDef = *(ChallengeDefinition**)(reg.esp + 0x1C);
		int aEntry = GetEntryIndex(aDef->mRow * ChallengeDefinitions::COLUMNS + aDef->mCol);
		reg.eip = aEntry >= 0 && MiniGameManager::HasBeaten(gScreen->mApp, aEntry) ? 0x42EE82 : 0x42F115;
		});

	// 1051 ChallengeScreen::Draw 已压入 [PICK_CHALLENGE] 的长度和地址。
	// 仅替换这次赋值的参数，字符串构造、翻译、居中和释放都沿用原版。
	HookBegin((LPVOID)0x42F299, [](Register& reg) {
		if (!gBank || (ChallengeScreen*)reg.edi != gScreen)
			return;
		const char* title = NewChallengePageManager::Title(GetCurrentTab(gScreen));
		if (!title) title = ModUiStrings::MOD_MINI_GAME_TITLE;
		*(const char**)reg.esp = title;
		*(size_t*)(reg.esp + 4) = strlen(title);
		}, OriginalCodeLocation_Front);

	// 独立页只统计本页，普通 Mod 页仍合并统计。跳过原版 GetNumTrophies 和固定总数分支，
	// 在原版 "%d/%d" 格式化入口交回已获得数、总数和清零后的 EBX。
	HookBegin((LPVOID)0x42F376, [](Register& reg) {
		if (!gBank || (ChallengeScreen*)reg.eax != gScreen)
			return;
		bool separate = NewChallengePageManager::Registered(GetCurrentTab(gScreen));
		int aTotal = 0, aBeaten = 0;
		for (int i = 0; i < (separate ? ENTRIES_PER_PAGE : GetModCount()); ++i)
		{
			int entry = separate ? GetEntryIndex(i) : i;
			if (entry < 0 || (!separate && ModResourceManager::GetMiniGames()[entry].mRegisteredPage)) continue;
			++aTotal;
			if (MiniGameManager::HasBeaten(gScreen->mApp, entry)) ++aBeaten;
		}
		reg.eax = aBeaten;
		reg.ecx = aTotal;
		reg.ebx = 0;
		reg.eip = 0x42F3A5;
		});

	// Mod 页隐藏原版模板的锁定提示。
	HookBegin((LPVOID)0x42F4E4, [](Register& reg) {
		if (gDebugUi && gScreen)
		{
			char aDebug[96];
			sprintf_s(aDebug, "tab=%d first=%d count=%d screen=%p",
				GetCurrentTab(gScreen), gPageTabs.GetTab(0), gPageTabs.GetVisibleCount(), (void*)gScreen);
			std_string_PVZ aLabel(aDebug);
			TodDrawStringFix((Sexy::Graphics*)reg.esi, aLabel, 400, 90, FONT_DWARVENTODCRAFT12,
				Sexy::Color(255, 0, 0), DS_ALIGN_CENTER);
		}
		if (gBank && *(ChallengeScreen**)(reg.esp + 0x20) == gScreen)
			reg.eip = 0x42F4F6;
		});

	// LawnApp::UpdateFrames: run a deferred minigame launch outside of the
	// challenge screen's own mouse/update call stack.
	HookBegin((LPVOID)LAWN_APP_UPDATEFRAMES, [](Register& reg) {
		ReanimatorCacheHook::Update();
		if (gLaunchRequest >= 0)
		{
			int aEntry = gLaunchRequest;
			gLaunchRequest = -1;
			StartModMiniGameNow(aEntry);
		}
		});
}
