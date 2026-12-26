#include "SeedChooserScreenHook.h"
#include "SeedBankPages.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include "ModManager.h"
#include "ModUiStrings.h"
#include "../PatchFunction.h"
#include "SeedChooserPages.h"
#include "../PVZ/SexyAppFramework/SexyCommon.h"
#include <cstddef>
#include <cstdio>

namespace
{
	enum
	{
		SeedChooserScreen_NextPage = 200,
		SeedChooserScreen_PrevPage
	};

	SeedChooserPages gPages;
	GameButton* gNextPageButton = nullptr;
	GameButton* gPrevPageButton = nullptr;
	int gSeedCount = 0;
	void DrawBankButtons(SeedBank* theBank, Sexy::Graphics* g);
}

#include "SeedChooserBank.inl"

namespace
{
	GameButton* MakePageButton(SeedChooserScreen* theScreen, int theId)
	{
		bool aNext = theId == SeedChooserScreen_NextPage;
		GameButton* aSideButton = aNext ? theScreen->mRandomButton : theScreen->mViewLawnButton;
		bool aCompact = aSideButton && !aSideButton->mBtnNoDraw;
		auto aRect = SeedChooserPages::GetPageButtonRect(aNext, aCompact);
		// 生存模式重新选卡和调试模式的底栏已有按钮，给它们留出独立的点击区域。
		if (aCompact)
			aSideButton->mX = aNext ? aRect.mX + aRect.mWidth + 4 : aRect.mX - aSideButton->mWidth - 4;

		GameButton* aButton = new GameButton(theId);
		aButton->mApp = theScreen->mApp;
		aButton->mParentWidget = theScreen;
		aButton->Resize(aRect.mX, aRect.mY, aRect.mWidth, aRect.mHeight);
		return aButton;
	}

	void CreatePages(SeedChooserScreen* theScreen)
	{
		gPages.Refresh(gModManager->getINewPlants(), gModManager->getINewSpecialSeedCards());
		if (gPages.GetPageCount() <= 1 || !Sexy::IMAGE_ZEN_NEXTGARDEN)
			return;

		gPrevPageButton = MakePageButton(theScreen, SeedChooserScreen_PrevPage);
		gNextPageButton = MakePageButton(theScreen, SeedChooserScreen_NextPage);
	}

	void DestroyPages()
	{
		delete gNextPageButton;
		delete gPrevPageButton;
		gNextPageButton = nullptr;
		gPrevPageButton = nullptr;
		gPages = {};
	}

	void UpdatePages(SeedChooserScreen* theScreen)
	{
		if (gNextPageButton)
		{
			gNextPageButton->Update();
			gPrevPageButton->Update();
		}

		// Mod 可以动态隐藏卡片。等飞行动画结束再重排，保留已选卡片的坐标和状态。
		if (theScreen->mSeedsInFlight)
			return;
		bool aChanged = gPages.Refresh(gModManager->getINewPlants(), gModManager->getINewSpecialSeedCards());
		SeedChooserBank::UpdateStart(theScreen);
		if (!aChanged) return;

		ChosenSeed* aSeeds = (ChosenSeed*)(theScreen + 1);
		for (int i = SeedChooserPages::FIRST_MOD_SEED; i < gSeedCount; i++)
		{
			ChosenSeed& aSeed = aSeeds[i - NUM_SEED_TYPES];
			if (aSeed.mSeedState == SEED_IN_CHOOSER && gPages.GetSlot(i) >= 0)
				theScreen->GetSeedPositionInChooser(i, aSeed.mX, aSeed.mY);
		}
	}

	void DrawPageArrow(Sexy::Graphics* g, const Sexy::Rect& theRect, bool thePrevious)
	{
		auto image = Sexy::IMAGE_ZEN_NEXTGARDEN;
		Sexy::Rect src(0, 0, image->GetWidth(), image->GetHeight());
		g->DrawImageMirror(image, theRect, src, thePrevious);
	}


	void DrawBankButtons(SeedBank* theBank, Sexy::Graphics* g)
	{
		auto font = Sexy::FONT_BRIANNETOD12;
		if (!font && !Sexy::IMAGE_ZEN_NEXTGARDEN) return;
		int page = SeedBankPages::First(theBank) / SEEDBANK_MAX + 1;
		int pages = (theBank->mNumPackets - 1) / SEEDBANK_MAX + 1;
		char buffer[32];
		sprintf_s(buffer, "%d/%d", page, pages);
		std_string_PVZ label(buffer);
		auto mouse = theBank->mApp->mWidgetManager;
		int hover = mouse ? SeedChooserBank::Direction(theBank, mouse->mLastMouseX, mouse->mLastMouseY) : 0;

		g->PushState();
		g->mTransX -= theBank->mX;
		// 长页码独占一行，避免数字压到箭头上。
		int width = font ? font->StringWidthFix(label) : 0;
		int y = width > 48 ? 80 : 61;
		g->SetColor(Sexy::Color(57, 29, 13, 205));
		g->FillRect(683, 40, 114, 32);
		g->SetColor(Sexy::Color(197, 127, 52));
		g->FillRect(683, 40, 114, 1);
		if (width > 48)
		{
			g->SetColor(Sexy::Color(57, 29, 13, 220));
			g->FillRect(683, 68, 114, 16);
		}
		for (int direction : { -1, 1 })
		{
			auto r = SeedChooserBank::ButtonRect(direction > 0);
			if (hover != direction)
			{
				r.mX += 2;
				r.mY += 2;
				r.mWidth -= 4;
				r.mHeight -= 4;
			}
			if (Sexy::IMAGE_ZEN_NEXTGARDEN)
				DrawPageArrow(g, r, direction < 0);
			else
				TodDrawStringFix(g, std_string_PVZ(direction < 0 ? "<" : ">"), r.mX + r.mWidth / 2, 61,
					font, Sexy::Color(255, 225, 110), DS_ALIGN_CENTER);
		}
		if (font)
		{
			TodDrawStringFix(g, label, 741, y + 1, font, Sexy::Color(35, 15, 5), DS_ALIGN_CENTER);
			TodDrawStringFix(g, label, 740, y, font, Sexy::Color(255, 230, 140), DS_ALIGN_CENTER);
		}
		g->PopState();
	}

	void DrawPageNumber(Sexy::Graphics* g, int x, int y, int thePage, int theCount)
	{
		char aBuffer[64];
		ModUiStrings::FormatPageOf(aBuffer, sizeof(aBuffer), thePage, theCount);
		std_string_PVZ aLabel(aBuffer);
		TodDrawStringFix(g, aLabel, x, y, Sexy::FONT_BRIANNETOD12, Sexy::Color(255, 222, 111), DS_ALIGN_CENTER);
	}

	void DrawPages(Sexy::Graphics* g)
	{
		if (!gNextPageButton)
			return;

		for (auto button : { gPrevPageButton, gNextPageButton })
		{
			Sexy::Rect dst(button->mX, button->mY, button->mWidth, button->mHeight);
			DrawPageArrow(g, dst, button == gPrevPageButton);
		}
		DrawPageNumber(g, 348, 110, gPages.GetPage(), gPages.GetPageCount());
	}

	int GetPageDirection()
	{
		if (gPrevPageButton && gPrevPageButton->IsMouseOver())
			return -1;
		if (gNextPageButton && gNextPageButton->IsMouseOver())
			return 1;
		return 0;
	}

	bool ClickPageButton(SeedChooserScreen* theScreen)
	{
		int aDirection = GetPageDirection();
		if (!aDirection)
			return false;

		gPages.TurnPage(aDirection);
		theScreen->mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
		return true;
	}

	ImitaterPages gImitaterPages;

	SeedType ImitaterHitTest(ImitaterDialog* theDialog, int x, int y)
	{
		auto type = gImitaterPages.HitTest(theDialog->mWidth, x, y);
		return type != SEED_NONE && theDialog->mApp->HasSeedType(type) ? type : SEED_NONE;
	}

	void DrawImitaterPages(ImitaterDialog* theDialog, Sexy::Graphics* g)
	{
		int width = theDialog->mWidth;
		DrawPageArrow(g, ImitaterPages::GetButtonRect(width, false), true);
		DrawPageArrow(g, ImitaterPages::GetButtonRect(width, true), false);
		DrawPageNumber(g, width / 2, 510, gImitaterPages.GetPage(), gImitaterPages.GetPageCount());

		if (gImitaterPages.GetPage() == 1) return;
		auto app = theDialog->mApp;
		auto chooser = app->mSeedChooserScreen;
		for (int i = 0; i < ImitaterPages::PAGE_SIZE; ++i)
		{
			auto type = gImitaterPages.GetType(i);
			if (type == SEED_NONE) break;
			if (!app->HasSeedType(type)) continue;
			auto rect = ImitaterPages::GetSeedRect(width, i);
			bool gray = (app->mGameMode == GAMEMODE_CHALLENGE_LAST_STAND && chooser->SeedNotAllowedToPick(type)) ||
				chooser->SeedNotRecommendedToPick(type);
			DrawSeedPacket(g, (float)rect.mX, (float)rect.mY, SEED_IMITATER, type, 0, gray ? 115 : 255, true, false);
		}
	}

	void InitImitaterPages()
	{
		static_assert(offsetof(ImitaterDialog, mToolTip) == 0x16C && offsetof(ImitaterDialog, mToolTipSeed) == 0x170);
		// 每次打开从第一页开始。弹窗不改动下方选卡框的当前页。
		HookBegin((LPVOID)0x482C84, [](Register&) {
			gImitaterPages = {};
			gImitaterPages.Refresh(gModManager->getINewPlants());
		});
		HookBegin((LPVOID)0x482E58, [](Register&) {
			gImitaterPages.Refresh(gModManager->getINewPlants());
		});
		// 挂在完整的 SetLinearBlend 调用上，先执行原调用。0x48300C 每画完一张卡
		// 都会跳回 0x482EE6，不能从 0x482EE4 开始覆盖循环入口。
		HookBegin((LPVOID)0x482EDF, [](Register& reg) {
			if (gImitaterPages.GetPageCount() <= 1 || !Sexy::IMAGE_ZEN_NEXTGARDEN) return;
			DrawImitaterPages((ImitaterDialog*)reg.ebx, *(Sexy::Graphics**)(reg.ebp + 8));
			if (gImitaterPages.GetPage() > 1) reg.eip = 0x483012;
		}, OriginalCodeLocation_Front);
		// 光标、提示框和点击共用 SeedHitTest。返回真实 SeedType，后续由原版选中和飞入卡槽。
		HookBegin((LPVOID)0x482D30, [](Register& reg) {
			if (gImitaterPages.GetPage() == 1) return;
			auto args = (int*)reg.esp;
			reg.eax = ImitaterHitTest((ImitaterDialog*)reg.esi, args[1], args[2]);
			reg.eip = Asm_Ret(8);
		});
		HookBegin((LPVOID)0x482E70, [](Register& reg) {
			if (gImitaterPages.GetPage() == 1) return;
			int slot = gImitaterPages.GetPageSlot(reg.ecx);
			if (slot >= 0) reg.ecx = slot;
		});
		HookBegin((LPVOID)0x482DD0, [](Register& reg) {
			auto dialog = (ImitaterDialog*)reg.eax;
			auto manager = dialog->mApp->mWidgetManager;
			if (Sexy::IMAGE_ZEN_NEXTGARDEN && gImitaterPages.GetDirection(dialog->mWidth,
				manager->mLastMouseX - dialog->mX, manager->mLastMouseY - dialog->mY))
			{
				dialog->mApp->SetCursor(Sexy::CURSOR_HAND);
				reg.eip = Asm_Ret();
			}
		});
		HookBegin((LPVOID)0x483270, [](Register& reg) {
			auto dialog = (ImitaterDialog*)reg.ecx;
			auto args = (int*)reg.esp;
			int direction = gImitaterPages.GetDirection(dialog->mWidth, args[1], args[2]);
			if (!direction || !Sexy::IMAGE_ZEN_NEXTGARDEN) return;
			gImitaterPages.TurnPage(direction);
			dialog->mToolTipSeed = SEED_NONE;
			dialog->mToolTip->mVisible = false;
			dialog->mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
			reg.eip = Asm_Ret(12);
		});
	}

	// 1051 在 mChosenSeeds 后还有 mApp 等成员，扩展数组放在整个对象之后。
	constexpr int SEED_ARRAY_SIZE = sizeof(SeedChooserScreen::mChosenSeeds);
	constexpr int SEED_STRIDE = sizeof(ChosenSeed) / sizeof(DWORD);
	constexpr int SEED_ARRAY_GAP = sizeof(SeedChooserScreen) - offsetof(SeedChooserScreen, mChosenSeeds) - SEED_ARRAY_SIZE;
	static_assert(sizeof(SeedChooserScreen) == 0xD40 && offsetof(SeedChooserScreen, mChosenSeeds) == 0xA4);
	static_assert(sizeof(ChosenSeed) == 0x3C && offsetof(ChosenSeed, mSeedState) == 0x24);

	// 原版按 DWORD 索引寻址。只跳过中间的成员，取地址和状态判断都交回原函数。
	constexpr int AdjustSeedIndex(int theIndex)
	{
		if (theIndex >= NUM_SEED_TYPES * SEED_STRIDE)
			theIndex += SEED_ARRAY_GAP / sizeof(DWORD);
		return theIndex;
	}

	static_assert(AdjustSeedIndex((NUM_SEED_TYPES - 1) * SEED_STRIDE) == (NUM_SEED_TYPES - 1) * SEED_STRIDE);
	static_assert(offsetof(SeedChooserScreen, mChosenSeeds) +
		AdjustSeedIndex(NUM_SEED_TYPES * SEED_STRIDE) * sizeof(DWORD) == sizeof(SeedChooserScreen));

	void ExpandChosenSeeds()
	{
		gSeedCount = SeedChooserPages::FIRST_MOD_SEED + (int)gModManager->getINewPlants().size() +
			(int)gModManager->getINewSpecialSeedCards().size();
		int aExtraSize = (gSeedCount - NUM_SEED_TYPES) * sizeof(ChosenSeed);
		WriteMemoryType(0x44FDD9, (int)sizeof(SeedChooserScreen) + aExtraSize);
		WriteMemoryType(0x48481B, gSeedCount);
		WriteMemoryType(0x453B0C, gSeedCount);
		WriteMemoryType(0x4867AF, gSeedCount);

		HookBegin((LPVOID)0x483D82, [](Register& reg) {
			SeedChooserScreen* aScreen = (SeedChooserScreen*)reg.ebp;
			ZeroMemory(aScreen + 1, (gSeedCount - NUM_SEED_TYPES) * sizeof(ChosenSeed));
		});

		for (DWORD aSite : { 0x483DA7, 0x483E7A, 0x48499E, 0x484B31, 0x485ED6, 0x486344, 0x486C44 })
			HookBegin((LPVOID)aSite, [](Register& reg) { reg.edx = AdjustSeedIndex(reg.edx); });
		for (DWORD aSite : { 0x4841C0, 0x484882, 0x4850C2, 0x485DCD, 0x485E51, 0x486D5D })
			HookBegin((LPVOID)aSite, [](Register& reg) { reg.ecx = AdjustSeedIndex(reg.ecx); });
		HookBegin((LPVOID)0x485231, [](Register& reg) { reg.eax = AdjustSeedIndex(reg.eax); });

		// 旧档或动态隐藏的卡片可能留下空槽，不能用 SEED_NONE 计算 ChosenSeed 地址。
		HookBegin((LPVOID)0x486D50, [](Register& reg) {
			if (reg.eax == SEED_NONE) reg.eip = 0x486E11;
		});

		// MouseDown 按指针顺序让飞行中的卡片落位，进入扩展数组时只跳一次。
		HookBegin((LPVOID)0x4867B3, [](Register& reg) {
			if (reg.ebx == gSeedCount - NUM_SEED_TYPES)
				reg.edi += SEED_ARRAY_GAP;
		});

		for (DWORD aSite : { 0x4852C2, 0x485E71, 0x484B80, 0x485E03 })
			HookBegin((LPVOID)aSite, [](Register& reg) { reg.eflags = Asm_Cmp(reg.ebx, gSeedCount); });
		for (DWORD aSite : { 0x484ADE, 0x483E03 })
			HookBegin((LPVOID)aSite, [](Register& reg) { reg.eflags = Asm_Cmp(reg.esi, gSeedCount); });
	}
}

int SeedChooserScreenHook::GetSeedCount()
{
	return gSeedCount;
}

void SeedChooserScreenHook::InitHooks()
{
	ExpandChosenSeeds();
	InitImitaterPages();

	HookBegin((LPVOID)0x483D16, [](Register& reg) { CreatePages((SeedChooserScreen*)reg.ebp); });
	HookBegin((LPVOID)0x4845C3, [](Register&) { DestroyPages(); });
	HookBegin((LPVOID)0x48531F, [](Register& reg) { UpdatePages((SeedChooserScreen*)reg.ebp); });
	HookBegin((LPVOID)0x484BC9, [](Register& reg) { DrawPages((Sexy::Graphics*)reg.edi); });
	HookBegin((LPVOID)0x485172, [](Register& reg) {
		auto screen = (SeedChooserScreen*)reg.esi;
		if (GetPageDirection() || SeedChooserBank::Direction(screen->mBoard->mSeedBank, screen->mLastMouseX, screen->mLastMouseY))
		{
			reg.edx = Sexy::CURSOR_HAND;
			reg.eip = 0x485181;
		}
	});
	HookBegin((LPVOID)0x486A6B, [](Register& reg) {
		auto screen = (SeedChooserScreen*)reg.esi;
		if (SeedChooserBank::Click(screen->mBoard->mSeedBank, reg.ebp, reg.ebx, *(int*)(reg.esp + 0x28)))
		{
			screen->RemoveToolTip();
			reg.eip = 0x486A56;
		}
		else if (ClickPageButton(screen))
			reg.eip = 0x486A56;
	});

	// 沿用原版行距、选中底图、卡片绘制和命中检测，只提供页内位置及可见性。
	HookBegin((LPVOID)0x484425, [](Register& reg) {
		reg.ecx = gPages.GetPageSlot(reg.ecx);
	});
	HookBegin((LPVOID)0x484844, [](Register& reg) {
		if (!gPages.IsOnPage(reg.esi))
			reg.eip = 0x4848DD;
	});
	HookBegin((LPVOID)0x4849CA, [](Register& reg) {
		if (!SeedChooserBank::Visible((SeedChooserScreen*)reg.ecx, *(ChosenSeed*)reg.ebx, reg.esi))
			reg.eip = 0x484AD8;
	});
	HookBegin((LPVOID)0x485DDE, [](Register& reg) {
		ChosenSeed* aSeed = (ChosenSeed*)reg.eax;
		if (!SeedChooserBank::Visible((SeedChooserScreen*)reg.esi, *aSeed, reg.ebx))
			reg.eip = 0x485DFD;
	});
}
