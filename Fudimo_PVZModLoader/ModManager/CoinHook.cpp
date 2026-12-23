#include "CoinHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewCoin.h"
#include "../ModInterface/ICoinEvent.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "ExtraClassSyncFuncs.h"

static INewCoin* GetNewCoin(Coin* theCoin)
{
	int aType = theCoin->mType;
	return aType >= (COIN_PRESENT_SURVIVAL_MODE + 1) ? gModManager->getNewCoin(aType - (COIN_PRESENT_SURVIVAL_MODE + 1)) : nullptr;
}

void CoinHook::InitHooks()
{
	HookBegin((LPVOID)0x43093C, [](Register& reg) {
		Coin* aCoin = (Coin*)reg.ebp;
		if (aCoin == nullptr)
		{
			return;
		}
		if (aCoin->mBoard != nullptr)
		{
			gModManager->getCoinExtraClass().Clear(ExtraClassManager::GetObjectIndex(aCoin->mBoard->mCoins, aCoin));
		}
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (aNewCoin != nullptr)
		{
			aNewCoin->Initialize(aCoin, gModManager->getIExtraClass());
		}
		for (ICoinEvent* aEvent : gModManager->getICoinEvents())
		{
			int aType = aEvent->getCoinType();
			if (aType < 0 || aType == aCoin->mType)
			{
				aEvent->Initialize(aCoin, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x431500, [](Register& reg) {
		Coin* aCoin = (Coin*)reg.eax;
		if (aCoin == nullptr)
		{
			return;
		}
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (aNewCoin != nullptr)
		{
			aNewCoin->Update(aCoin, gModManager->getIExtraClass());
		}
		for (ICoinEvent* aEvent : gModManager->getICoinEvents())
		{
			int aType = aEvent->getCoinType();
			if (aType < 0 || aType == aCoin->mType)
			{
				aEvent->Update(aCoin, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x431836, [](Register& reg) {
		Coin* aCoin = (Coin*)reg.ebp;
		Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.esp + 0xAC);
		if (aCoin == nullptr || aGraphics == nullptr)
		{
			return;
		}
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (aNewCoin == nullptr && gModManager->getICoinEvents().empty())
		{
			return;
		}
		aGraphics->PushState();
		if (aNewCoin != nullptr)
		{
			aNewCoin->Draw(aCoin, gModManager->getIExtraClass(), aGraphics);
		}
		for (ICoinEvent* aEvent : gModManager->getICoinEvents())
		{
			int aType = aEvent->getCoinType();
			if (aType < 0 || aType == aCoin->mType)
			{
				aEvent->Draw(aCoin, gModManager->getIExtraClass(), aGraphics);
			}
		}
		aGraphics->PopState();
		//自定义掉落物由 Mod 绘制，直接进入原函数的清理段。
		if (aNewCoin != nullptr)
		{
			reg.eip = 0x431F0F;
		}
		});
	HookBegin((LPVOID)0x43207E, [](Register& reg) {
		Coin* aCoin = (Coin*)reg.ecx;
		if (aCoin == nullptr || aCoin->mDead || aCoin->mIsBeingCollected)
		{
			return;
		}
		if (GetNewCoin(aCoin) != nullptr)
		{
			aCoin->mIsBeingCollected = true;
		}
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (aNewCoin != nullptr)
		{
			aNewCoin->Collect(aCoin, gModManager->getIExtraClass());
		}
		for (ICoinEvent* aEvent : gModManager->getICoinEvents())
		{
			int aType = aEvent->getCoinType();
			if (aType < 0 || aType == aCoin->mType)
			{
				aEvent->Collect(aCoin, gModManager->getIExtraClass());
			}
		}
		if (aNewCoin != nullptr && !aCoin->mDead)
		{
			aCoin->Die();
		}
		});
	HookBegin((LPVOID)0x432DD0, [](Register& reg) {
		Coin* aCoin = (Coin*)reg.esi;
		if (aCoin == nullptr)
		{
			return;
		}
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (aNewCoin != nullptr)
		{
			aNewCoin->Die(aCoin, gModManager->getIExtraClass());
		}
		for (ICoinEvent* aEvent : gModManager->getICoinEvents())
		{
			int aType = aEvent->getCoinType();
			if (aType < 0 || aType == aCoin->mType)
			{
				aEvent->Die(aCoin, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x481A2D, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		SaveGameContext* aSaveGame = (SaveGameContext*)reg.ebx;
		SyncBoardObjectTypes(aSaveGame, aBoard, aBoard->mCoins, &Coin::mType,
			&ModInformation::mNewCoinStartType, &ModInformation::mNewCoinCount, (COIN_PRESENT_SURVIVAL_MODE + 1));
		SyncObjectExtraClassData<Coin>(aSaveGame, &aBoard->mCoins,
			gModManager->getCoinExtraClass(), gModManager->getCoinSaves(), ObjectSaveFormat::OBJ1);
		});
}
