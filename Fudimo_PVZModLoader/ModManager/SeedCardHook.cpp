#include "SeedCardHook.h"
#include "../HookAsm/HookAsm.h"
#include "ModManager.h"
#include "../ModInterface/INewSpecialSeedCard.h"
#include "../PVZ/PVZ.h"

void SeedCardHook::InitHooks()
{
	//冷却时间
	HookBegin((LPVOID)0x00467E3E, [](Register& reg) {
		int aSeedType = reg.ecx;
		auto& aINewSpecialSeedCards = gModManager->getINewSpecialSeedCards();
		if (aSeedType >= (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) && aSeedType < (int)((gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) + aINewSpecialSeedCards.size()))
		{
			reg.eax = aINewSpecialSeedCards[aSeedType - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->GetCardDef().mRefreshTime;
			reg.eip = Asm_Ret();
			return;
		}
		});
	//阳光
	HookBegin((LPVOID)0x00467B4D, [](Register& reg) {
		int aSeedType = reg.eax;
		auto& aINewSpecialSeedCards = gModManager->getINewSpecialSeedCards();
		if (aSeedType >= (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) && aSeedType < (int)((gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) + aINewSpecialSeedCards.size()))
		{
			reg.eax = aINewSpecialSeedCards[aSeedType - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->GetCardDef().mSunMoney;
			reg.eip = Asm_Ret();
			return;
		}
		});
	//卡牌名字
	HookBegin((LPVOID)0x0040F70C, [](Register& reg) {
		std_string_PVZ* aStr = (std_string_PVZ*)(reg.esp + 0x30);
		int aSeedType = reg.eax;
		auto& aINewSpecialSeedCards = gModManager->getINewSpecialSeedCards();
		if (aSeedType >= (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) && aSeedType < (int)((gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) + aINewSpecialSeedCards.size()))
		{
			*aStr = aINewSpecialSeedCards[aSeedType - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->GetCardDef().mName;
			reg.eip = 0x40F7BC;
			return;
		}
		});
	//选卡卡牌名字&描述
	HookBegin((LPVOID)0x00486464, [](Register& reg) {
		int aSeedType = reg.edi;
		SeedChooserScreen* aSeedChooserScreen = (SeedChooserScreen*)reg.ebp;
		auto& aINewSpecialSeedCards = gModManager->getINewSpecialSeedCards();
		if (aSeedType >= (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) && aSeedType < (int)((gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) + aINewSpecialSeedCards.size()))
		{
			aSeedChooserScreen->mToolTip->SetTitle(aINewSpecialSeedCards[aSeedType - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->GetCardDef().mName);
			aSeedChooserScreen->mToolTip->SetLabel(aINewSpecialSeedCards[aSeedType - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->GetCardDef().mTooltip);
			reg.ebx = *(int*)(reg.esp + 0x60);
			reg.eip = 0x0048653A;
			return;
		}
		});
	//绘制卡牌内容贴图
	HookBegin((LPVOID)0x0046620E, [](Register& reg) {
		int aSeedType = reg.ecx;
		float aPosX = *(float*)(reg.esp + 0xA0);
		float aPosY = *(float*)(reg.esp + 0xA4);
		Sexy::Graphics* aGraphics = (Sexy::Graphics*)(reg.esp + 0x1C);
		auto& aINewSpecialSeedCards = gModManager->getINewSpecialSeedCards();
		if (aSeedType >= (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) && aSeedType < (int)((gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) + aINewSpecialSeedCards.size()))
		{
			NewSpecialSeedCardDefinition aCardDef = aINewSpecialSeedCards[aSeedType - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->GetCardDef();
			TodDrawImageScaledF(aGraphics, aCardDef.mImage, aPosX + (aGraphics->mScaleX * aCardDef.mImageOffset.x), aPosY + (aGraphics->mScaleY * aCardDef.mImageOffset.y), aCardDef.mImageScale.x * aGraphics->mScaleX, aCardDef.mImageScale.y * aGraphics->mScaleY);
			reg.eip = 0x466367;
			return;
		}
		});
	//卡牌种下
	HookBegin((LPVOID)0x0040FE25, [](Register& reg) {
		int aGridX = *(int*)(reg.esp + 0x1C);
		int aGridY = *(int*)(reg.esp + 0x18);
		int aSeedType = *(int*)(reg.esp + 0x20);
		Board* aBoard = (Board*)reg.ebp;
		auto& aINewSpecialSeedCards = gModManager->getINewSpecialSeedCards();
		if (aSeedType >= (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) && aSeedType < (int)((gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1) + aINewSpecialSeedCards.size()))
		{
			if (!aBoard->TakeSunMoney(aINewSpecialSeedCards[aSeedType - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->GetCardDef().mSunMoney))
			{
				reg.eip = 0x00410F52;
				return;
			}
			if (aINewSpecialSeedCards[aSeedType - (gModManager->getINewPlants().size() + SEED_ZOMBIE_IMP + 1)]->OnPlanting(aBoard, aGridX, aGridY))
			{
				aBoard->mSeedBank->mSeedPackets[aBoard->mCursorObject->mSeedBankIndex].WasPlanted();
				aBoard->ClearCursor();
				reg.eip = 0x00410F52;
				return;
			}
			else
			{
				reg.eip = 0x00410EF3;
				return;
			}
		}
		});
}
