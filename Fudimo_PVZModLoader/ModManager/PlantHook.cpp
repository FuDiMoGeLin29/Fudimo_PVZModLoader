#include "PlantHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "NewEquipmentManager.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/IPlantEvent.h"
#include "../ModInterface/IExtraClass.h"
#include "../ModManager/FudimoIExtraClass.h"
#include "../PtrAPI.h"
#include "NewPlantManager.h"
#include "ExtraClassSyncFuncs.h"

static bool MatchesPlantEvent(IPlantEvent* theEvent, Plant* thePlant)
{
	int aType = theEvent->getPlantType();
	return aType == -1 || aType == thePlant->mSeedType;
}

//只分发版本 2 新增的回调，旧版 Mod 的虚表较短。
template<class Callback>
static void ForEachPlantEvent(Plant* thePlant, Callback theCallback)
{
	auto* aNewPlant = gModManager->getNewPlant(thePlant->mSeedType - SEED_ZOMBIE_IMP - 1);
	if (aNewPlant && aNewPlant->GetVTableVersion() >= 2)
	{
		theCallback(aNewPlant);
	}
	for (IPlantEvent* aEvent : gModManager->getIPlantEvents())
	{
		if (aEvent->GetVTableVersion() >= 2 && MatchesPlantEvent(aEvent, thePlant))
		{
			theCallback(aEvent);
		}
	}
}

void PlantHook::InitHooks()
{
	HookBegin((LPVOID)0x463E40, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.eax;
		NewEquipmentManager::Update(aPlant);
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->Update(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x465A90, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)aStack[1];
		Sexy::Graphics* g = (Sexy::Graphics*)aStack[2];
		if (!g || (aPlant->mSeedType <= SEED_ZOMBIE_IMP && gModManager->getIPlantEvents().empty())) return;
		g->PushState();
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->Draw(aPlant, gModManager->getIExtraClass(), g);
			});
		g->PopState();
		});
	HookBegin((LPVOID)0x4679B0, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)aStack[1];
		if (aPlant->mDead) return;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->Die(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x462B80, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)aStack[1];
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->Squish(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x4666A0, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)aStack[1];
		bool aHandled = false;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			aHandled |= theEvent->DoSpecial(aPlant, gModManager->getIExtraClass());
			});
		if (aHandled) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x45E860, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)reg.eax;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->SetSleeping(aPlant, gModManager->getIExtraClass(), (bool)(aStack[1] & 255));
			});
		});
	HookBegin((LPVOID)0x45F9A0, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.edi;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->UpdateProductionPlant(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x464820, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.eax;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->UpdateShooting(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x45EB10, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.eax;
		PlantWeapon aPlantWeapon = *(PlantWeapon*)(reg.esp + 0x4);
		auto& aINewPlants = gModManager->getINewPlants();
		int theFlags = 0;
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1) &&
			(size_t)(aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)) < aINewPlants.size())
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->GetDamageRangeFlags(aPlant, gModManager->getIExtraClass(), aPlantWeapon, theFlags);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (MatchesPlantEvent(aIPlantEvents[i], aPlant))
			{
				aIPlantEvents[i]->GetDamageRangeFlags(aPlant, gModManager->getIExtraClass(), aPlantWeapon, theFlags);
			}
		}
		if (theFlags != 0)
		{
            reg.eax = theFlags;
			reg.eip = Asm_Ret(4);
			return;
		}
		});
	HookBegin((LPVOID)0x0045E75F, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ebx;
		if (aPlant->mBoard != nullptr)
		{
			gModManager->getPlantExtraClass().Clear(aPlant->mBoard->mPlants, aPlant);
		}
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1) &&
			(size_t)(aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)) < aINewPlants.size())
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->Initialize(aPlant, gModManager->getIExtraClass());
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (MatchesPlantEvent(aIPlantEvents[i], aPlant))
			{
				aIPlantEvents[i]->Initialize(aPlant, gModManager->getIExtraClass());
			}
		}
		}, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x0046317C, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.edi;
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1) &&
			(size_t)(aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)) < aINewPlants.size())
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->UpdateAbilities(aPlant, gModManager->getIExtraClass());
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (MatchesPlantEvent(aIPlantEvents[i], aPlant))
			{
				aIPlantEvents[i]->UpdateAbilities(aPlant, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x00466EAF, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ebp;
		PlantWeapon aPlantWeapon = (PlantWeapon)reg.ebx;
		Zombie* aTargetZombie = *(Zombie**)(reg.esp + 0x34);
		int aRow = *(int*)(reg.esp + 0x38);
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1) &&
			(size_t)(aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)) < aINewPlants.size())
		{
			if (aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->OnFire(aPlant, gModManager->getIExtraClass(), aTargetZombie, aRow, aPlantWeapon))
			{
				reg.eip = 0x00466EA5;
				return;
			}
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (MatchesPlantEvent(aIPlantEvents[i], aPlant))
			{
				if (aIPlantEvents[i]->OnFire(aPlant, gModManager->getIExtraClass(), aTargetZombie, aRow, aPlantWeapon))
				{
					reg.eip = 0x00466EA5;
					return;
				}
			}
		}
		});
	//原版选完子弹（包括玉米投手的黄油）之后再分发事件。
	HookBegin((LPVOID)0x466F2D, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ebp;
		ProjectileType& aProjectileType = *(ProjectileType*)(reg.esp + 0x10);
		int aCount = NUM_PROJECTILES + (int)gModManager->getINewProjectiles().size();
		if (aPlant->mSeedType > SEED_ZOMBIE_IMP)
		{
			auto aNewPlant = gModManager->getNewPlant(aPlant->mSeedType - SEED_ZOMBIE_IMP - 1);
			if (aNewPlant != nullptr)
			{
				ProjectileType aType = aNewPlant->GetFireProjectileType(aPlant, gModManager->getIExtraClass());
				aProjectileType = aType >= 0 && aType < aCount ? aType : PROJECTILE_PEA;
			}
		}
		for (auto aEvent : gModManager->getIPlantEvents())
		{
			if (MatchesPlantEvent(aEvent, aPlant))
			{
				ProjectileType aType = aEvent->GetFireProjectileType(aPlant, gModManager->getIExtraClass());
				if (aType >= 0 && aType < aCount)
				{
					aProjectileType = aType;
				}
			}
		}
		});
	auto aOverrideColorHook = [](Register& reg) { 
		Reanimation* aReanim = (Reanimation*)reg.ebx;
		Plant* aPlant = *(Plant**)(reg.ebp + 0x8);
		ColorOverrider aColorOverride;
		aColorOverride.mColorOverride = aReanim->mColorOverride;
        aColorOverride.mEnableExtraAdditiveDraw = aReanim->mEnableExtraAdditiveDraw;
        aColorOverride.mEnableExtraOverlayDraw = aReanim->mEnableExtraOverlayDraw;
        aColorOverride.mExtraAdditiveColor = aReanim->mExtraAdditiveColor;
        aColorOverride.mExtraOverlayColor = aReanim->mExtraOverlayColor;
        aColorOverride.mFilterEffect = aReanim->mFilterEffect;
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1) &&
			(size_t)(aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)) < aINewPlants.size())
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->OverrideColor(aPlant, gModManager->getIExtraClass(), aColorOverride);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (MatchesPlantEvent(aIPlantEvents[i], aPlant))
			{
				aIPlantEvents[i]->OverrideColor(aPlant, gModManager->getIExtraClass(), aColorOverride);
			}
		}
        aReanim->mColorOverride = aColorOverride.mColorOverride;
        aReanim->mEnableExtraAdditiveDraw = aColorOverride.mEnableExtraAdditiveDraw;
        aReanim->mEnableExtraOverlayDraw = aColorOverride.mEnableExtraOverlayDraw;
        aReanim->mExtraAdditiveColor = aColorOverride.mExtraAdditiveColor;
        aReanim->mExtraOverlayColor = aColorOverride.mExtraOverlayColor;
        aReanim->mFilterEffect = aColorOverride.mFilterEffect;
		};
	HookBegin((LPVOID)0x004638C4, aOverrideColorHook);
	HookBegin((LPVOID)0x004638DB, aOverrideColorHook);
	HookBegin((LPVOID)0x463E2C, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ebx;
		Reanimation* aReanim = (Reanimation*)reg.ebp;
		Sexy::SexyTransform2D& aMatrix = aReanim->mOverlayMatrix;
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1) &&
			(size_t)(aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)) < aINewPlants.size())
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->OverrideReanimMatrix(aPlant, gModManager->getIExtraClass(), aMatrix);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (MatchesPlantEvent(aIPlantEvents[i], aPlant))
			{
				aIPlantEvents[i]->OverrideReanimMatrix(aPlant, gModManager->getIExtraClass(), aMatrix);
			}
		}
		});
	HookBegin((LPVOID)0x465A3E, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ebx;
		Sexy::SexyVector2& aVector = *(Sexy::SexyVector2*)(reg.esp + 0xC);
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1) &&
			(size_t)(aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)) < aINewPlants.size())
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->OverrideShadowScale(aPlant, gModManager->getIExtraClass(), aVector);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (MatchesPlantEvent(aIPlantEvents[i], aPlant))
			{
				aIPlantEvents[i]->OverrideShadowScale(aPlant, gModManager->getIExtraClass(), aVector);
			}
		}
		});
	HookBegin((LPVOID)0x00468011, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ecx;
		PlantWeapon aPlantWeapon = *(PlantWeapon*)(reg.esp + 0xC);
		auto& aINewPlants = gModManager->getINewPlants();
		Sexy::Rect aRect = Sexy::Rect();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1) &&
			(size_t)(aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)) < aINewPlants.size())
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->GetPlantAttackRect(aPlant, gModManager->getIExtraClass(), aPlantWeapon, aRect);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (MatchesPlantEvent(aIPlantEvents[i], aPlant))
			{
				aIPlantEvents[i]->GetPlantAttackRect(aPlant, gModManager->getIExtraClass(), aPlantWeapon, aRect);
			}
		}
		if (aRect.mX != 0 || aRect.mY != 0 || aRect.mWidth != 0 || aRect.mHeight != 0)
		{
			*(Sexy::Rect*)(reg.eax) = aRect;
			reg.eip = 0x0046800C;
			return;
		}
		});
	HookBegin((LPVOID)0x00482369, [](Register& reg) {
		SaveGameContext* theSaveGameContext = (SaveGameContext*)reg.edi;
		DataArray<Plant>* thePlants = (DataArray<Plant>*)reg.ebp;
		SyncBoardObjectTypes(theSaveGameContext, nullptr, *thePlants, &Plant::mSeedType,
			&ModInformation::mNewPlantStartType, &ModInformation::mNewPlantCount, (SEED_ZOMBIE_IMP + 1));
		SyncObjectExtraClassData<Plant>(theSaveGameContext, thePlants,
			gModManager->getPlantExtraClass(), gModManager->getPlantSaves(), ObjectSaveFormat::Original);
		});
}
