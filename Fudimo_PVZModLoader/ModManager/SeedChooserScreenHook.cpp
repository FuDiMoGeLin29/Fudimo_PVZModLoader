#include "SeedChooserScreenHook.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include "ModManager.h"
#include "../PatchFunction.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/INewSpecialSeedCard.h"
#include "../PtrAPI.h"
#include <cmath>

GameButton* SeedChooserScreenHook::gNextPageButton = nullptr;
int SeedChooserScreenHook::gNowSeedChooserScreenPage = 0;

bool IsCardShowInSeedPacket(int theSeedIndex)
{
	if (theSeedIndex < NUM_SEED_TYPES)
	{
		return true;
	}
	else if (theSeedIndex >= NUM_SEED_TYPES && theSeedIndex <= SEED_ZOMBIE_IMP)
	{
		return false;
	}
	else if (theSeedIndex > SEED_ZOMBIE_IMP && theSeedIndex < ((gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)))
	{
		auto& aINewPlants = gModManager->getINewPlants();
		return aINewPlants[theSeedIndex - (SEED_ZOMBIE_IMP + 1)]->IsShowInSeedPacket();
	}
	else
	{
		auto& aINewSpecialSeedCards = gModManager->getINewSpecialSeedCards();
		return aINewSpecialSeedCards[theSeedIndex - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->IsShowInSeedPacket();
	}
}

int GetShowInPacketNum()
{
	int aShowInPacketNum = 0;
	int aMaxSeedType = gModManager->getINewSpecialSeedCards().size() + gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1;
	for (int i = 0; i < aMaxSeedType; i++)
	{
		if (IsCardShowInSeedPacket(i))
		{
			aShowInPacketNum++;
		}
	}
	return aShowInPacketNum;
}

int GetCardTrueIndex(int theSeedIndex)
{
	int aMaxSeedType = gModManager->getINewSpecialSeedCards().size() + gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1;
	int aTrueIndex = -1;
	for (int i = 0; i < aMaxSeedType; i++)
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
	if (IsCardShowInSeedPacket(theSeedIndex))
	{
		int aCardTrueIndex = GetCardTrueIndex(theSeedIndex);
		return ((aCardTrueIndex > SEED_IMITATER ? aCardTrueIndex - 1 : aCardTrueIndex) / 48) == SeedChooserScreenHook::gNowSeedChooserScreenPage;
	}
	else
	{
		return false;
	}
}

void SeedChooserScreenHook::InitHooks()
{
	//SeedChooserScreen::SeedChooserScreen() Hook
	HookBegin((LPVOID)0x00483D16, [](Register& reg) {
		SeedChooserScreen* aSeedChooserScreen = (SeedChooserScreen*)reg.ebp;
		gNextPageButton = new GameButton(SeedChooserScreen_NextPage);
		gNextPageButton->mButtonImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
		gNextPageButton->mOverImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
		gNextPageButton->mDownImage = Sexy::IMAGE_ZEN_NEXTGARDEN;
		gNextPageButton->Resize(465, 450, Sexy::IMAGE_ZEN_NEXTGARDEN->GetWidth(), Sexy::IMAGE_ZEN_NEXTGARDEN->GetHeight());
		gNextPageButton->mParentWidget = aSeedChooserScreen;

		gNowSeedChooserScreenPage = 0;
		});
	//SeedChooserScreen::~SeedChooserScreen() Hook
	HookBegin((LPVOID)0x004845C3, [](Register& reg) {
		SeedChooserScreen* aSeedChooserScreen = (SeedChooserScreen*)reg.edi;
		if(gNextPageButton) delete gNextPageButton;
		gNowSeedChooserScreenPage = 0;
		});
	//SeedChooserScreen::Draw() Hook
	HookBegin((LPVOID)0x00484BC9, [](Register& reg) {
		Sexy::Graphics* g = (Sexy::Graphics*)reg.edi;
		gNextPageButton->Draw(g);
		});
	//SeedChooserScreen::UpdateCursor() Hook
	HookBegin((LPVOID)0x00485172, [](Register& reg) {
		if (gNextPageButton->IsMouseOver())
		{
			reg.eip = 0x00485181;
		}
		});
	//SeedChooserScreen::Update() Hook
	HookBegin((LPVOID)0x0048531F, [](Register& reg) {
		gNextPageButton->Update();
		});
	//SeedChooserScreen::MouseDown() Hook
    HookBegin((LPVOID)0x00486A6B, [](Register& reg) {
		if (gNextPageButton->IsMouseOver())
		{
			LawnApp* aLawnApp = ReadPtr(LawnApp*, 0x6A9EC0);
			aLawnApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
			int aMaxSeedNum = GetShowInPacketNum();
			int aMaxPage = std::ceil((float)aMaxSeedNum / 48.f);
            if (gNowSeedChooserScreenPage < aMaxPage - 1)
            {
                gNowSeedChooserScreenPage++;
            }
			else
			{
				gNowSeedChooserScreenPage = 0;
			}
		}
		});
	int aMaxSeedType = gModManager->getINewSpecialSeedCards().size() + gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1;
	WriteMemoryType(0x48481B, aMaxSeedType);
	/*WriteMemoryType(0x4852C1, aMaxSeedType);
	WriteMemoryType(0x485E70, aMaxSeedType);
	WriteMemoryType(0x484ADD, aMaxSeedType);
	WriteMemoryType(0x484B7F, aMaxSeedType);
	WriteMemoryType(0x485E02, aMaxSeedType);
	WriteMemoryType(0x483E02, aMaxSeedType);*/
	auto aHandleTraverseCard = [](Register& reg) {
		int aMaxSeedType = gModManager->getINewSpecialSeedCards().size() + gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1;
		switch (reg.fromAddress)
		{
		case 0x00485E03:
		case 0x00484B80:
		case 0x00485E71:
		case 0x004852C2:
		{
			reg.eflags = Asm_Cmp(reg.ebx, aMaxSeedType);
			break;
		}
		case 0x00483E03:
		case 0x00484ADE:
		{
			reg.eflags = Asm_Cmp(reg.esi, aMaxSeedType);
			break;
		}
		}
		};
	HookBegin((LPVOID)0x004852C2, aHandleTraverseCard);
	HookBegin((LPVOID)0x00485E71, aHandleTraverseCard);
	HookBegin((LPVOID)0x00484ADE, aHandleTraverseCard);
	HookBegin((LPVOID)0x00484B80, aHandleTraverseCard);
	HookBegin((LPVOID)0x00485E03, aHandleTraverseCard);
	HookBegin((LPVOID)0x00483E03, aHandleTraverseCard);
	WriteMemoryType(0x453B0C, aMaxSeedType);
	WriteMemoryType(0x4867AF, aMaxSeedType);
	WriteMemoryType(0x44FDD9, aMaxSeedType * 0x3C + 0xD4);
	HookBegin((LPVOID)0x483D82, [](Register& reg) {
		void* aDstMemory = (void*)(reg.ebp + 0xD40);
		int aMaxSeedType = gModManager->getINewSpecialSeedCards().size() + gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1;
		ZeroMemory(aDstMemory, aMaxSeedType * 0x3C - 0xC6C);
		});
	auto aHandleId53AndAboveCards = [](Register& reg) {
		switch (reg.fromAddress)
		{
		case 0x483DA7:
		{
			int aSeedType = reg.esi;
			reg.ebx = reg.ebp + reg.edx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.ebx += 0x30;
			}
			break;
		}
		case 0x483E7A:
		{
			int aSeedType = reg.ecx;
			reg.ecx = reg.ebp + reg.edx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.ecx += 0x30;
			}
			break;
		}
		case 0x4841C0:
		{
			int aSeedType = reg.ebx;
			reg.esi = reg.eax + reg.ecx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.esi += 0x30;
			}
			break;
		}
		case 0x484882:
		{
			int aSeedType = reg.esi;
			uintptr_t aCmpMemory = (uintptr_t)(reg.edx + reg.ecx * 4 + 0xC8);
			reg.eax = reg.edx + reg.ecx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.eax += 0x30;
				aCmpMemory += 0x30;
			}
			reg.eflags = Asm_Cmp(*(int*)aCmpMemory, 3);
			reg.eip = 0x00484891;
			break;
		}
		case 0x48499E:
		{
			int aSeedType = reg.esi;
			uintptr_t aCmpMemory = (uintptr_t)(reg.ecx + reg.edx * 4 + 0xC8);
			reg.ebx = reg.ecx + reg.edx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.ebx += 0x30;
				aCmpMemory += 0x30;
			}
			reg.eflags = Asm_Cmp(*(int*)aCmpMemory, 2);
			reg.eax = *(int*)aCmpMemory;
			reg.eip = 0x004849AF;
			break;
		}
		case 0x484B31:
		{
			int aSeedType = reg.ebx;
			uintptr_t aCmpMemory = (uintptr_t)(reg.esi + reg.edx * 4 + 0xC8);
			reg.eax = reg.esi + reg.edx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.eax += 0x30;
				aCmpMemory += 0x30;
			}
			reg.eflags = Asm_Cmp(*(int*)aCmpMemory, 2);
			reg.ecx = *(int*)aCmpMemory;
			reg.eip = 0x00484B42;
			break;
		}
		case 0x4850C2:
		{
			int aSeedType = reg.eax;
			uintptr_t aCmpMemory = (uintptr_t)(reg.esi + reg.ecx * 4 + 0xC8);
			reg.ecx = reg.esi + reg.ecx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.ecx += 0x30;
				aCmpMemory += 0x30;
			}
			reg.eflags = Asm_Cmp(*(int*)aCmpMemory, reg.edx);
			reg.eip = 0x004850D0;
			break;
		}
		case 0x485231:
		{
			int aSeedType = reg.ebx;
			reg.esi = reg.ebp + reg.eax * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.esi += 0x30;
			}
			break;
		}
		case 0x485DCD:
		{
			int aSeedType = reg.ebx;
			uintptr_t aCmpMemory = (uintptr_t)(reg.esi + reg.ecx * 4 + 0xC8);
			reg.eax = reg.esi + reg.ecx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.eax += 0x30;
				aCmpMemory += 0x30;
			}
			reg.eflags = Asm_Cmp(*(int*)aCmpMemory, 4);
			reg.eip = 0x00485DDC;
			break;
		}
		case 0x485E51:
		{
			int aSeedType = reg.ebx;
			uintptr_t aCmpMemory = (uintptr_t)(reg.esi + reg.ecx * 4 + 0xC8);
			reg.eax = reg.esi + reg.ecx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.eax += 0x30;
				aCmpMemory += 0x30;
			}
			reg.eflags = Asm_Cmp(*(int*)aCmpMemory, 1);
			reg.eip = 0x00485E60;
			break;
		}
		case 0x485ED6:
		{
			int aSeedType = reg.eax;
			reg.eax = *(int*)(reg.esi + 0xD1C);
			reg.ebx = reg.esi + reg.edx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.ebx += 0x30;
			}
			reg.eip = 0x00485EE3;
			break;
		}
		case 0x486344:
		{
			int aSeedType = reg.edi;
			reg.eax = reg.ebp + reg.edx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.eax += 0x30;
			}
			break;
		}
		case 0x4867B3:
		{
			int aMaxSeedType = gModManager->getINewSpecialSeedCards().size() + gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1;
			if (reg.ebx == (aMaxSeedType - NUM_SEED_TYPES))
			{
				reg.edi += 0x30;
			}
			break;
		}
		case 0x486C44:
		{
			int aSeedType = reg.ebx;
			uintptr_t aCmpMemory = (uintptr_t)(reg.esi + reg.edx * 4 + 0xC8);
			reg.eax = reg.esi + reg.edx * 4 + 0xA4;
			if (aSeedType >= NUM_SEED_TYPES)
			{
				reg.eax += 0x30;
				aCmpMemory += 0x30;
			}
			reg.eflags = Asm_Cmp(*(int*)aCmpMemory, 1);
			reg.ecx = *(int*)aCmpMemory;
			reg.eip = 0x00486C55;
			break;
		}
		}
		};
	HookBegin((LPVOID)0x483DA7, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x483E7A, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x4841C0, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x484882, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x48499E, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x484B31, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x4850C2, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x485231, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x485DCD, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x485E51, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x485ED6, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x486344, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	HookBegin((LPVOID)0x4867B3, aHandleId53AndAboveCards);
	HookBegin((LPVOID)0x486C44, aHandleId53AndAboveCards, OriginalCodeLocation_Without);
	//GetSeedPositionInChooser Hook
	HookBegin((LPVOID)0x484425, [](Register& reg) {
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
		});
	//DrawCardBackground Hook
	HookBegin((LPVOID)0x00484844, [](Register& reg) {
		int aSeedIndex = reg.esi;
		if (IsCardShowInSeedPacket(aSeedIndex))
		{
			if (!CardPageIsEqual(aSeedIndex))
			{
				reg.eip = 0x4848DD;
			}
		}
		else
		{
			reg.eip = 0x4848DD;
		}
		});
	//DrawCard Hook
	HookBegin((LPVOID)0x4849CA, [](Register& reg) {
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
		});
	//CardClick Hook
	HookBegin((LPVOID)0x485DDE, [](Register& reg) {
		int aSeedIndex = reg.ebx;
		if (IsCardShowInSeedPacket(aSeedIndex))
		{
			uintptr_t aCmpMemory = (uintptr_t)(reg.esi + reg.ecx * 4 + 0xC8);
			if (aSeedIndex >= NUM_SEED_TYPES)
			{
				aCmpMemory += 0x30;
			}
			if (*(int*)aCmpMemory == 1)
			{
				return;
			}
			if (!CardPageIsEqual(aSeedIndex))
			{
				reg.eip = 0x485DFD;
			}
		}
		else
		{
			reg.eip = 0x485DFD;
		}
		});
}
