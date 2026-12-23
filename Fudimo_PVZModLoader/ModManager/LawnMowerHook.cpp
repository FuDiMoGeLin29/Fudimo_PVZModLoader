#include "LawnMowerHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewLawnMower.h"
#include "../ModInterface/ILawnMowerEvent.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "ExtraClassSyncFuncs.h"

static INewLawnMower* GetNewLawnMower(LawnMower* theLawnMower)
{
	int aType = theLawnMower->mMowerType;
	return aType >= NUM_MOWER_TYPES ? gModManager->getNewLawnMower(aType - NUM_MOWER_TYPES) : nullptr;
}

// 原版初始化会按地形指定小推车类型，完成后再写入注册类型。
void LawnMower::LawnMowerInitialize(int theRow, LawnMowerType theType)
{
	LawnMowerInitialize(theRow);
	mMowerType = theType;
	LawnMowerHook::Initialize(this);
}

void LawnMowerHook::Initialize(LawnMower* aLawnMower)
{
	if (aLawnMower->mBoard != nullptr)
	{
		gModManager->getLawnMowerExtraClass().Clear(aLawnMower->mBoard->mLawnMowers, aLawnMower);
	}
	INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
	if (aNewLawnMower != nullptr)
	{
		aNewLawnMower->Initialize(aLawnMower, gModManager->getIExtraClass());
	}
	for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
	{
		int aType = aEvent->getLawnMowerType();
		if (aType < 0 || aType == aLawnMower->mMowerType)
		{
			aEvent->Initialize(aLawnMower, gModManager->getIExtraClass());
		}
	}
}

void LawnMowerHook::InitHooks()
{
	//初始小推车和备用小推车。0x40BD18 是多条跳转的目标，不能跨过它。
	auto aInitialize = [](Register& reg) {
		Initialize((LawnMower*)reg.esi);
		};
	HookBegin((LPVOID)0x40BD0F, aInitialize, OriginalCodeLocation_Front);
	HookBegin((LPVOID)0x458D85, aInitialize);
	HookBegin((LPVOID)0x4586E0, [](Register& reg) {
		LawnMower* aLawnMower = *(LawnMower**)(reg.esp + 4);
		if (aLawnMower == nullptr)
		{
			return;
		}
		INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
		if (aNewLawnMower != nullptr)
		{
			aNewLawnMower->Update(aLawnMower, gModManager->getIExtraClass());
		}
		for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
		{
			int aType = aEvent->getLawnMowerType();
			if (aType < 0 || aType == aLawnMower->mMowerType)
			{
				aEvent->Update(aLawnMower, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x458A95, [](Register& reg) {
		LawnMower* aLawnMower = (LawnMower*)reg.edx;
		Sexy::Graphics* aGraphics = (Sexy::Graphics*)reg.ecx;
		if (aLawnMower == nullptr || aGraphics == nullptr || !aLawnMower->mVisible)
		{
			return;
		}
		INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
		if (aNewLawnMower == nullptr && gModManager->getILawnMowerEvents().empty())
		{
			return;
		}
		aGraphics->PushState();
		if (aNewLawnMower != nullptr)
		{
			aNewLawnMower->Draw(aLawnMower, gModManager->getIExtraClass(), aGraphics);
		}
		for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
		{
			int aType = aEvent->getLawnMowerType();
			if (aType < 0 || aType == aLawnMower->mMowerType)
			{
				aEvent->Draw(aLawnMower, gModManager->getIExtraClass(), aGraphics);
			}
		}
		aGraphics->PopState();
		});
	HookBegin((LPVOID)0x458DA0, [](Register& reg) {
		LawnMower* aLawnMower = (LawnMower*)reg.esi;
		if (aLawnMower == nullptr || aLawnMower->mMowerState == MOWER_TRIGGERED)
		{
			return;
		}
		INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
		if (aNewLawnMower != nullptr)
		{
			aNewLawnMower->StartMower(aLawnMower, gModManager->getIExtraClass());
		}
		for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
		{
			int aType = aEvent->getLawnMowerType();
			if (aType < 0 || aType == aLawnMower->mMowerType)
			{
				aEvent->StartMower(aLawnMower, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x458D10, [](Register& reg) {
		LawnMower* aLawnMower = (LawnMower*)reg.eax;
		if (aLawnMower == nullptr)
		{
			return;
		}
		INewLawnMower* aNewLawnMower = GetNewLawnMower(aLawnMower);
		if (aNewLawnMower != nullptr)
		{
			aNewLawnMower->Die(aLawnMower, gModManager->getIExtraClass());
		}
		for (ILawnMowerEvent* aEvent : gModManager->getILawnMowerEvents())
		{
			int aType = aEvent->getLawnMowerType();
			if (aType < 0 || aType == aLawnMower->mMowerType)
			{
				aEvent->Die(aLawnMower, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x481A3E, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		SaveGameContext* aSaveGame = (SaveGameContext*)reg.ebx;
		SyncBoardObjectTypes(aSaveGame, aBoard, aBoard->mLawnMowers, &LawnMower::mMowerType,
			&ModInformation::mNewLawnMowerStartType, &ModInformation::mNewLawnMowerCount, NUM_MOWER_TYPES);
		SyncObjectExtraClassData<LawnMower>(aSaveGame, &aBoard->mLawnMowers,
			gModManager->getLawnMowerExtraClass(), gModManager->getLawnMowerSaves(), ObjectSaveFormat::OBJ1);
		});
}
