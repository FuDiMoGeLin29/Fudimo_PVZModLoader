#include "SeedChooserScreenHook.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include "ModManager.h"
#include "../PatchFunction.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/INewSpecialSeedCard.h"
#include "../PtrAPI.h"
#include <cmath>

// ---------------------------------------------------------------------------
// Seed chooser paging (readable version of the original implementation).
//
// The vanilla chooser has 48 card slots and one page. Mod seeds start above
// SEED_ZOMBIE_IMP, so the game's fixed-size arrays and loops are extended and
// the draw / hit-test paths are made page aware:
//
//   * the chosen-seed array is extended past the object (this + 0xD40);
//   * the game's loops are widened via the loop-site hooks below;
//   * DrawCardBackground / DrawCard / CardClick only accept cards of the
//     current page (gNowSeedChooserScreenPage).
//
// IMPORTANT: this implementation deliberately does NOT touch
// ChosenSeed::mSeedState. The bank, flying packets and "cancel selection" all
// share that state machine; rewriting it per page caused missing bank
// backgrounds and ghost cards. Only the draw / click decisions are filtered.
// ---------------------------------------------------------------------------

GameButton* SeedChooserScreenHook::gNextPageButton = nullptr;
int SeedChooserScreenHook::gNowSeedChooserScreenPage = 0;

namespace
{
	constexpr int CHOOSER_SLOTS = 48;
	constexpr int CHOSEN_SEED_BASE = 0xA4;      // mChosenSeeds offset
	constexpr int CHOSEN_SEED_STATE = 0xC8;     // mChosenSeeds[i].mSeedState
	constexpr int CHOSEN_SEED_EXTRA = 0x30;     // shift used for seed >= NUM_SEED_TYPES
	constexpr int CHOSEN_SEED_OBJECT_END = 0xD40;
	constexpr int CHOSEN_SEED_BYTES = 0x3C;
	constexpr int VANILLA_CHOSEN_SEED_BYTES = 0xC6C;

	// Recalculated in InitHooks, after every mod has registered its objects.
	int gMaxSeedType = 0;

	// Address of ChosenSeed[theScaledIndex] inside the chooser. The game's
	// compiler passes the index already multiplied by sizeof(ChosenSeed)/4
	// (0xF), which is why every site uses *4 here.
	uintptr_t ChosenSeedAddress(uintptr_t theBase, int theScaledIndex, int theSeedType)
	{
		uintptr_t aAddress = theBase + theScaledIndex * 4 + CHOSEN_SEED_BASE;
		if (theSeedType >= NUM_SEED_TYPES)
		{
			aAddress += CHOSEN_SEED_EXTRA;
		}
		return aAddress;
	}

	uintptr_t ChosenSeedStateAddress(uintptr_t theBase, int theScaledIndex, int theSeedType)
	{
		uintptr_t aAddress = theBase + theScaledIndex * 4 + CHOSEN_SEED_STATE;
		if (theSeedType >= NUM_SEED_TYPES)
		{
			aAddress += CHOSEN_SEED_EXTRA;
		}
		return aAddress;
	}

	bool IsCardShowInSeedPacket(int theSeedIndex)
	{
		if (theSeedIndex < NUM_SEED_TYPES)
		{
			return true;
		}
		if (theSeedIndex <= SEED_ZOMBIE_IMP)
		{
			return false; // enum gaps / zombie-only seeds
		}

		int aPlantCount = (int)gModManager->getINewPlants().size();
		if (theSeedIndex < SEED_ZOMBIE_IMP + 1 + aPlantCount)
		{
			return gModManager->getINewPlants()[theSeedIndex - (SEED_ZOMBIE_IMP + 1)]->IsShowInSeedPacket();
		}

		int aSpecialIndex = theSeedIndex - (SEED_ZOMBIE_IMP + 1 + aPlantCount);
		if (aSpecialIndex < 0 || aSpecialIndex >= (int)gModManager->getINewSpecialSeedCards().size())
		{
			return false;
		}
		return gModManager->getINewSpecialSeedCards()[aSpecialIndex]->IsShowInSeedPacket();
	}

	int GetShowInPacketNum()
	{
		int aCount = 0;
		for (int i = 0; i < gMaxSeedType; i++)
		{
			if (IsCardShowInSeedPacket(i))
			{
				aCount++;
			}
		}
		return aCount;
	}

	int GetCardTrueIndex(int theSeedIndex)
	{
		int aTrueIndex = -1;
		for (int i = 0; i < gMaxSeedType; i++)
		{
			if (IsCardShowInSeedPacket(i))
			{
				aTrueIndex++;
			}
			if (i >= theSeedIndex)
			{
				break;
			}
		}
		return aTrueIndex;
	}

	bool CardPageIsEqual(int theSeedIndex)
	{
		if (!IsCardShowInSeedPacket(theSeedIndex))
		{
			return false;
		}
		int aCardTrueIndex = GetCardTrueIndex(theSeedIndex);
		// Imitater is drawn in the special button area, not in the 48 card slots.
		int aSlotIndex = (aCardTrueIndex > SEED_IMITATER) ? aCardTrueIndex - 1 : aCardTrueIndex;
		return aSlotIndex / CHOOSER_SLOTS == SeedChooserScreenHook::gNowSeedChooserScreenPage;
	}

	// -----------------------------------------------------------------------
	// Page button
	// -----------------------------------------------------------------------
	void CreatePageButton(SeedChooserScreen* theScreen)
	{
		SeedChooserScreenHook::gNextPageButton = new GameButton(SeedChooserScreenHook::SeedChooserScreen_NextPage);
		SeedChooserScreenHook::gNextPageButton->mButtonImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
		SeedChooserScreenHook::gNextPageButton->mOverImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
		SeedChooserScreenHook::gNextPageButton->mDownImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
		SeedChooserScreenHook::gNextPageButton->Resize(465, 450, Sexy::IMAGE_ZEN_NEXTGARDEN->GetWidth(),
			Sexy::IMAGE_ZEN_NEXTGARDEN->GetHeight());
		SeedChooserScreenHook::gNextPageButton->mParentWidget = theScreen;
	}

	void DestroyPageButton()
	{
		if (SeedChooserScreenHook::gNextPageButton != nullptr)
		{
			delete SeedChooserScreenHook::gNextPageButton;
			SeedChooserScreenHook::gNextPageButton = nullptr;
		}
		SeedChooserScreenHook::gNowSeedChooserScreenPage = 0;
	}

	bool gSeedPageHandCursor = false;

	void UpdatePageCursor()
	{
		LawnApp* aApp = ReadPtr(LawnApp*, 0x6A9EC0);
		if (aApp == nullptr)
		{
			return;
		}
		if (SeedChooserScreenHook::gNextPageButton != nullptr &&
			SeedChooserScreenHook::gNextPageButton->IsMouseOver())
		{
			aApp->SetCursor(Sexy::CURSOR_HAND);
			gSeedPageHandCursor = true;
		}
		else if (gSeedPageHandCursor)
		{
			aApp->SetCursor(Sexy::CURSOR_POINTER);
			gSeedPageHandCursor = false;
		}
	}

	void TurnPage()
	{
		LawnApp* aApp = ReadPtr(LawnApp*, 0x6A9EC0);
		if (aApp != nullptr)
		{
			aApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
		}
		int aPageCount = (int)std::ceil((float)GetShowInPacketNum() / (float)CHOOSER_SLOTS);
		if (aPageCount <= 0)
		{
			aPageCount = 1;
		}
		SeedChooserScreenHook::gNowSeedChooserScreenPage =
			(SeedChooserScreenHook::gNowSeedChooserScreenPage + 1) % aPageCount;
	}

	// -----------------------------------------------------------------------
	// Loop widening. These sites originally compare the loop counter with
	// 0x31 (49); the hook rebuilds the flags against gMaxSeedType.
	// -----------------------------------------------------------------------
	void __stdcall HandleTraverseCounterEbx(Register& reg)
	{
		reg.eflags = Asm_Cmp(reg.ebx, gMaxSeedType);
	}

	void __stdcall HandleTraverseCounterEsi(Register& reg)
	{
		reg.eflags = Asm_Cmp(reg.esi, gMaxSeedType);
	}

	// -----------------------------------------------------------------------
	// ChosenSeed addressing / state comparison sites.
	// Each handler documents the register roles of the original instruction(s).
	// -----------------------------------------------------------------------
	// 0x483DA7: seed type = ESI, scaled index = EDX, chooser = EBP -> EBX
	void __stdcall HandleCtorChosenSeedToEbx(Register& reg)
	{
		reg.ebx = (int32_t)ChosenSeedAddress((uintptr_t)reg.ebp, reg.edx, reg.esi);
	}

	// 0x483E7A: seed type = ECX, scaled index = EDX, chooser = EBP -> ECX
	void __stdcall HandleCtorChosenSeedToEcx(Register& reg)
	{
		reg.ecx = (int32_t)ChosenSeedAddress((uintptr_t)reg.ebp, reg.edx, reg.ecx);
	}

	// 0x4841C0: seed type = EBX, scaled index = ECX, chooser = EAX -> ESI
	void __stdcall HandleChosenSeedToEsi(Register& reg)
	{
		reg.esi = (int32_t)ChosenSeedAddress((uintptr_t)reg.eax, reg.ecx, reg.ebx);
	}

	// 0x484882: seed type = ESI, chooser = EDX, scaled index = ECX.
	// Compares mSeedState with 3 (SEED_IN_CHOOSER) and jumps to 0x484891.
	void __stdcall HandleDrawStateCompare3(Register& reg)
	{
		uintptr_t aState = ChosenSeedStateAddress((uintptr_t)reg.edx, reg.ecx, reg.esi);
		reg.eax = (int32_t)ChosenSeedAddress((uintptr_t)reg.edx, reg.ecx, reg.esi);
		reg.eflags = Asm_Cmp(*(int*)aState, 3);
		reg.eip = 0x00484891;
	}

	// 0x48499E: seed type = ESI, chooser = ECX, scaled index = EDX.
	// Compares mSeedState with 2 (SEED_FLYING_TO_CHOOSER), EBX = ChosenSeed.
	void __stdcall HandleDrawStateCompare2ToEbx(Register& reg)
	{
		uintptr_t aState = ChosenSeedStateAddress((uintptr_t)reg.ecx, reg.edx, reg.esi);
		reg.ebx = (int32_t)ChosenSeedAddress((uintptr_t)reg.ecx, reg.edx, reg.esi);
		reg.eflags = Asm_Cmp(*(int*)aState, 2);
		reg.eax = *(int*)aState;
		reg.eip = 0x004849AF;
	}

	// 0x484B31: seed type = EBX, chooser = ESI, scaled index = EDX.
	// Compares mSeedState with 2, EAX = ChosenSeed, ECX = state.
	void __stdcall HandleDrawStateCompare2ToEax(Register& reg)
	{
		uintptr_t aState = ChosenSeedStateAddress((uintptr_t)reg.esi, reg.edx, reg.ebx);
		reg.eax = (int32_t)ChosenSeedAddress((uintptr_t)reg.esi, reg.edx, reg.ebx);
		reg.eflags = Asm_Cmp(*(int*)aState, 2);
		reg.ecx = *(int*)aState;
		reg.eip = 0x00484B42;
	}

	// 0x4850C2: seed type = EAX, chooser = ESI, scaled index = ECX.
	// Compares mSeedState with EDX, ECX = ChosenSeed.
	void __stdcall HandleUpdateStateCompareEdx(Register& reg)
	{
		uintptr_t aState = ChosenSeedStateAddress((uintptr_t)reg.esi, reg.ecx, reg.eax);
		reg.ecx = (int32_t)ChosenSeedAddress((uintptr_t)reg.esi, reg.ecx, reg.eax);
		reg.eflags = Asm_Cmp(*(int*)aState, reg.edx);
		reg.eip = 0x004850D0;
	}

	// 0x485231: seed type = EBX, chooser = EBP, scaled index = EAX -> ESI
	void __stdcall HandleUpdateChosenSeedToEsi(Register& reg)
	{
		reg.esi = (int32_t)ChosenSeedAddress((uintptr_t)reg.ebp, reg.eax, reg.ebx);
	}

	// 0x485DCD: seed type = EBX, chooser = ESI, scaled index = ECX.
	// Compares mSeedState with 4 (SEED_PACKET_HIDDEN), EAX = ChosenSeed.
	void __stdcall HandleHitTestStateCompare4(Register& reg)
	{
		uintptr_t aState = ChosenSeedStateAddress((uintptr_t)reg.esi, reg.ecx, reg.ebx);
		reg.eax = (int32_t)ChosenSeedAddress((uintptr_t)reg.esi, reg.ecx, reg.ebx);
		reg.eflags = Asm_Cmp(*(int*)aState, 4);
		reg.eip = 0x00485DDC;
	}

	// 0x485E51: seed type = EBX, chooser = ESI, scaled index = ECX.
	// Compares mSeedState with 1 (SEED_IN_BANK), EAX = ChosenSeed.
	void __stdcall HandleHitTestStateCompare1(Register& reg)
	{
		uintptr_t aState = ChosenSeedStateAddress((uintptr_t)reg.esi, reg.ecx, reg.ebx);
		reg.eax = (int32_t)ChosenSeedAddress((uintptr_t)reg.esi, reg.ecx, reg.ebx);
		reg.eflags = Asm_Cmp(*(int*)aState, 1);
		reg.eip = 0x00485E60;
	}

	// 0x485ED6: chooser = ESI, scaled index = EDX, seed type = EAX.
	// EAX = mSeedChooserAge, EBX = ChosenSeed.
	void __stdcall HandleUpdateAgeAndChosenSeed(Register& reg)
	{
		int aSeedType = reg.eax;
		reg.eax = *(int*)(reg.esi + 0xD1C);
		reg.ebx = (int32_t)ChosenSeedAddress((uintptr_t)reg.esi, reg.edx, aSeedType);
		reg.eip = 0x00485EE3;
	}

	// 0x486344: seed type = EDI, chooser = EBP, scaled index = EDX -> EAX
	void __stdcall HandleClickedSeedToEax(Register& reg)
	{
		reg.eax = (int32_t)ChosenSeedAddress((uintptr_t)reg.ebp, reg.edx, reg.edi);
	}

	// 0x4867B3: when the extended block starts, move EDI by +0x30.
	void __stdcall HandleExtensionBlockAdjust(Register& reg)
	{
		if (reg.ebx == gMaxSeedType - NUM_SEED_TYPES)
		{
			reg.edi += CHOSEN_SEED_EXTRA;
		}
	}

	// 0x486C44: seed type = EBX, chooser = ESI, scaled index = EDX.
	// Compares mSeedState with 1, EAX = ChosenSeed, ECX = state.
	void __stdcall HandleMouseDownStateCompare1(Register& reg)
	{
		uintptr_t aState = ChosenSeedStateAddress((uintptr_t)reg.esi, reg.edx, reg.ebx);
		reg.eax = (int32_t)ChosenSeedAddress((uintptr_t)reg.esi, reg.edx, reg.ebx);
		reg.eflags = Asm_Cmp(*(int*)aState, 1);
		reg.ecx = *(int*)aState;
		reg.eip = 0x00486C55;
	}

	// -----------------------------------------------------------------------
	// Seed position / draw / click filters
	// -----------------------------------------------------------------------
	void __stdcall HandleGetSeedPosition(Register& reg)
	{
		int aSeedIndex = reg.ecx;
		if (aSeedIndex >= NUM_SEEDS_IN_CHOOSER && aSeedIndex <= NUM_SEED_TYPES)
		{
			reg.ecx = (aSeedIndex - 1) % (NUM_SEEDS_IN_CHOOSER - 1);
		}
		else if (aSeedIndex >= (SEED_ZOMBIE_IMP + 1))
		{
			reg.ecx = (aSeedIndex - 23) % (NUM_SEEDS_IN_CHOOSER - 1);
		}
		else
		{
			reg.ecx = aSeedIndex % (NUM_SEEDS_IN_CHOOSER - 1);
		}
	}

	void __stdcall HandleDrawCardBackground(Register& reg)
	{
		int aSeedIndex = reg.esi;
		if (!IsCardShowInSeedPacket(aSeedIndex) || !CardPageIsEqual(aSeedIndex))
		{
			reg.eip = 0x4848DD;
		}
	}

	void __stdcall HandleDrawCard(Register& reg)
	{
		int aSeedIndex = reg.esi;
		if (IsCardShowInSeedPacket(aSeedIndex))
		{
			if (reg.eax == 1)
			{
				reg.eip = 0x4849CF;
				return;
			}
			if (!CardPageIsEqual(aSeedIndex))
			{
				reg.eip = 0x484AD8;
			}
		}
		else
		{
			reg.eip = 0x484AD8;
		}
	}

	void __stdcall HandleCardClick(Register& reg)
	{
		int aSeedIndex = reg.ebx;
		if (!IsCardShowInSeedPacket(aSeedIndex))
		{
			reg.eip = 0x485DFD;
			return;
		}

		uintptr_t aState = ChosenSeedStateAddress((uintptr_t)reg.esi, reg.ecx, aSeedIndex);
		if (*(int*)aState == 1)
		{
			return; // already in bank: let the vanilla cancel-selection path run
		}
		if (!CardPageIsEqual(aSeedIndex))
		{
			reg.eip = 0x485DFD;
		}
	}

	struct HookSite
	{
		DWORD mAddress;
		void(__stdcall* mHandler)(Register&);
		bool mWithoutOriginalCode;
	};

	const HookSite kTraverseCardHooks[] =
	{
		{ 0x004852C2, HandleTraverseCounterEbx, false },
		{ 0x00485E71, HandleTraverseCounterEbx, false },
		{ 0x00484ADE, HandleTraverseCounterEsi, false },
		{ 0x00484B80, HandleTraverseCounterEbx, false },
		{ 0x00485E03, HandleTraverseCounterEbx, false },
		{ 0x00483E03, HandleTraverseCounterEsi, false },
	};

	const HookSite kChosenSeedHooks[] =
	{
		{ 0x483DA7, HandleCtorChosenSeedToEbx, true },
		{ 0x483E7A, HandleCtorChosenSeedToEcx, true },
		{ 0x4841C0, HandleChosenSeedToEsi, true },
		{ 0x484882, HandleDrawStateCompare3, true },
		{ 0x48499E, HandleDrawStateCompare2ToEbx, true },
		{ 0x484B31, HandleDrawStateCompare2ToEax, true },
		{ 0x4850C2, HandleUpdateStateCompareEdx, true },
		{ 0x485231, HandleUpdateChosenSeedToEsi, true },
		{ 0x485DCD, HandleHitTestStateCompare4, true },
		{ 0x485E51, HandleHitTestStateCompare1, true },
		{ 0x485ED6, HandleUpdateAgeAndChosenSeed, true },
		{ 0x486344, HandleClickedSeedToEax, true },
		{ 0x4867B3, HandleExtensionBlockAdjust, false },
		{ 0x486C44, HandleMouseDownStateCompare1, true },
	};
}

void SeedChooserScreenHook::InitHooks()
{
	// The maximum seed type is fixed once all mods registered their objects.
	gMaxSeedType = (int)gModManager->getINewSpecialSeedCards().size() +
		(int)gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1;

	// SeedChooserScreen ctor / dtor.
	HookBegin((LPVOID)0x00483D16, [](Register& reg) {
		CreatePageButton((SeedChooserScreen*)reg.ebp);
		});
	HookBegin((LPVOID)0x004845C3, [](Register& reg) {
		DestroyPageButton();
		});

	// Draw / cursor / update / click for the hand drawn page button.
	HookBegin((LPVOID)0x00484BC9, [](Register& reg) {
		if (gNextPageButton != nullptr)
		{
			gNextPageButton->Draw((Sexy::Graphics*)reg.edi);
		}
		});
	HookBegin((LPVOID)0x00485172, [](Register& reg) {
		if (gNextPageButton != nullptr && gNextPageButton->IsMouseOver())
		{
			reg.eip = 0x00485181;
		}
		});
	HookBegin((LPVOID)0x0048531F, [](Register& reg) {
		if (gNextPageButton != nullptr)
		{
			gNextPageButton->Update();
		}
		UpdatePageCursor();
		});
	HookBegin((LPVOID)0x00486A6B, [](Register& reg) {
		if (gNextPageButton != nullptr && gNextPageButton->IsMouseOver())
		{
			TurnPage();
		}
		});

	// Extended chosen-seed array: loop bounds, object size and zeroing.
	WriteMemoryType(0x48481B, gMaxSeedType);	// vanilla shadow-card count
	WriteMemoryType(0x453B0C, gMaxSeedType);
	WriteMemoryType(0x4867AF, gMaxSeedType);
	WriteMemoryType(0x44FDD9, gMaxSeedType * CHOSEN_SEED_BYTES + 0xD4);

	for (size_t i = 0; i < sizeof(kTraverseCardHooks) / sizeof(kTraverseCardHooks[0]); i++)
	{
		const HookSite& aHook = kTraverseCardHooks[i];
		HookBegin((LPVOID)aHook.mAddress, aHook.mHandler);
	}

	HookBegin((LPVOID)0x483D82, [](Register& reg) {
		int aBytes = gMaxSeedType * CHOSEN_SEED_BYTES - VANILLA_CHOSEN_SEED_BYTES;
		if (aBytes > 0)
		{
			ZeroMemory((void*)(reg.ebp + CHOSEN_SEED_OBJECT_END), aBytes);
		}
		});

	for (size_t i = 0; i < sizeof(kChosenSeedHooks) / sizeof(kChosenSeedHooks[0]); i++)
	{
		const HookSite& aHook = kChosenSeedHooks[i];
		if (aHook.mWithoutOriginalCode)
		{
			HookBegin((LPVOID)aHook.mAddress, aHook.mHandler, OriginalCodeLocation_Without);
		}
		else
		{
			HookBegin((LPVOID)aHook.mAddress, aHook.mHandler);
		}
	}

	HookBegin((LPVOID)0x484425, HandleGetSeedPosition);
	HookBegin((LPVOID)0x00484844, HandleDrawCardBackground);
	HookBegin((LPVOID)0x4849CA, HandleDrawCard);
	HookBegin((LPVOID)0x485DDE, HandleCardClick);
}
