#include "AlmanacHook.h"
#include "AlmanacDemo.h"
#include "ModLoaderLogger.h"
#include "NewScreenManager.h"
#include "GameCalls.h"
#include "ModUiStrings.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "NewZombieManager.h"
#include "HookInstaller.h"
#include "ReanimatorCacheHook.h"
#include "../ModInterface/INewPlant.h"
#include "../PatchFunction.h"
#include <stdint.h>

// Extra pages replace only the plant grid or zombie portrait slots.
// The game draws and handles the separate Imitater icon on every plant page.
namespace
{
	// Image pointers and functions that the PVZ headers do not expose yet.
	Sexy::Image*& IMAGE_SEEDPACKETFLASH = *(Sexy::Image**)0x6A7AFC;

	// DrawSeedPacket lives in GameCalls.h: the game passes theGrayness in ECX,
	// so a plain cdecl typedef shifts all following arguments by one and leaves
	// ECX with garbage. That was the reason the almanac mod pages drew tinted /
	// broken seed packets.

	// MSVC does not allow __thiscall on free functions, so the virtual function
	// replacements use __fastcall with a dummy EDX parameter: the register and
	// stack layout is identical to __thiscall.
	typedef void(__fastcall* AlmanacDrawFunc)(AlmanacDialog*, void*, Sexy::Graphics*);
	typedef void(__fastcall* AlmanacUpdateFunc)(AlmanacDialog*, void*);
	typedef void(__fastcall* AlmanacMouseUpFunc)(AlmanacDialog*, void*, int, int, int);
	typedef void(__fastcall* AlmanacRemovedFunc)(AlmanacDialog*, void*, Sexy::WidgetManager*);
	AlmanacDrawFunc const AlmanacDrawOriginal = (AlmanacDrawFunc)0x403810;
	AlmanacUpdateFunc const AlmanacUpdateOriginal = (AlmanacUpdateFunc)0x401D30;
	AlmanacMouseUpFunc const AlmanacMouseUpOriginal = (AlmanacMouseUpFunc)0x403C60;
	AlmanacRemovedFunc const AlmanacRemovedOriginal = (AlmanacRemovedFunc)0x401A10;

	// Vanilla plant grid geometry (see AlmanacDialog::GetSeedPosition).
	constexpr int PLANT_COLUMNS = 8;
	constexpr int PLANT_ROWS = 6;
	constexpr int PLANT_SLOTS = PLANT_COLUMNS * PLANT_ROWS; // 48
	constexpr int PLANT_GRID_X = 26;
	constexpr int PLANT_GRID_Y = 92;
	constexpr int PLANT_CELL_W = 52;
	constexpr int PLANT_CELL_H = 78;

	constexpr int PAGE_BUTTON_X = 378;
	constexpr int PAGE_BUTTON_Y = 552;
	constexpr int ZOMBIE_BUTTON_Y = 540;
	constexpr int PAGE_BUTTON_PREV_X = 310;
	constexpr int PAGE_BUTTON_ID_NEXT = 0x7F01;
	constexpr int PAGE_BUTTON_ID_PREV = 0x7F00;
	constexpr int PAGE_LABEL_X = 200;
	constexpr int PAGE_LABEL_Y = 582;

	// The sixth row contains only the special boss slot on the vanilla page.
	constexpr int ZOMBIE_COLUMNS = 5;
	constexpr int ZOMBIE_ROWS = 5;
	constexpr int ZOMBIE_SLOTS = ZOMBIE_COLUMNS * ZOMBIE_ROWS;
	constexpr int ZOMBIE_ICON_SIZE = 76;
	constexpr int ZOMBIE_GRID_X = 22;
	constexpr int ZOMBIE_GRID_Y = 86;
	constexpr int ZOMBIE_CELL_W = 85;
	constexpr int ZOMBIE_CELL_H = 80;

	int gAlmanacPlantPage = 0;
	int gAlmanacZombiePage = 0;
	bool gZombieGridReady = false;
	GameButton* gAlmanacNextPageButton = nullptr;
	GameButton* gAlmanacPrevPageButton = nullptr;

	int GetNewPlantCount()
	{
		return (int)gModManager->getINewPlants().size();
	}

	int GetPlantPageCount()
	{
		int aCount = GetNewPlantCount();
		if (aCount <= 0)
		{
			return 1;
		}
		return 1 + (aCount + PLANT_SLOTS - 1) / PLANT_SLOTS;
	}

	int GetZombiePageCount()
	{
		if (!gZombieGridReady) return 1;
		int aCount = NewZombieManager::GetRegisteredCount();
		if (aCount <= 0)
		{
			return 1;
		}
		return 1 + (aCount + ZOMBIE_SLOTS - 1) / ZOMBIE_SLOTS;
	}

	int GetPageCount(AlmanacDialog* theDialog)
	{
		if (theDialog == nullptr)
		{
			return 1;
		}
		if (theDialog->mOpenPage == ALMANAC_PAGE_PLANTS)
		{
			return GetPlantPageCount();
		}
		if (theDialog->mOpenPage == ALMANAC_PAGE_ZOMBIES)
		{
			return GetZombiePageCount();
		}
		return 1;
	}

	SeedType GetNewPlantSeedType(int theIndex)
	{
		return (SeedType)(SEED_ZOMBIE_IMP + 1 + theIndex);
	}

	void GetPlantSlotPosition(int theSlot, int& theX, int& theY)
	{
		theX = (theSlot % PLANT_COLUMNS) * PLANT_CELL_W + PLANT_GRID_X;
		theY = (theSlot / PLANT_COLUMNS) * PLANT_CELL_H + PLANT_GRID_Y;
	}

	bool IsPointInPlantSlot(int theSlot, int theX, int theY)
	{
		int aPosX, aPosY;
		GetPlantSlotPosition(theSlot, aPosX, aPosY);
		return theX >= aPosX && theX < aPosX + SEED_PACKET_WIDTH &&
			theY >= aPosY && theY < aPosY + SEED_PACKET_HEIGHT;
	}

	bool IsModPlantPage(const AlmanacDialog* theDialog)
	{
		return theDialog && theDialog->mOpenPage == ALMANAC_PAGE_PLANTS && gAlmanacPlantPage > 0;
	}

	SeedType HitTestNewPlants(AlmanacDialog* theDialog, int theX, int theY)
	{
		if (!IsModPlantPage(theDialog) || !theDialog->mMouseVisible)
		{
			return SEED_NONE;
		}
		int aCount = GetNewPlantCount();
		int aStart = (gAlmanacPlantPage - 1) * PLANT_SLOTS;
		for (int aSlot = 0; aSlot < PLANT_SLOTS && aStart + aSlot < aCount; aSlot++)
		{
			if (IsPointInPlantSlot(aSlot, theX, theY))
			{
				return GetNewPlantSeedType(aStart + aSlot);
			}
		}
		return SEED_NONE;
	}

	// The original SeedHitTest is a stack-argument function that pops 0xC
	// bytes, so the replacement must use __stdcall to emit the same ret.
	SeedType __stdcall SeedHitTestEx(AlmanacDialog* theDialog, int theX, int theY)
	{
		return HitTestNewPlants(theDialog, theX, theY);
	}

	int GetZombieIndex(int theSlot)
	{
		return (gAlmanacZombiePage - 1) * ZOMBIE_SLOTS + theSlot;
	}

	int HitTestNewZombies(int theX, int theY)
	{
		int x = theX - ZOMBIE_GRID_X;
		int y = theY - ZOMBIE_GRID_Y;
		if (x < 0 || y < 0 || x >= ZOMBIE_COLUMNS * ZOMBIE_CELL_W || y >= ZOMBIE_ROWS * ZOMBIE_CELL_H ||
			x % ZOMBIE_CELL_W >= ZOMBIE_ICON_SIZE || y % ZOMBIE_CELL_H >= ZOMBIE_ICON_SIZE)
		{
			return ZOMBIE_INVALID;
		}
		int aSlot = y / ZOMBIE_CELL_H * ZOMBIE_COLUMNS + x / ZOMBIE_CELL_W;
		return NewZombieManager::GetRegisteredType(GetZombieIndex(aSlot));
	}

	// A mod may supply a literal name without entries in LawnStrings.txt.
	// Use the current guide title for a missing description. Never replace a translated key.
	void SetAlmanacTextFallback(std_string_PVZ* theKey, const char* theText, std_string_PVZ* theDestination = nullptr)
	{
		if (!TodStringListExists(*theKey))
		{
			typedef void(__thiscall* AssignString)(std_string_PVZ*, const char*, size_t);
			((AssignString)0x404330)(theDestination ? theDestination : theKey, theText, strlen(theText));
		}
	}

	void DrawNewPlants(AlmanacDialog* theDialog, Sexy::Graphics* theGraphics)
	{
		int aCount = GetNewPlantCount();
		int aStart = (gAlmanacPlantPage - 1) * PLANT_SLOTS;
		int aMouseX = theDialog->mApp->mWidgetManager->mLastMouseX;
		int aMouseY = theDialog->mApp->mWidgetManager->mLastMouseY;
		for (int aSlot = 0; aSlot < PLANT_SLOTS && aStart + aSlot < aCount; aSlot++)
		{
			int aPosX, aPosY;
			GetPlantSlotPosition(aSlot, aPosX, aPosY);
			GameCalls::DrawSeedPacket(theGraphics, (float)aPosX, (float)aPosY, GetNewPlantSeedType(aStart + aSlot),
				SEED_NONE, 0.0f, 255, true, false);
			if (theDialog->mMouseVisible && IMAGE_SEEDPACKETFLASH && IsPointInPlantSlot(aSlot, aMouseX, aMouseY))
			{
				theGraphics->DrawImage(IMAGE_SEEDPACKETFLASH, aPosX, aPosY);
			}
		}
	}

	bool gAlmanacPageHandCursor = false;

	void UpdatePageCursor(AlmanacDialog* theDialog)
	{
		if (theDialog == nullptr || theDialog->mApp == nullptr)
		{
			return;
		}
		bool aOver = (gAlmanacNextPageButton != nullptr && gAlmanacNextPageButton->IsMouseOver()) ||
			(gAlmanacPrevPageButton != nullptr && gAlmanacPrevPageButton->IsMouseOver());
		if (aOver)
		{
			theDialog->mApp->SetCursor(Sexy::CURSOR_HAND);
			gAlmanacPageHandCursor = true;
		}
		else if (gAlmanacPageHandCursor)
		{
			theDialog->mApp->SetCursor(Sexy::CURSOR_POINTER);
			gAlmanacPageHandCursor = false;
		}
	}

	void DestroyPageButton()
	{
		if (gAlmanacPrevPageButton != nullptr)
		{
			delete gAlmanacPrevPageButton;
			gAlmanacPrevPageButton = nullptr;
		}
		if (gAlmanacNextPageButton != nullptr)
		{
			delete gAlmanacNextPageButton;
			gAlmanacNextPageButton = nullptr;
		}
	}

	void EnsurePageButton(AlmanacDialog* theDialog)
	{
		if (GetPageCount(theDialog) <= 1 || Sexy::IMAGE_ZEN_NEXTGARDEN == nullptr)
		{
			DestroyPageButton();
			return;
		}
		int aButtonY = theDialog->mOpenPage == ALMANAC_PAGE_ZOMBIES ? ZOMBIE_BUTTON_Y : PAGE_BUTTON_Y;
		if (gAlmanacNextPageButton == nullptr)
		{
			gAlmanacNextPageButton = new GameButton(PAGE_BUTTON_ID_NEXT);
			gAlmanacNextPageButton->mApp = theDialog->mApp;
			gAlmanacNextPageButton->mButtonImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
			gAlmanacNextPageButton->mOverImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
			gAlmanacNextPageButton->mDownImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
			gAlmanacNextPageButton->Resize(PAGE_BUTTON_X, aButtonY,
				Sexy::IMAGE_ZEN_NEXTGARDEN->GetWidth(), Sexy::IMAGE_ZEN_NEXTGARDEN->GetHeight());
		}
		if (gAlmanacPrevPageButton == nullptr)
		{
			// Drawn mirrored by hand: the game only ships a right-pointing
			// "next garden" hand, so the previous button reuses it flipped.
			gAlmanacPrevPageButton = new GameButton(PAGE_BUTTON_ID_PREV);
			gAlmanacPrevPageButton->mApp = theDialog->mApp;
			gAlmanacPrevPageButton->Resize(PAGE_BUTTON_PREV_X, aButtonY,
				Sexy::IMAGE_ZEN_NEXTGARDEN->GetWidth(), Sexy::IMAGE_ZEN_NEXTGARDEN->GetHeight());
		}
		if (gAlmanacNextPageButton != nullptr)
		{
			gAlmanacNextPageButton->mParentWidget = (Sexy::Widget*)theDialog;
		}
		if (gAlmanacPrevPageButton != nullptr)
		{
			gAlmanacPrevPageButton->mParentWidget = (Sexy::Widget*)theDialog;
		}
	}

	bool IsPageButtonUsable(AlmanacDialog* theDialog)
	{
		return gAlmanacNextPageButton != nullptr && GetPageCount(theDialog) > 1 &&
			(theDialog->mOpenPage == ALMANAC_PAGE_PLANTS || theDialog->mOpenPage == ALMANAC_PAGE_ZOMBIES);
	}

	bool IsPrevPageButtonUsable(AlmanacDialog* theDialog)
	{
		return gAlmanacPrevPageButton != nullptr && GetPageCount(theDialog) > 1 &&
			(theDialog->mOpenPage == ALMANAC_PAGE_PLANTS || theDialog->mOpenPage == ALMANAC_PAGE_ZOMBIES);
	}

	void DrawPageControls(AlmanacDialog* theDialog, Sexy::Graphics* theGraphics)
	{
		if (!IsPageButtonUsable(theDialog))
		{
			return;
		}
		if (IsPrevPageButtonUsable(theDialog))
		{
			theGraphics->DrawImageMirror(Sexy::IMAGE_ZEN_NEXTGARDEN,
				gAlmanacPrevPageButton->mX, gAlmanacPrevPageButton->mY, true);
		}
		gAlmanacNextPageButton->Draw(theGraphics);

		char aBuffer[64];
		int aPage = (theDialog->mOpenPage == ALMANAC_PAGE_ZOMBIES) ? gAlmanacZombiePage : gAlmanacPlantPage;
		ModUiStrings::FormatPageOf(aBuffer, sizeof(aBuffer), aPage + 1, GetPageCount(theDialog));
		std_string_PVZ aLabel(aBuffer);
		Sexy::Color aColor = (theDialog->mOpenPage == ALMANAC_PAGE_ZOMBIES)
			? Sexy::Color(235, 235, 210) : Sexy::Color(42, 42, 90);
		TodDrawStringFix(theGraphics, aLabel, PAGE_LABEL_X, PAGE_LABEL_Y, Sexy::FONT_BRIANNETOD12,
			aColor, DS_ALIGN_LEFT);
	}

	void __fastcall AlmanacDrawHook(AlmanacDialog* theDialog, void*, Sexy::Graphics* theGraphics)
	{
		if (AlmanacDemo::Showing(theDialog))
		{
			AlmanacDemo::Draw(theDialog, theGraphics);
			return;
		}
		AlmanacDrawOriginal(theDialog, nullptr, theGraphics);
		if (IsModPlantPage(theDialog))
		{
			DrawNewPlants(theDialog, theGraphics);
		}
		if (!AlmanacDemo::GuideOpen(theDialog)) DrawPageControls(theDialog, theGraphics);
		AlmanacDemo::Draw(theDialog, theGraphics);
	}

	void __fastcall AlmanacUpdateHook(AlmanacDialog* theDialog, void*)
	{
		if (AlmanacDemo::Showing(theDialog))
		{
			AlmanacDemo::Update(theDialog);
			return;
		}
		AlmanacUpdateOriginal(theDialog, nullptr);
		EnsurePageButton(theDialog);
		if (gAlmanacNextPageButton != nullptr)
		{
			gAlmanacNextPageButton->Update();
		}
		if (gAlmanacPrevPageButton != nullptr)
		{
			gAlmanacPrevPageButton->Update();
		}
		if (!AlmanacDemo::GuideOpen(theDialog)) UpdatePageCursor(theDialog);
		NewScreenManager::Update(theDialog);
		AlmanacDemo::Update(theDialog);
	}

	void TurnAlmanacPage(AlmanacDialog* theDialog, int theStep)
	{
		int aPageCount = GetPageCount(theDialog);
		if (aPageCount <= 1)
		{
			return;
		}
		theDialog->mApp->PlaySample(Sexy::SOUND_TAP);
		if (theDialog->mOpenPage == ALMANAC_PAGE_ZOMBIES)
		{
			gAlmanacZombiePage = (gAlmanacZombiePage + theStep + aPageCount) % aPageCount;
			theDialog->mSelectedZombie = gAlmanacZombiePage == 0 ? ZOMBIE_NORMAL :
				(ZombieType)NewZombieManager::GetRegisteredType(GetZombieIndex(0));
			theDialog->SetupZombie();
			return;
		}
		gAlmanacPlantPage = (gAlmanacPlantPage + theStep + aPageCount) % aPageCount;
		// Keep the current selection across page turns: the user may want to
		// compare the details panel while browsing another page.
	}

	void __fastcall AlmanacMouseUpHook(AlmanacDialog* theDialog, void*, int theX, int theY, int theClickCount)
	{
		if (AlmanacDemo::MouseUp(theDialog, theX, theY, theClickCount)) return;
		// Switching tabs always returns to the vanilla page.
		if (theDialog->mPlantButton->IsMouseOver() || theDialog->mZombieButton->IsMouseOver() ||
			theDialog->mIndexButton->IsMouseOver())
		{
			if (gAlmanacZombiePage > 0)
			{
				theDialog->mSelectedZombie = ZOMBIE_NORMAL;
			}
			gAlmanacPlantPage = 0;
			gAlmanacZombiePage = 0;
		}

		if (!AlmanacDemo::GuideOpen(theDialog) && IsPageButtonUsable(theDialog) && gAlmanacNextPageButton->IsMouseOver())
		{
			TurnAlmanacPage(theDialog, 1);
			return;
		}
		if (!AlmanacDemo::GuideOpen(theDialog) && IsPrevPageButtonUsable(theDialog) && gAlmanacPrevPageButton->IsMouseOver())
		{
			TurnAlmanacPage(theDialog, -1);
			return;
		}
		if (theDialog->mOpenPage > ALMANAC_PAGE_ZOMBIES &&
			!theDialog->mCloseButton->IsMouseOver() && !theDialog->mIndexButton->IsMouseOver() &&
			NewScreenManager::MouseUp(theDialog, theX, theY, theClickCount)) return;
		AlmanacMouseUpOriginal(theDialog, nullptr, theX, theY, theClickCount);
	}

	void __fastcall AlmanacRemovedHook(AlmanacDialog* theDialog, void*, Sexy::WidgetManager* theManager)
	{
		AlmanacDemo::Reset();
		NewScreenManager::Leave(theDialog);
		AlmanacRemovedOriginal(theDialog, nullptr, theManager);
		DestroyPageButton();
		gAlmanacPlantPage = 0;
		gAlmanacZombiePage = 0;
		gAlmanacPageHandCursor = false;
	}

	int FindRegisteredZombie(ZombieType theType)
	{
		for (int i = 0; i < NewZombieManager::GetRegisteredCount(); ++i)
		{
			if (NewZombieManager::GetRegisteredType(i) == theType)
				return i;
		}
		return -1;
	}
}

// Page state belongs to the loader and is shared by every Mod.
void AlmanacDialog::ShowPlant(SeedType theSeedType)
{
	if (theSeedType < 0)
		return;

	const int anIndex = theSeedType - (SEED_ZOMBIE_IMP + 1);
	if (anIndex >= 0 && (!gModManager || anIndex >= GetNewPlantCount()))
		return;
	if (anIndex < 0 && theSeedType >= NUM_SEED_TYPES)
		return;

	gAlmanacPlantPage = anIndex < 0 ? 0 : 1 + anIndex / PLANT_SLOTS;
	mSelectedSeed = theSeedType;
	SetPage(ALMANAC_PAGE_PLANTS);
}

void AlmanacDialog::ShowZombie(ZombieType theZombieType)
{
	if (theZombieType < 0)
		return;

	const int anIndex = theZombieType < NUM_ZOMBIE_TYPES ? -1 : FindRegisteredZombie(theZombieType);
	if (theZombieType >= NUM_ZOMBIE_TYPES && (!gZombieGridReady || anIndex < 0))
		return;

	gAlmanacZombiePage = anIndex < 0 ? 0 : 1 + anIndex / ZOMBIE_SLOTS;
	mSelectedZombie = theZombieType;
	SetPage(ALMANAC_PAGE_ZOMBIES);
}

ZombieType AlmanacDialog::GetZombieType(int theIndex)
{
	if (theIndex < 0)
		return ZOMBIE_INVALID;
	if (theIndex < NUM_ZOMBIE_TYPES)
		return static_cast<ZombieType>(theIndex);

	return static_cast<ZombieType>(NewZombieManager::GetRegisteredType(theIndex - NUM_ZOMBIE_TYPES));
}

void AlmanacDialog::GetZombiePosition(ZombieType theZombieType, int& x, int& y)
{
	if (theZombieType == ZOMBIE_BOSS)
	{
		x = 192;
		y = 486;
		return;
	}

	int aSlot = theZombieType;
	if (theZombieType >= NUM_ZOMBIE_TYPES)
		aSlot = FindRegisteredZombie(theZombieType) % ZOMBIE_SLOTS;
	if (aSlot < 0)
	{
		x = y = -1;
		return;
	}
	x = ZOMBIE_GRID_X + aSlot % ZOMBIE_COLUMNS * ZOMBIE_CELL_W;
	y = ZOMBIE_GRID_Y + aSlot / ZOMBIE_COLUMNS * ZOMBIE_CELL_H;
}

void AlmanacHook::InitHooks()
{
	// Reset the sub page state whenever a fresh almanac dialog is opened.
	if (!AlmanacDemo::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "Almanac preview hooks unavailable");
	HookBegin((LPVOID)0x450180, [](Register& reg) {
		AlmanacDemo::Reset();
		gAlmanacPlantPage = 0;
		gAlmanacZombiePage = 0;
		gAlmanacPageHandCursor = false;
		DestroyPageButton();
		});

	// DrawPlants has just initialized the loop counter and saved the hovered seed.
	// Start at the Imitater on mod pages so no vanilla cards need to be painted over.
	HookBegin((LPVOID)0x40219A, [](Register& reg) {
		if (IsModPlantPage((AlmanacDialog*)reg.ebx)) reg.edi = SEED_IMITATER;
		}, OriginalCodeLocation_Front);

	// Let the original SeedHitTest handle the header, including unlock and hover.
	HookBegin((LPVOID)0x403940, [](Register& reg) {
		auto dialog = *(AlmanacDialog**)(reg.esp + 4);
		int y = *(int*)(reg.esp + 12);
		if (IsModPlantPage(dialog) && y >= PLANT_GRID_Y)
			reg.eip = (int32_t)(uintptr_t)&SeedHitTestEx;
		});

	// ZombieHitTest is shared by Update, DrawZombies and MouseDown. Keep the
	// original mouse visibility and page checks. Empty cells must return -1.
	DataArrayHooks::Installer grid;
	grid.Add(0x403BB0, [](Register& reg) {
		AlmanacDialog* aDialog = *(AlmanacDialog**)(reg.esp + 4);
		if (gAlmanacZombiePage > 0 && aDialog->mOpenPage == ALMANAC_PAGE_ZOMBIES)
		{
			reg.eax = ((Sexy::Widget*)aDialog)->mMouseVisible ?
				HitTestNewZombies(reg.edi, reg.esi) : ZOMBIE_INVALID;
			reg.eip = Asm_Ret(4);
		}
		});

	// The loop counter is saved at [esp+18h]. Use the same registered type
	// for both hover passes, the portrait, and ZombieHitTest.
	grid.Add(0x402DA3, [](Register& reg) {
		if (gAlmanacZombiePage == 0)
		{
			return;
		}
		int aSlot = reg.ebp;
		int aType = (unsigned)aSlot < ZOMBIE_SLOTS ? NewZombieManager::GetRegisteredType(GetZombieIndex(aSlot)) : ZOMBIE_INVALID;
		if (aType == ZOMBIE_INVALID)
		{
			reg.eip = 0x403248; // next cell, including the unused boss slot
			return;
		}
		reg.ebp = aType;
		reg.eax = 1;
		reg.eip = 0x402DB2; // visible, skip ZombieIsShown
		});

	// 1051 inlines the cache lookup here. Never index its fixed array with
	// a mod ID. Reuse the cell's clipped graphics and keep the original border.
	grid.Add(0x403165, [](Register& reg) {
		if (gAlmanacZombiePage <= 0 || reg.ebp < NUM_ZOMBIE_TYPES) return;
		auto cache = (ReanimatorCache*)reg.esi;
		auto graphics = (Sexy::Graphics*)(reg.esp + 0x34);
		auto type = (ZombieType)reg.ebp;
		if (ReanimatorCacheHook::GetImage(cache, PVZArray::Member::ZombieImages, type, false))
			cache->DrawCachedZombie(graphics, 0.f, 0.f, type);
		reg.eip = 0x4031AC;
		});
	gZombieGridReady = grid.Finish();

	// Only replace the temporary text of a newly registered seed, after
	// DrawPlants creates [NAME_DESCRIPTION] and before it looks that key up.
	HookBegin((LPVOID)0x4024F4, [](Register& reg) {
		auto dialog = *(AlmanacDialog**)(reg.esp + 0x170);
		if (!dialog || dialog->mSelectedSeed <= SEED_ZOMBIE_IMP) return;
		// GetNameString has already translated the title at [esp+D8h].
		// Check the original key before using a literal registered name.
		const char* name = GetPlantDefinition(dialog->mSelectedSeed).mPlantName;
		if (name && *name)
		{
			std_string_PVZ key("[");
			key.append(name);
			key.append("]");
			SetAlmanacTextFallback(&key, name, (std_string_PVZ*)(reg.esp + 0xD8));
		}
		SetAlmanacTextFallback((std_string_PVZ*)(reg.esp + 0xA0),
			AlmanacDemo::Description(false, dialog->mSelectedSeed));
	});

	// Both StrFormat calls write the translation key to [esp+A0h].
	HookBegin((LPVOID)0x4034F0, [](Register& reg) {
		ZombieDefinition* aDef = (ZombieDefinition*)reg.ebx;
		if (aDef->mZombieType >= NUM_ZOMBIE_TYPES)
		{
			SetAlmanacTextFallback((std_string_PVZ*)(reg.esp + 0xA0), aDef->mZombieName);
		}
		});
	HookBegin((LPVOID)0x403634, [](Register& reg) {
		ZombieDefinition* aDef = (ZombieDefinition*)reg.ebx;
		if (aDef->mZombieType >= NUM_ZOMBIE_TYPES)
		{
			SetAlmanacTextFallback((std_string_PVZ*)(reg.esp + 0xA0),
				AlmanacDemo::Description(true, aDef->mZombieType));
		}
		});

	// Replace the four AlmanacDialog virtual functions. The vtable lives in
	// .rdata, WriteMemoryType takes care of VirtualProtect.
	WriteMemoryType(0x655614, (uintptr_t)&AlmanacRemovedHook);	// +0x54 RemovedFromManager
	WriteMemoryType(0x655618, (uintptr_t)&AlmanacUpdateHook);	// +0x58 Update
	WriteMemoryType(0x655628, (uintptr_t)&AlmanacDrawHook);		// +0x68 Draw
	WriteMemoryType(0x6556A0, (uintptr_t)&AlmanacMouseUpHook);	// +0xE0 MouseUp
}
