#include "PlantHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/IPlantEvent.h"
#include "../ModInterface/IExtraClass.h"
#include "../ModManager/FudimoIExtraClass.h"
#include "../PtrAPI.h"
#include "NewPlantManager.h"
#include "ExtraClassSyncFuncs.h"

void PlantHook::InitHooks()
{
	HookBegin((LPVOID)0x45EB10, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.eax;
		PlantWeapon aPlantWeapon = *(PlantWeapon*)(reg.esp + 0x4);
		auto& aINewPlants = gModManager->getINewPlants();
		int theFlags = 0;
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->GetDamageRangeFlags(aPlant, gModManager->getIExtraClass(), aPlantWeapon, theFlags);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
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
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->Initialize(aPlant, gModManager->getIExtraClass());
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
			{
				aIPlantEvents[i]->Initialize(aPlant, gModManager->getIExtraClass());
			}
		}
		}, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x0046317C, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.edi;
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->UpdateAbilities(aPlant, gModManager->getIExtraClass());
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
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
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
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
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
			{
				if (aIPlantEvents[i]->OnFire(aPlant, gModManager->getIExtraClass(), aTargetZombie, aRow, aPlantWeapon))
				{
					reg.eip = 0x00466EA5;
					return;
				}
			}
		}
		});
	HookBegin((LPVOID)0x00466F1B, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ebp;
		ProjectileType& aProjectileType = *(ProjectileType*)(reg.esp + 0x10);
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			aProjectileType = aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->GetFireProjectileType(aPlant, gModManager->getIExtraClass());
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
			{
				aProjectileType = aIPlantEvents[i]->GetFireProjectileType(aPlant, gModManager->getIExtraClass());
			}
		}
		});
	auto aOverrideColorHook = [](Register& reg) { 
		Reanimation* aReanim = (Reanimation*)reg.ebx;
		Plant* aPlant = *(Plant**)(reg.esp + 0x14);
		ColorOverrider aColorOverride;
		aColorOverride.mColorOverride = aReanim->mColorOverride;
        aColorOverride.mEnableExtraAdditiveDraw = aReanim->mEnableExtraAdditiveDraw;
        aColorOverride.mEnableExtraOverlayDraw = aReanim->mEnableExtraOverlayDraw;
        aColorOverride.mExtraAdditiveColor = aReanim->mExtraAdditiveColor;
        aColorOverride.mExtraOverlayColor = aReanim->mExtraOverlayColor;
        aColorOverride.mFilterEffect = aReanim->mFilterEffect;
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->OverrideColor(aPlant, gModManager->getIExtraClass(), aColorOverride);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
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
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->OverrideReanimMatrix(aPlant, gModManager->getIExtraClass(), aMatrix);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
			{
				aIPlantEvents[i]->OverrideReanimMatrix(aPlant, gModManager->getIExtraClass(), aMatrix);
			}
		}
		});
	HookBegin((LPVOID)0x465A3E, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ebx;
		Sexy::SexyVector2& aVector = *(Sexy::SexyVector2*)(reg.esp + 0xC);
		auto& aINewPlants = gModManager->getINewPlants();
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->OverrideShadowScale(aPlant, gModManager->getIExtraClass(), aVector);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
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
		if (aPlant->mSeedType >= (SEED_ZOMBIE_IMP + 1))
		{
			aINewPlants[aPlant->mSeedType - (SEED_ZOMBIE_IMP + 1)]->GetPlantAttackRect(aPlant, gModManager->getIExtraClass(), aPlantWeapon, aRect);
		}
		auto& aIPlantEvents = gModManager->getIPlantEvents();
		for (size_t i = 0; i < aIPlantEvents.size(); i++)
		{
			if (aIPlantEvents[i]->getPlantType() == (int)aPlant->mSeedType)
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
		LawnApp* theApp = ReadPtr(LawnApp*, 0x6A9EC0);
		SyncNewObjectStartType<Plant>(theSaveGameContext, theApp,
			[](ModInformation& theMod) {
				return theMod.mNewPlantStartType;
			},
			[&](Plant*& thePlant) {
				return theApp->mBoard->IteratePlants(thePlant);
			},
			[](Plant* thePlant) {
				return thePlant->mSeedType;
			},
			SEED_ZOMBIE_IMP + 1,
			[](Plant* thePlant) {
				thePlant->Die();
			},
			[](Plant* thePlant, int theType) {
				thePlant->mSeedType = (SeedType)theType;
			});
		SyncObjectExtraClassData<Plant>(theSaveGameContext, thePlants,
			[](const char* theModId) {
				return gModManager->getIExtraClass()->getModPlantExtraClassSize(theModId);
			},
			[](int theObjectIndex, const char* theModId) {
				return gModManager->getIExtraClass()->getPlantExtraClassPointer(theObjectIndex, theModId);
			},
			[](const char* theModId)->std::vector<IPlantSave*>& {
				return gModManager->getPlantSaves(theModId);
			},
			[](size_t theSize, const char* theModId) {
				gModManager->getIExtraClass()->setModPlantExtraClassSize(theSize, theModId);
			},
			[](int thePlantIndex, const void* theData, size_t theSize, const char* theModId) {
				gModManager->getIExtraClass()->setPlantExtraClassData(thePlantIndex, theData, theSize, theModId);
			});
		});
}
