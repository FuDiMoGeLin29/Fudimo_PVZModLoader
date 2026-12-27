#include "ZombieHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewZombie.h"
#include "../ModInterface/IZombieEvent.h"
#include "ModManager.h"
#include "NewEquipmentManager.h"
#include "FudimoIExtraClass.h"
#include "ExtraClassSyncFuncs.h"
#include "ModDataManager.h"
#include "ModLoot.h"
#include "ModLoaderLogger.h"

static INewZombie* GetNewZombie(Zombie* theZombie)
{
	int aType = theZombie->mZombieType;
	return aType >= NUM_ZOMBIE_TYPES ? gModManager->getNewZombie(aType - NUM_ZOMBIE_TYPES) : nullptr;
}

//只分发版本 2 新增的回调，旧版 Mod 的虚表较短。
template<class Callback>
static void ForEachZombieEvent(Zombie* theZombie, Callback theCallback)
{
	auto* aNewZombie = GetNewZombie(theZombie);
	if (aNewZombie && aNewZombie->GetVTableVersion() >= 2)
	{
		theCallback(aNewZombie);
	}
	for (IZombieEvent* aEvent : gModManager->getIZombieEvents())
	{
		if (aEvent->GetVTableVersion() >= 2 && (aEvent->getZombieType() < 0 || aEvent->getZombieType() == theZombie->mZombieType))
		{
			theCallback(aEvent);
		}
	}
}

void ZombieHook::InitHooks()
{
	HookBegin((LPVOID)0x5317C0, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Zombie* aZombie = (Zombie*)reg.esi;
		unsigned int aFlags = (unsigned int)reg.eax;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			theEvent->TakeDamage(aZombie, gModManager->getIExtraClass(), aStack[1], aFlags);
			});
		reg.eax = (int)aFlags;
		if (aStack[1] <= 0) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x52FB40, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Zombie* aZombie = (Zombie*)aStack[1];
		bool aHandled = false;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			aHandled |= theEvent->EatPlant(aZombie, gModManager->getIExtraClass(), (Plant*)reg.ecx);
			});
		if (aHandled) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x52F250, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.eax;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			theEvent->StartEating(aZombie, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x52F440, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.edi;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			theEvent->StopEating(aZombie, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x52B110, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.eax;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			theEvent->UpdateActions(aZombie, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x530950, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Zombie* aZombie = (Zombie*)reg.eax;
		bool aHandled = false;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			aHandled |= theEvent->ApplyChill(aZombie, gModManager->getIExtraClass(), (bool)(aStack[1] & 255));
			});
		if (aHandled) reg.eip = Asm_Ret(4);
		});
	HookBegin((LPVOID)0x5323C0, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.eax;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			theEvent->HitIceTrap(aZombie, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x5326D0, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.eax;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			theEvent->ApplyButter(aZombie, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x532B40, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.eax;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			theEvent->RemoveColdEffects(aZombie, gModManager->getIExtraClass());
			});
		});
	HookBegin((LPVOID)0x530170, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.eax;
		bool aHandled = false;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			aHandled |= theEvent->DropLoot(aZombie, gModManager->getIExtraClass());
			});
		if (aHandled) reg.eip = Asm_Ret(0);
		});
	// 普通掉落分支，原版已确认允许掉落并写入 mDroppedLoot。
	// edi、eax 是由碰撞框算出的坐标，保留此前的击败记录、关卡奖励和博士固定奖励。
	if (!ModEventManager::gLootModifiers.empty() && HookBegin((LPVOID)0x5302D2, [](Register& reg) {
		if (ModLoot::Drop((Zombie*)reg.ebx, reg.edi, reg.eax)) reg.eip = 0x5302DD;
		}) != ErrorOk)
		ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "无法安装普通掉落修改接口");
	HookBegin((LPVOID)0x5302F0, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.ecx;
		ForEachZombieEvent(aZombie, [&](auto* theEvent) {
			theEvent->DieWithLoot(aZombie, gModManager->getIExtraClass());
			});
		});
	// 仅共用基础动画的僵尸需要设置普通身体图层。保留实际类型及调用参数。
	HookBegin((LPVOID)0x5227E2, [](Register& reg) {
		auto type = ((Zombie*)reg.edi)->mZombieType;
		if (type < NUM_ZOMBIE_TYPES || type >= PVZArray::GetZombieTypeCount() ||
			GetZombieDefinition(type).mReanimationType != REANIM_ZOMBIE) return;
		switch (ModDataManager::GetZombieHelm(type))
		{
		case HELMTYPE_TRAFFIC_CONE: reg.eip = 0x52280B; break;
		case HELMTYPE_PAIL: reg.eip = 0x5228A4; break;
		default: reg.eip = 0x5227E9; break;
		}
		});
	HookBegin((LPVOID)0x524035, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.edi;
		if (aZombie == nullptr)
		{
			return;
		}
		if (aZombie->mBoard != nullptr)
		{
			gModManager->getZombieExtraClass().Clear(aZombie->mBoard->mZombies, aZombie);
		}
		INewZombie* aNewZombie = GetNewZombie(aZombie);
		if (aNewZombie != nullptr)
		{
			aNewZombie->Initialize(aZombie, gModManager->getIExtraClass());
		}
		for (IZombieEvent* aEvent : gModManager->getIZombieEvents())
		{
			int aType = aEvent->getZombieType();
			if (aType < 0 || aType == aZombie->mZombieType)
			{
				aEvent->Initialize(aZombie, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x52AE60, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.eax;
		if (aZombie == nullptr)
		{
			return;
		}
		NewEquipmentManager::Update(aZombie);
		INewZombie* aNewZombie = GetNewZombie(aZombie);
		if (aNewZombie != nullptr)
		{
			aNewZombie->Update(aZombie, gModManager->getIExtraClass());
		}
		for (IZombieEvent* aEvent : gModManager->getIZombieEvents())
		{
			int aType = aEvent->getZombieType();
			if (aType < 0 || aType == aZombie->mZombieType)
			{
				aEvent->Update(aZombie, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x52E300, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.ebx;
		Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.esp + 0xA4);
		if (aZombie == nullptr || aGraphics == nullptr)
		{
			return;
		}
		INewZombie* aNewZombie = GetNewZombie(aZombie);
		if (aNewZombie == nullptr && gModManager->getIZombieEvents().empty())
		{
			return;
		}
		aGraphics->PushState();
		if (aNewZombie != nullptr)
		{
			aNewZombie->Draw(aZombie, gModManager->getIExtraClass(), aGraphics);
		}
		for (IZombieEvent* aEvent : gModManager->getIZombieEvents())
		{
			int aType = aEvent->getZombieType();
			if (aType < 0 || aType == aZombie->mZombieType)
			{
				aEvent->Draw(aZombie, gModManager->getIExtraClass(), aGraphics);
			}
		}
		aGraphics->PopState();
		});
	HookBegin((LPVOID)0x530510, [](Register& reg) {
		Zombie* aZombie = (Zombie*)reg.ecx;
		if (aZombie == nullptr)
		{
			return;
		}
		INewZombie* aNewZombie = GetNewZombie(aZombie);
		if (aNewZombie != nullptr)
		{
			aNewZombie->Die(aZombie, gModManager->getIExtraClass());
		}
		for (IZombieEvent* aEvent : gModManager->getIZombieEvents())
		{
			int aType = aEvent->getZombieType();
			if (aType < 0 || aType == aZombie->mZombieType)
			{
				aEvent->Die(aZombie, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x4819FA, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		SaveGameContext* aSaveGame = (SaveGameContext*)reg.ebx;
		SyncBoardObjectTypes(aSaveGame, aBoard, aBoard->mZombies, &Zombie::mZombieType,
			&ModInformation::mNewZombieStartType, &ModInformation::mNewZombieCount, NUM_ZOMBIE_TYPES);
		SyncObjectExtraClassData<Zombie>(aSaveGame, &aBoard->mZombies,
			gModManager->getZombieExtraClass(), gModManager->getZombieSaves(), ObjectSaveFormat::OBJ1);
		});
}
