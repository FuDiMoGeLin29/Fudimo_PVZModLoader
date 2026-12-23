#include "ChallengeHook.h"
#include "ChallengeDefinitions.h"
#include "ChallengePageTabs.h"
#include "GameCalls.h"
#include "MiniGameManager.h"
#include "ModResourceManager.h"
#include "ModUiStrings.h"
#include "../ModInterface/IModResource.h"
#include "../PVZ/PVZ.h"
#include "../PVZ/ChallengeScreen.h"
#include "../PVZ/Graphics.h"
#include "../PVZ/Resources.h"
#include "../PVZ/Image.h"
#include "../PVZ/Rect.h"
#include "../PVZ/TodCommon.h"
#include "../HookAsm/HookAsm.h"
#include "../PatchFunction.h"
#include <stdio.h>
#include <string>
#include <vector>

// ChallengeScreen keeps the vanilla grid. The tab strip selects vanilla or
// registered pages. MiniGameManager owns the in-game state.
namespace
{
	constexpr DWORD APP_GLOBAL = 0x6A9EC0;

	// Image / font globals that the PVZ wrappers do not expose yet. Addresses
	// come from ChallengeScreen::Draw (0x42F160) and DrawButton (0x42E920).
	Sexy::Image*& IMAGE_CHALLENGE_BACKGROUND = *(Sexy::Image**)0x6A780C;
	Sexy::Image*& IMAGE_TROPHY = *(Sexy::Image**)0x6A71C8;
	// 0x6A7860 is drawn at (x-6, y-2) right after HasBeatenChallenge() in
	// DrawButton, i.e. it is the minigame trophy (not the lock at 0x6A74B4).
	Sexy::Image*& IMAGE_MINIGAME_TROPHY = *(Sexy::Image**)0x6A7860;
	Sexy::Font*& FONT_HOUSEOFTERROR28 = *(Sexy::Font**)0x6A7714;
	Sexy::Font*& FONT_DWARVENTODCRAFT12 = *(Sexy::Font**)0x6A72EC;

	// ChallengeScreen::ButtonDepress(this = listener at screen+0x88, id at [esp+4])
	constexpr DWORD CHALLENGE_SCREEN_BUTTONDEPRESS = 0x42F740;
	constexpr DWORD CHALLENGE_SCREEN_DRAWBUTTON = 0x42E920;
	constexpr DWORD CHALLENGE_SCREEN_UPDATE = 0x42F510;
	// Widget::MouseDown(int x, int y, int theClickCount) as called by
	// WidgetManager::MouseDown through vtable slot +0xD8. (The 4 argument
	// overload at 0x539E30 is an empty stub the manager never calls.)
	constexpr DWORD WIDGET_MOUSEDOWN = 0x539DD0;
	constexpr DWORD LAWN_APP_UPDATEFRAMES = 0x452650;

	constexpr int CARD_FIRST_ID = 200;
	constexpr int CARD_LAST_ID = 271;
	constexpr int PAGE_BUTTON_FIRST_ID = 300;
	constexpr int PAGE_BUTTON_LAST_ID = 303;
	constexpr int ENTRIES_PER_PAGE = ChallengeDefinitions::SLOTS;

	// Vanilla card grid (ChallengeScreen ctor, challenge/limbo/puzzle pages).
	constexpr int CARD_POS_X = 38;
	constexpr int CARD_POS_Y = 93;
	constexpr int CARD_STEP_X = 155;
	constexpr int CARD_STEP_Y = 119;
	constexpr int CARD_WIDTH = 104;
	constexpr int CARD_HEIGHT = 115;

	constexpr int VANILLA_PAGES = ChallengePageTabs::VANILLA_PAGES;
	static_assert(VANILLA_PAGES == MAX_CHALLANGE_PAGES);

	// Region repainted with the vanilla background before custom text is drawn.
	constexpr int TITLE_PAINT_X = 100;
	constexpr int TITLE_PAINT_Y = 18;
	constexpr int TITLE_PAINT_W = 600;
	constexpr int TITLE_PAINT_H = 70;
	constexpr int TROPHY_PAINT_X = 700;
	constexpr int TROPHY_PAINT_Y = 16;
	constexpr int TROPHY_PAINT_W = 96;
	constexpr int TROPHY_PAINT_H = 76;

	uintptr_t gScreen = 0;
	int gBank = 0;                    // 0 = vanilla pages, 1 = mod pages
	int gModPage = 0;                 // global mod page index (0 based)
	ChallengePageTabs gPageTabs;
	int gSavedVanillaPage = (int)CHALLENGE_PAGE_CHALLENGE;
	int gPageFirst[VANILLA_PAGES] = { -1, -1, -1, -1 };
	int gPageCount[VANILLA_PAGES] = { 0, 0, 0, 0 };
	bool gPagesScanned = false;

	// Button states saved while the mod pages are active, restored on exit.
	bool gSavedCardDisabled[NUM_CHALLENGE_MODES] = {};
	bool gSavedCardFinger[NUM_CHALLENGE_MODES] = {};
	bool gButtonStatesSaved = false;

	// Card clicks are deferred to the next frame (LawnApp::UpdateFrames) so the
	// challenge screen is not destroyed from inside its own mouse handler.
	int gLaunchRequest = -1;

	// Optional on screen counters (FUDIMO_DEBUG_UI=1) used while validating the
	// hook wiring; they are not drawn in normal play.
	bool gDebugUi = false;
	int gDebugUpdateCalls = 0;
	int gDebugMouseDownCalls = 0;
	int gDebugMouseDownOnScreen = 0;
	int gDebugArrowHits = 0;
	// Tracks whether the hand cursor was set by the page tab/arrow row, so it
	// can be restored when the mouse leaves that row.
	bool gPageHandCursor = false;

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

		gDefinitions.Build(gChallengeDefs, ModResourceManager::GetMiniGames());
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

	ChallengeScreen* GetChallengeScreen()
	{
		return (ChallengeScreen*)gScreen;
	}

	void ScanVanillaPages()
	{
		if (gPagesScanned)
		{
			return;
		}
		gPagesScanned = true;
		for (int p = 0; p < VANILLA_PAGES; p++)
		{
			gPageFirst[p] = -1;
			gPageCount[p] = 0;
		}
		for (int i = 0; i < NUM_CHALLENGE_MODES; i++)
		{
			int aPage = (int)gChallengeDefs[i].mPage;
			if (aPage >= 0 && aPage < VANILLA_PAGES)
			{
				if (gPageFirst[aPage] < 0)
				{
					gPageFirst[aPage] = i;
				}
				gPageCount[aPage]++;
			}
		}
	}

	// -----------------------------------------------------------------------
	// Button state helpers
	// -----------------------------------------------------------------------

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

	void EnableCurrentPageButtons(ChallengeScreen* theScreen)
	{
		int aPage = (int)theScreen->mPageIndex;
		if (aPage < 0 || aPage >= VANILLA_PAGES || gPageFirst[aPage] < 0)
		{
			return;
		}
		for (int i = 0; i < ENTRIES_PER_PAGE; i++)
		{
			Sexy::ButtonWidget* aButton = theScreen->mChallengeButtons[gPageFirst[aPage] + i];
			bool aHasGame = GetEntryIndex(i) >= 0;
			aButton->mDisabled = !aHasGame;
			aButton->mDoFinger = aHasGame;
		}
		// The vanilla page buttons are replaced by the hand drawn tab row
		// (four vanilla pages + N mod pages): no draw, no hit test.
		for (int i = 0; i < VANILLA_PAGES; i++)
		{
			Sexy::ButtonWidget* aButton = theScreen->mPageButton[i];
			aButton->mBtnNoDraw = true;
			aButton->mVisible = false;
		}
	}

	void HideVanillaPageTabs(ChallengeScreen* theScreen)
	{
		if (theScreen == nullptr)
		{
			return;
		}
		for (int i = 0; i < VANILLA_PAGES; i++)
		{
			Sexy::ButtonWidget* aButton = theScreen->mPageButton[i];
			aButton->mBtnNoDraw = true;
			aButton->mVisible = false;
		}
	}

	// 原版页编号为 0 到 3，Mod 页从 4 开始。只有点击页码才切换上方关卡。
	void EnterModMode(ChallengeScreen* theScreen)
	{
		if (theScreen == nullptr)
		{
			return;
		}
		if (gBank == 0)
		{
			gSavedVanillaPage = (int)theScreen->mPageIndex;
			SaveButtonStates(theScreen);
		}
		gBank = 1;
		// The challenge card grid geometry is used for the mod pages.
		theScreen->mPageIndex = CHALLENGE_PAGE_CHALLENGE;
	}

	void ExitModMode(ChallengeScreen* theScreen, int theVanillaPage)
	{
		if (theScreen == nullptr)
		{
			return;
		}
		gBank = 0;
		gModPage = 0;
		if (theVanillaPage < 0 || theVanillaPage >= VANILLA_PAGES)
		{
			theVanillaPage = gSavedVanillaPage;
		}
		theScreen->mPageIndex = (ChallengePage)theVanillaPage;
		GameCalls::UpdateChallengeScreenButtons(theScreen);
		RestoreButtonStates(theScreen);
	}

	void SelectTab(ChallengeScreen* theScreen, int theTab)
	{
		if (theScreen == nullptr)
		{
			return;
		}
		if (theTab < 0 || theTab >= gPageTabs.GetTabCount())
		{
			return;
		}
		if (theTab < VANILLA_PAGES)
		{
			ExitModMode(theScreen, theTab);
			return;
		}
		EnterModMode(theScreen);
		gModPage = theTab - VANILLA_PAGES;
		GameCalls::UpdateChallengeScreenButtons(theScreen);
		EnableCurrentPageButtons(theScreen);
	}

	// -----------------------------------------------------------------------
	// Drawing
	// -----------------------------------------------------------------------

	void DrawCel(Sexy::Graphics* theGraphics, Sexy::Image* theImage, int theX, int theY, int theCel)
	{
		if (theGraphics == nullptr || theImage == nullptr)
		{
			return;
		}
		int aCelWidth = theImage->GetCelWidth();
		int aCelHeight = theImage->GetCelHeight();
		if (aCelWidth <= 0 || aCelHeight <= 0)
		{
			return;
		}
		int aColumns = theImage->GetWidth() / aCelWidth;
		if (aColumns <= 0 || theCel < 0 || theCel / aColumns >= theImage->GetHeight() / aCelHeight)
		{
			return;
		}
		Sexy::Rect aSrc;
		aSrc.mX = aCelWidth * (theCel % aColumns);
		aSrc.mY = aCelHeight * (theCel / aColumns);
		aSrc.mWidth = aCelWidth;
		aSrc.mHeight = aCelHeight;
		theGraphics->DrawImage(theImage, theX, theY, aSrc);
	}

	void DrawCardName(Sexy::Graphics* theGraphics, const std::string& theName, int theX, int theY, bool theHighlight)
	{
		Sexy::Color aColor = theHighlight ? Sexy::Color(250, 40, 40) : Sexy::Color(42, 42, 90);
		if (theName.size() < 13)
		{
			std_string_PVZ aLabel(theName.c_str());
			TodDrawString(theGraphics, aLabel, theX, theY + 96, Sexy::FONT_BRIANNETOD12, aColor, DS_ALIGN_CENTER);
			return;
		}

		// Same two line rule as the vanilla card: prefer a space in the second
		// half, otherwise the first space in the whole name.
		size_t aHalf = theName.size() / 2;
		if (aHalf > 0)
		{
			aHalf--;
		}
		size_t aSplit = theName.find(' ', aHalf);
		if (aSplit == std::string::npos)
		{
			aSplit = theName.find(' ');
		}
		std::string aLine1 = aSplit == std::string::npos ? theName : theName.substr(0, aSplit);
		std::string aLine2 = aSplit == std::string::npos ? std::string() : theName.substr(aSplit + 1);
		std_string_PVZ aLabel1(aLine1.c_str());
		TodDrawString(theGraphics, aLabel1, theX, theY + 88, Sexy::FONT_BRIANNETOD12, aColor, DS_ALIGN_CENTER);
		if (!aLine2.empty())
		{
			std_string_PVZ aLabel2(aLine2.c_str());
			TodDrawString(theGraphics, aLabel2, theX, theY + 102, Sexy::FONT_BRIANNETOD12, aColor, DS_ALIGN_CENTER);
		}
	}

	void DrawModCard(ChallengeScreen* theScreen, Sexy::Graphics* theGraphics, int theDefIndex, int theEntry)
	{
		const std::vector<ModMiniGameInfo>& aMiniGames = ModResourceManager::GetMiniGames();
		if (theEntry < 0 || theEntry >= (int)aMiniGames.size())
		{
			return;
		}
		const ModMiniGameInfo& aInfo = aMiniGames[theEntry];

		int aPosX = CARD_POS_X + gChallengeDefs[theDefIndex].mCol * CARD_STEP_X;
		int aPosY = CARD_POS_Y + gChallengeDefs[theDefIndex].mRow * CARD_STEP_Y;
		Sexy::ButtonWidget* aButton = theScreen->mChallengeButtons[theDefIndex];
		bool aHighlight = aButton != nullptr && aButton->mIsOver;

		// Cover / thumbnail, exactly where the vanilla cards place theirs.
		int aCelWidth = 78;
		int aCelHeight = 78;
		if (Sexy::IMAGE_CHALLENGE_THUMBNAILS != nullptr &&
			Sexy::IMAGE_CHALLENGE_THUMBNAILS->GetCelWidth() > 0 &&
			Sexy::IMAGE_CHALLENGE_THUMBNAILS->GetCelHeight() > 0)
		{
			aCelWidth = Sexy::IMAGE_CHALLENGE_THUMBNAILS->GetCelWidth();
			aCelHeight = Sexy::IMAGE_CHALLENGE_THUMBNAILS->GetCelHeight();
		}
		if (aInfo.mCoverImage != nullptr)
		{
			theGraphics->DrawImage(aInfo.mCoverImage, aPosX + 13, aPosY + 4, aCelWidth, aCelHeight);
		}
		else
		{
			DrawCel(theGraphics, Sexy::IMAGE_CHALLENGE_THUMBNAILS, aPosX + 13, aPosY + 4, aInfo.mIconIndex);
		}

		// Window frame: highlighted frame while the mouse is over the card,
		// plain frame otherwise (vanilla behaviour).
		if (Sexy::IMAGE_CHALLENGE_WINDOW != nullptr && Sexy::IMAGE_CHALLENGE_WINDOW_HIGHLIGHT != nullptr)
		{
			theGraphics->DrawImage(aHighlight ? Sexy::IMAGE_CHALLENGE_WINDOW : Sexy::IMAGE_CHALLENGE_WINDOW_HIGHLIGHT,
				aPosX - 6, aPosY - 2);
		}

		LawnApp* aApp = GetLawnApp();
		if (aApp != nullptr && IMAGE_MINIGAME_TROPHY != nullptr &&
			MiniGameManager::HasBeaten(aApp, theEntry))
		{
			theGraphics->DrawImage(IMAGE_MINIGAME_TROPHY, aPosX - 6, aPosY - 2);
		}

		DrawCardName(theGraphics, aInfo.mName, aPosX + 52, aPosY, aHighlight);
	}

	void RepaintBackground(Sexy::Graphics* theGraphics, int theX, int theY, int theWidth, int theHeight)
	{
		if (theGraphics == nullptr || IMAGE_CHALLENGE_BACKGROUND == nullptr)
		{
			return;
		}
		Sexy::Rect aRect(theX, theY, theWidth, theHeight);
		theGraphics->DrawImage(IMAGE_CHALLENGE_BACKGROUND, aRect, aRect);
	}

	void DrawArrow(Sexy::Graphics* theGraphics, bool theLeft)
	{
		Sexy::Image* aImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
		if (theGraphics == nullptr || aImage == nullptr)
		{
			return;
		}
		int aWidth = aImage->GetWidth();
		int aHeight = aImage->GetHeight();
		if (aWidth <= 0 || aHeight <= 0)
		{
			return;
		}
		int aX = theLeft ? ChallengePageTabs::ARROW_LEFT_X : ChallengePageTabs::ARROW_RIGHT_X;
		if (theLeft)
		{
			theGraphics->DrawImageMirror(aImage, Sexy::Rect(aX, ChallengePageTabs::ARROW_Y, aWidth, aHeight),
				Sexy::Rect(0, 0, aWidth, aHeight), true);
		}
		else
		{
			theGraphics->DrawImage(aImage, aX, ChallengePageTabs::ARROW_Y);
		}
	}

	void DrawPageTabs(ChallengeScreen* theScreen, Sexy::Graphics* theGraphics)
	{
		if (theScreen == nullptr)
		{
			return;
		}
		int aCurrentTab = gBank ? VANILLA_PAGES + gModPage : (int)theScreen->mPageIndex;
		for (int i = 0; i < gPageTabs.GetVisibleCount(); i++)
		{
			int aTab = gPageTabs.GetTab(i);
			char aBuffer[48];
			ModUiStrings::FormatPageTab(aBuffer, sizeof(aBuffer), aTab);
			std_string_PVZ aLabel(aBuffer);
			Sexy::Color aColor = aTab == aCurrentTab ? Sexy::Color(255, 240, 0) : Sexy::Color(115, 95, 20);
			TodDrawString(theGraphics, aLabel, gPageTabs.GetCenterX(i), 581, Sexy::FONT_BRIANNETOD12,
				aColor, DS_ALIGN_CENTER);
		}
	}

	void DrawTitleAndTrophy(Sexy::Graphics* theGraphics)
	{
		RepaintBackground(theGraphics, TITLE_PAINT_X, TITLE_PAINT_Y, TITLE_PAINT_W, TITLE_PAINT_H);
		std_string_PVZ aTitle(ModUiStrings::MOD_MINI_GAME_TITLE);
		TodDrawString(theGraphics, aTitle, 400, 58, FONT_HOUSEOFTERROR28, Sexy::Color(220, 220, 220), DS_ALIGN_CENTER);

		RepaintBackground(theGraphics, TROPHY_PAINT_X, TROPHY_PAINT_Y, TROPHY_PAINT_W, TROPHY_PAINT_H);
		LawnApp* aApp = GetLawnApp();
		if (aApp == nullptr)
		{
			return;
		}
		const std::vector<ModMiniGameInfo>& aMiniGames = ModResourceManager::GetMiniGames();
		int aBeaten = 0;
		for (size_t i = 0; i < aMiniGames.size(); i++)
		{
			if (MiniGameManager::HasBeaten(aApp, (int)i))
			{
				aBeaten++;
			}
		}
		if (IMAGE_TROPHY != nullptr)
		{
			TodDrawImageScaledF(theGraphics, IMAGE_TROPHY, 718, 26, 0.5f, 0.5f);
		}
		char aBuffer[32];
		ModUiStrings::FormatCount(aBuffer, sizeof(aBuffer), aBeaten, GetModCount());
		std_string_PVZ aCount(aBuffer);
		TodDrawString(theGraphics, aCount, 739, 73, FONT_DWARVENTODCRAFT12, Sexy::Color(255, 240, 0), DS_ALIGN_CENTER);
	}

	int GetArrowDirection(int theX, int theY)
	{
		Sexy::Image* aImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
		if (!aImage)
			return 0;
		return ChallengePageTabs::GetArrowDirection(theX, theY, aImage->GetWidth(), aImage->GetHeight());
	}

	void UpdatePageCursor(ChallengeScreen* theScreen)
	{
		LawnApp* aApp = GetLawnApp();
		if (aApp == nullptr || aApp->mWidgetManager == nullptr || theScreen == nullptr)
		{
			return;
		}
		int aX = aApp->mWidgetManager->mLastMouseX;
		int aY = aApp->mWidgetManager->mLastMouseY;

		bool aOver = GetArrowDirection(aX, aY) != 0 || gPageTabs.HitTest(aX, aY) >= 0;
		if (aOver)
		{
			aApp->SetCursor(Sexy::CURSOR_HAND);
			gPageHandCursor = true;
		}
		else if (gPageHandCursor)
		{
			aApp->SetCursor(Sexy::CURSOR_POINTER);
			gPageHandCursor = false;
		}
	}

	void DrawOverlay(Sexy::Graphics* theGraphics)
	{
		if (theGraphics == nullptr || GetModCount() <= 0)
		{
			return;
		}
		DrawArrow(theGraphics, true);
		DrawArrow(theGraphics, false);
		// The tab row is always drawn: index 0..3 are the vanilla pages and
		// 4.. are the mod pages (the vanilla page buttons are hidden).
		DrawPageTabs(GetChallengeScreen(), theGraphics);
		if (gBank > 0)
		{
			DrawTitleAndTrophy(theGraphics);
		}
		if (gDebugUi)
		{
			char aDebug[160];
			sprintf_s(aDebug, sizeof(aDebug), "upd=%d md=%d scr=%d hit=%d scr=%x",
				gDebugUpdateCalls, gDebugMouseDownCalls, gDebugMouseDownOnScreen,
				gDebugArrowHits, (unsigned int)gScreen);
			std_string_PVZ aDebugLabel(aDebug);
			TodDrawString(theGraphics, aDebugLabel, 400, 90, FONT_DWARVENTODCRAFT12,
				Sexy::Color(255, 0, 0), DS_ALIGN_CENTER);
		}
	}

	// -----------------------------------------------------------------------
	// Launching and per-level data
	// -----------------------------------------------------------------------

	void StartModMiniGameNow(int theEntry)
	{
		LawnApp* aApp = GetLawnApp();
		if (aApp == nullptr || theEntry < 0 || theEntry >= GetModCount())
		{
			return;
		}
		if (aApp->mChallengeScreen != GetChallengeScreen())
		{
			return;
		}
		const auto aTabs = gPageTabs;
		const int aPage = gModPage;
		gScreen = 0;
		gBank = 0;
		gModPage = 0;
		gPageTabs.Reset();
		gButtonStatesSaved = false;
		MiniGameManager::StartGame(aApp, theEntry);
		// 取消清理或读档失败时，游戏已重新创建选关窗口。
		if (aApp->mChallengeScreen && !aApp->mBoard)
		{
			gScreen = (uintptr_t)aApp->mChallengeScreen;
			gPageTabs = aTabs;
			SelectTab(aApp->mChallengeScreen, VANILLA_PAGES + aPage);
		}
	}
}

void ChallengeHook::InitHooks()
{
	if (ModResourceManager::GetMiniGames().empty())
	{
		return;
	}

	char aDebugValue[8] = {};
	gDebugUi = GetEnvironmentVariableA("FUDIMO_DEBUG_UI", aDebugValue, sizeof(aDebugValue)) > 0;

	if (!InitChallengeDefinitions() || !MiniGameManager::InitHooks())
	{
		MessageBoxA(nullptr, "小游戏初始化失败，已停用 Mod 关卡。请检查游戏版本和其他 Mod。", "Fudimo", MB_ICONERROR);
		return;
	}


	// ChallengeScreen::Update: remember the screen and refresh page state.
	// A different screen pointer means the window was recreated (the old one was
	// killed when a minigame started), so the mod page state is dropped.
	HookBegin((LPVOID)CHALLENGE_SCREEN_UPDATE, [](Register& reg) {
		uintptr_t aScreen = (uintptr_t)reg.ecx;
		gDebugUpdateCalls++;
		if (gScreen != 0 && aScreen != gScreen)
		{
			gBank = 0;
			gModPage = 0;
			gPageTabs.Reset();
			gButtonStatesSaved = false;
		}
		gScreen = aScreen;
		ScanVanillaPages();
		// The vanilla page buttons are replaced by the hand drawn tab row; hide
		// them every frame because UpdateButtons() only changes their colors.
		HideVanillaPageTabs((ChallengeScreen*)aScreen);
		UpdatePageCursor((ChallengeScreen*)aScreen);
		});

	// ChallengeScreen::ButtonDepress: listener sub object in ECX (screen+0x88),
	// button id at [esp+4], the callee pops 4 bytes.
	HookBegin((LPVOID)CHALLENGE_SCREEN_BUTTONDEPRESS, [](Register& reg) {
		if (GetModCount() <= 0)
		{
			return;
		}
		int aId = *(int*)(reg.esp + 4);
		uintptr_t aScreenAddress = (uintptr_t)reg.ecx - 0x88;
		ChallengeScreen* aScreen = (ChallengeScreen*)aScreenAddress;

		if (aId == 100)
		{
			gLaunchRequest = -1;
			gScreen = 0;
			gBank = gModPage = 0;
			gPageTabs.Reset();
			gButtonStatesSaved = false;
			return;
		}

		if (aId >= PAGE_BUTTON_FIRST_ID && aId <= PAGE_BUTTON_LAST_ID)
		{
			// The vanilla page buttons are hidden, but route the id anyway so any
			// other dispatch path still selects the matching vanilla page tab.
			SelectTab(aScreen, aId - PAGE_BUTTON_FIRST_ID);
			reg.eip = Asm_Ret(4);
			return;
		}

		if (aId >= CARD_FIRST_ID && aId <= CARD_LAST_ID && gBank > 0)
		{
			int aPage = (int)aScreen->mPageIndex;
			if (aPage >= 0 && aPage < VANILLA_PAGES && gPageFirst[aPage] >= 0)
			{
				int aSlot = (aId - CARD_FIRST_ID) - gPageFirst[aPage];
				int aEntry = GetEntryIndex(aSlot);
				if (aSlot >= 0 && aSlot < ENTRIES_PER_PAGE && aEntry >= 0 && gLaunchRequest < 0)
				{
					// Deferred: killing the screen from inside ButtonDepress would
					// delete the object that is still on the call stack.
					gLaunchRequest = aEntry;
				}
			}
			reg.eip = Asm_Ret(4);
			return;
		}
		});

	// ChallengeScreen::DrawButton: [esp+4] = screen, [esp+8] = Graphics*,
	// [esp+0xC] = definition index, the callee pops 0xC bytes.
	HookBegin((LPVOID)CHALLENGE_SCREEN_DRAWBUTTON, [](Register& reg) {
		if (GetModCount() <= 0)
		{
			return;
		}
		ChallengeScreen* aScreen = *(ChallengeScreen**)(reg.esp + 4);
		Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.esp + 8);
		int aIndex = *(int*)(reg.esp + 0xC);
		if (aScreen == nullptr || aGraphics == nullptr)
		{
			return;
		}
		if (gBank > 0 && aIndex >= 0 && aIndex < NUM_CHALLENGE_MODES)
		{
			int aPage = (int)aScreen->mPageIndex;
			if (aPage >= 0 && aPage < VANILLA_PAGES && gPageFirst[aPage] >= 0)
			{
				int aSlot = aIndex - gPageFirst[aPage];
				if (aSlot >= 0 && aSlot < ENTRIES_PER_PAGE)
				{
					int aEntry = GetEntryIndex(aSlot);
					if (aEntry >= 0)
					{
						DrawModCard(aScreen, aGraphics, aIndex, aEntry);
					}
					// Never let the vanilla card show through on a mod slot.
					reg.eip = Asm_Ret(0xC);
					return;
				}
			}
		}
		});

	// Draw overlay after all cards. Do not paint the template's lock tooltip.
	HookBegin((LPVOID)0x42F4E4, [](Register& reg) {
		DrawOverlay((Sexy::Graphics*)reg.esi);
		if (gBank)
		{
			reg.eip = 0x42F4F6;
		}
		});

	// Widget::MouseDown(int,int,int) [0x539DD0]: WidgetManager::MouseDown
	// dispatches to this virtual (vtable +0xD8) for the widget under the
	// cursor. Manual hit testing for the page arrows (like the buttons in
	// ModListDialogWidget).
	HookBegin((LPVOID)WIDGET_MOUSEDOWN, [](Register& reg) {
		gDebugMouseDownCalls++;
		LawnApp* aApp = GetLawnApp();
		if (!gScreen || (uintptr_t)reg.ecx != gScreen || !aApp || aApp->mChallengeScreen != GetChallengeScreen())
		{
			return;
		}
		gDebugMouseDownOnScreen++;
		int aX = *(int*)(reg.esp + 4);
		int aY = *(int*)(reg.esp + 8);

		int aDirection = GetArrowDirection(aX, aY);
		if (aDirection)
		{
			gDebugArrowHits++;
			gPageTabs.Scroll(aDirection);
		}
		else
		{
			int aTab = gPageTabs.HitTest(aX, aY);
			if (aTab < 0)
				return;
			SelectTab(GetChallengeScreen(), aTab);
		}
		aApp->PlaySample(Sexy::SOUND_TAP);
		reg.eip = Asm_Ret(0xC);
		});

	// LawnApp::UpdateFrames: run a deferred minigame launch outside of the
	// challenge screen's own mouse/update call stack.
	HookBegin((LPVOID)LAWN_APP_UPDATEFRAMES, [](Register& reg) {
		if (gLaunchRequest >= 0)
		{
			int aEntry = gLaunchRequest;
			gLaunchRequest = -1;
			StartModMiniGameNow(aEntry);
		}
		});
}
