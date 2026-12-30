#include "EventStages.h"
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

// Fire 的通用分支。AddProjectile 后原版把行号所在的栈槽复用为子弹指针。
static void DispatchFire(Register& reg, PlantEventStage theStage, Projectile* theProjectile = nullptr)
{
	auto aPlant = (Plant*)reg.ebp;
	PlantEventContext aFire{ theStage };
	aFire.mTargetZombie = *(Zombie**)(reg.esp + 0x34);
	aFire.mRow = theStage == PlantEventStage::FireAfterDamageFlags ? reg.ebx : *(int*)(reg.esp + 0x38);
	aFire.mWeapon = *(PlantWeapon*)(reg.esp + 0x3C);
	aFire.mProjectileType = *(ProjectileType*)(reg.esp + 0x10);
	if (theStage >= PlantEventStage::FireAfterOrigin)
	{
		aFire.mX = reg.edi;
		aFire.mY = reg.esi;
	}
	aFire.mProjectile = theProjectile;
	if (EventStages::Dispatch(aPlant, aFire))
		reg.eip = 0x46754C; // 共用原版恢复寄存器及栈帧的出口
}

void PlantHook::InitHooks()
{
	HookBegin((LPVOID)0x45DB60, [](Register& reg) {
		auto aPlant = *(Plant**)(reg.esp + 4);
		if (aPlant && aPlant->mBoard != nullptr)
		{
			gModManager->getPlantExtraClass().Clear(aPlant->mBoard->mPlants, aPlant);
		}
		auto aStack = (int*)reg.esp;
		if (EventStages::Dispatch((Plant*)aStack[1], { .mStage = PlantEventStage::InitializeBegin,
			.mX = reg.ecx, .mY = reg.eax, .mSeedType = (SeedType)aStack[2], .mImitaterType = (SeedType)aStack[3] }))
			reg.eip = Asm_Ret(12);
		});
	static auto CheckInitialize = [](Register& reg, PlantEventStage theStage) {
		auto aPlant = (Plant*)reg.ebx;
		if (EventStages::Dispatch(aPlant, { .mStage = theStage,
			.mX = aPlant->mPlantCol, .mY = aPlant->mRow, .mSeedType = aPlant->mSeedType, .mImitaterType = aPlant->mImitaterType }))
		{
			reg.eip = 0x45E7AA;
		}
	};
	HookBegin((LPVOID)0x45DD01, [](Register& reg) { CheckInitialize(reg, PlantEventStage::InitializeAfterPlacement); });
	HookBegin((LPVOID)0x45DE49, [](Register& reg) { CheckInitialize(reg, PlantEventStage::InitializeAfterAnimation); });
	HookBegin((LPVOID)0x467F90, [](Register& reg) {
		Sexy::Rect aRect(0, 0, 0, 0);
		if (EventStages::Dispatch((Plant*)reg.ecx, { .mStage = PlantEventStage::AttackRectBegin,
			.mWeapon = *(PlantWeapon*)(reg.esp + 4), .mAttackRect = &aRect }))
		{
			*(Sexy::Rect*)reg.eax = aRect;
			reg.eip = Asm_Ret(4);
		}
		});
	HookBegin((LPVOID)0x466E00, [](Register& reg) {
		auto aStack = (int*)reg.esp;
		if (EventStages::Dispatch((Plant*)aStack[1], { .mStage = PlantEventStage::FireBegin,
			.mTargetZombie = (Zombie*)aStack[2], .mRow = aStack[3], .mWeapon = (PlantWeapon)aStack[4] }))
			reg.eip = Asm_Ret(16);
		});
	HookBegin((LPVOID)0x467007, [](Register& reg) {
		DispatchFire(reg, PlantEventStage::FireAfterSound);
		});
	HookBegin((LPVOID)0x467209, [](Register& reg) {
		DispatchFire(reg, PlantEventStage::FireAfterOrigin);
		});
	HookBegin((LPVOID)0x46729A, [](Register& reg) {
		DispatchFire(reg, PlantEventStage::FireBeforeProjectile);
		});
	HookBegin((LPVOID)0x4672B5, [](Register& reg) {
		if (!reg.eax) reg.eip = 0x46754C;
		else DispatchFire(reg, PlantEventStage::FireAfterProjectile, (Projectile*)reg.eax);
		});
	HookBegin((LPVOID)0x4672CA, [](Register& reg) {
		DispatchFire(reg, PlantEventStage::FireAfterDamageFlags, (Projectile*)reg.ecx);
		});
	HookBegin((LPVOID)0x463150, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.eax, { PlantEventStage::AbilitiesBegin }))
			reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x463ED0, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.ebx, { PlantEventStage::UpdateAfterAbilities }))
			reg.eip = 0x463EE8;
		});
	HookBegin((LPVOID)0x463ED7, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.ebx, { PlantEventStage::UpdateAfterAnimation }))
			reg.eip = 0x463EE8;
		});
	HookBegin((LPVOID)0x465CB8, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.ebx, { PlantEventStage::DrawAfterShadow, (Sexy::Graphics*)reg.edi }))
			reg.eip = 0x465BB8;
		});
	HookBegin((LPVOID)0x467A0A, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.ebp, { PlantEventStage::DieAfterEffects }))
			reg.eip = 0x467AF2;
		});
	HookBegin((LPVOID)0x462C94, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.ebp, { PlantEventStage::SquishAfterEffects }))
			reg.eip = 0x462C03;
		});
	HookBegin((LPVOID)0x4666E2, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.ebx, { PlantEventStage::SpecialAfterDamageRange }))
			reg.eip = 0x466701;
		});
	HookBegin((LPVOID)0x45E8C5, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.esi, { .mStage = PlantEventStage::SetSleepingAfterChecks, .mSleeping = (reg.ebx & 255) != 0 }))
			reg.eip = 0x45EAFE;
		});
	HookBegin((LPVOID)0x45FA9B, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.edi, { PlantEventStage::ProductionAfterReset }))
			reg.eip = 0x45FB64;
		});
	HookBegin((LPVOID)0x45FAA7, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.edi, { PlantEventStage::ProductionAfterSound }))
			reg.eip = 0x45FB64;
		});
	HookBegin((LPVOID)0x464A8F, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.edi, { PlantEventStage::ShootingAfterCountdown }))
			reg.eip = 0x464D9F;
		});
	// 香蒲倒计时到 19 时会另找一次目标。
	HookBegin((LPVOID)0x464A76, [](Register& reg) {
		auto aPlant = (Plant*)reg.edi;
		if (EventStages::Dispatch(aPlant, { .mStage = PlantEventStage::ShootingAfterTarget,
			.mTargetZombie = (Zombie*)reg.eax, .mRow = aPlant->mRow, .mWeapon = WEAPON_PRIMARY }))
			reg.eip = 0x464D9F;
	}, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x464C28, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.edi, { .mStage = PlantEventStage::ShootingAfterTarget, .mTargetZombie = (Zombie*)reg.eax, .mRow = ((Plant*)reg.edi)->mRow, .mWeapon = (PlantWeapon)reg.esi }))
			reg.eip = 0x464D9F;
		});
	HookBegin((LPVOID)0x463E40, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.eax, { PlantEventStage::UpdateBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Plant* aPlant = (Plant*)reg.eax;
		NewEquipmentManager::Update(aPlant);
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->Update(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x465A90, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)((int*)reg.esp)[1], { PlantEventStage::DrawBegin, ((Sexy::Graphics**)reg.esp)[2] }))
		{
			reg.eip = Asm_Ret(8);
			return;
		}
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
		if (EventStages::Dispatch((Plant*)((int*)reg.esp)[1], { PlantEventStage::DieBegin }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)aStack[1];
		if (aPlant->mDead) return;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->Die(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x462B80, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)((int*)reg.esp)[1], { PlantEventStage::SquishBegin }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)aStack[1];
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->Squish(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x4666A0, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)((int*)reg.esp)[1], { PlantEventStage::SpecialBegin }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)aStack[1];
		bool aHandled = false;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			aHandled |= theEvent->DoSpecial(aPlant, gModManager->getIExtraClass());
			});
		if (aHandled) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x45E860, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.eax, { .mStage = PlantEventStage::SetSleepingBegin, .mSleeping = (((int*)reg.esp)[1] & 255) != 0 }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
		int* aStack = (int*)reg.esp;
		Plant* aPlant = (Plant*)reg.eax;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->SetSleeping(aPlant, gModManager->getIExtraClass(), (bool)(aStack[1] & 255));
			});
		});
	HookBegin((LPVOID)0x45F9A0, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.edi, { PlantEventStage::ProductionBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Plant* aPlant = (Plant*)reg.edi;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->UpdateProductionPlant(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x464820, [](Register& reg) {
		if (EventStages::Dispatch((Plant*)reg.eax, { PlantEventStage::ShootingBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Plant* aPlant = (Plant*)reg.eax;
		ForEachPlantEvent(aPlant, [&](auto* theEvent) {
			theEvent->UpdateShooting(aPlant, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x45EB10, [](Register& reg) {
		int aResult = 0;
		if (EventStages::Dispatch((Plant*)reg.eax, { .mStage = PlantEventStage::DamageRangeBegin,
			.mWeapon = *(PlantWeapon*)(reg.esp + 4), .mDamageFlags = &aResult }))
		{
			reg.eax = aResult;
			reg.eip = Asm_Ret(4);
			return;
		}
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
		int aModified = theFlags;
		if (EventStages::Dispatch(aPlant, { .mStage = PlantEventStage::DamageRangeAfterModifiers,
			.mWeapon = aPlantWeapon, .mDamageFlags = &aModified }))
			reg.eax = aModified;
		else if (theFlags != 0)
			reg.eax = theFlags;
		else return;
		reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x0045E75F, [](Register& reg) {
		CheckInitialize(reg, PlantEventStage::InitializeAfterType);
		if (reg.eip == 0x45E7AA) return;
		Plant* aPlant = (Plant*)reg.ebx;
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
		if (EventStages::Dispatch((Plant*)reg.edi, { PlantEventStage::AbilitiesAfterChecks }))
		{
			reg.eip = 0x463410;
			return;
		}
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
		DispatchFire(reg, PlantEventStage::FireAfterType);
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
	HookBegin((LPVOID)0x00468011, [](Register& reg) {
		Plant* aPlant = (Plant*)reg.ecx;
		PlantWeapon aPlantWeapon = *(PlantWeapon*)(reg.esp + 0xC);
		auto& aINewPlants = gModManager->getINewPlants();
		auto takeRect = [&](PlantEventStage theStage, Sexy::Rect aRect) {
			if (!EventStages::Dispatch(aPlant, { .mStage = theStage, .mWeapon = aPlantWeapon, .mAttackRect = &aRect }))
				return false;
			*(Sexy::Rect*)reg.eax = aRect;
			reg.eip = 0x46800C;
			return true;
		};
		Sexy::Rect aRect(0, 0, 0, 0);
		if (takeRect(PlantEventStage::AttackRectAfterChecks, aRect)) return;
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
		if (takeRect(PlantEventStage::AttackRectAfterModifiers, aRect)) return;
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
