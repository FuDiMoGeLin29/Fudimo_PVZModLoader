#include "EventStages.h"
#include "CoinHook.h"
#include "NewMotionManager.h"
#include "MiniGameManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewCoin.h"
#include "../ModInterface/ICoinEvent.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "ExtraClassSyncFuncs.h"
#include "ObjectAnimation.h"
#include "../PVZ/TodLib/Attachment.h"

static INewCoin* GetNewCoin(Coin* theCoin)
{
	int aType = theCoin->mType;
	return aType >= (COIN_PRESENT_SURVIVAL_MODE + 1) ? gModManager->getNewCoin(aType - (COIN_PRESENT_SURVIVAL_MODE + 1)) : nullptr;
}

static void NotifyCollect(Coin* theCoin, INewCoin* theNewCoin)
{
	auto aExtra = gModManager->getIExtraClass();
	if (theNewCoin) theNewCoin->Collect(theCoin, aExtra);
	for (ICoinEvent* aEvent : gModManager->getICoinEvents())
	{
		int aType = aEvent->getCoinType();
		if (aType < 0 || aType == theCoin->mType)
		{
			aEvent->Collect(theCoin, aExtra);
		}
	}
}

void CoinHook::InitHooks()
{
	HookBegin((LPVOID)0x42FF60, [](Register& reg) {
		auto aCoin = *(Coin**)(reg.esp + 4);
		if (aCoin && aCoin->mBoard != nullptr)
		{
			gModManager->getCoinExtraClass().Clear(aCoin->mBoard->mCoins, aCoin);
		}
		auto aStack = (int*)reg.esp;
		if (EventStages::Dispatch((Coin*)aStack[1], { .mStage = CoinEventStage::InitializeBegin,
			.mCoinType = (CoinType)reg.eax, .mMotion = (CoinMotion)reg.ecx, .mX = aStack[2], .mY = aStack[3] }))
			reg.eip = Asm_Ret(12);
		});
	HookBegin((LPVOID)0x42FFDA, [](Register& reg) {
		if (EventStages::CoinInitialization((Coin*)reg.ebp, CoinEventStage::InitializeAfterPlacement)) reg.eip = 0x43093C;
		});
	HookBegin((LPVOID)0x4308F2, [](Register& reg) {
		if (EventStages::CoinInitialization((Coin*)reg.ebp, CoinEventStage::InitializeAfterMotion)) reg.eip = 0x43093C;
		});
	HookBegin((LPVOID)0x430921, [](Register& reg) {
		if (EventStages::CoinInitialization((Coin*)reg.ebp, CoinEventStage::InitializeBeforeArrow)) reg.eip = 0x43093C;
		});
	HookBegin((LPVOID)0x4315A0, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.ebx, { CoinEventStage::UpdateAfterMotion }))
			reg.eip = 0x4316DD;
		});
	HookBegin((LPVOID)0x431810, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)((int*)reg.esp)[1], { CoinEventStage::DrawBegin, ((Sexy::Graphics**)reg.esp)[2] }))
			reg.eip = Asm_Ret(8);
		});
	HookBegin((LPVOID)0x432060, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.ecx, { CoinEventStage::CollectBegin }))
			reg.eip = Asm_Ret(0);
		});
	HookBegin((LPVOID)0x430F5D, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.esi, { .mStage = CoinEventStage::UpdateCollectedAfterTarget, .mTargetX = (float)*(int*)(reg.esp + 0xC),
			.mTargetY = (float)*(int*)(reg.esp + 0x10) }))
			reg.eip = 0x43145E;
		});
	HookBegin((LPVOID)0x4313F6, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.esi, { CoinEventStage::UpdateCollectedBeforeScore }))
			reg.eip = 0x43145E;
		});
	HookBegin((LPVOID)0x4309D8, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.esi, { CoinEventStage::ScoreAfterDie }))
			reg.eip = 0x430AB3;
		});
	HookBegin((LPVOID)0x432E09, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.esi, { CoinEventStage::DieBeforeAttachment }))
			reg.eip = 0x432E19;
		});
	HookBegin((LPVOID)0x43093C, [](Register& reg) {
		if (EventStages::ConsumeInitializationExit((Coin*)reg.ebp)) return;
		Coin* aCoin = (Coin*)reg.ebp;
		if (aCoin == nullptr)
		{
			return;
		}
		if (aCoin->mType == COIN_TROPHY || aCoin->mType == COIN_AWARD_MONEY_BAG)
			MiniGameManager::PlaceLevelAward(aCoin);
		NewMotionManager::Initialize(aCoin);
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (aNewCoin != nullptr)
		{
			if (aNewCoin->GetVTableVersion() >= 3)
			{
				const auto& aDef = GetCoinDefinition(aCoin->mType);
				if (aDef.mWidth > 0) aCoin->mWidth = aDef.mWidth;
				if (aDef.mHeight > 0) aCoin->mHeight = aDef.mHeight;
				if (aDef.mRenderOrder >= 0) aCoin->mRenderOrder = aDef.mRenderOrder;
				if (aDef.mScale > 0) aCoin->mScale = aDef.mScale;
				if (aDef.mReanimationType != REANIM_NONE && aCoin->mApp && aCoin->mApp->mEffectSystem &&
					aCoin->mApp->mEffectSystem->mAttachmentHolder &&
					aCoin->mApp->mEffectSystem->mAttachmentHolder->mAttachments.CanAlloc())
				{
					float x = aCoin->mWidth * 0.5f, y = aCoin->mHeight * 0.5f;
					auto aAnim = ObjectAnimation::Create(aCoin->mApp, aDef.mReanimationType,
						aCoin->mPosX + x, aCoin->mPosY + y, aCoin->mRenderOrder);
					if (aAnim)
					{
						ObjectAnimation::Play(aAnim, aDef.mAnimTrack, aDef.mAnimRate);
						if (!AttachReanim(aCoin->mAttachmentID, aAnim, x, y)) aAnim->ReanimationDie();
					}
				}
			}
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
	// 植物抛出时原版会把非阳光物品的倍率重置为 1。
	HookBegin((LPVOID)0x430DF1, [](Register& reg) {
		auto aCoin = (Coin*)reg.ebp;
		auto aNew = GetNewCoin(aCoin);
		if (!aNew || aNew->GetVTableVersion() < 3) return;
		float aScale = GetCoinDefinition(aCoin->mType).mScale;
		aCoin->mScale = (std::min)(aCoin->mScale + 0.02f, aScale);
		reg.eip = 0x430E34;
		});
	HookBegin((LPVOID)0x433050, [](Register& reg) {
		auto aNew = GetNewCoin((Coin*)reg.ecx);
		if (!aNew || aNew->GetVTableVersion() < 3) return;
		int aTime = GetCoinDefinition(((Coin*)reg.ecx)->mType).mDisappearTime;
		if (aTime < 0) return;
		reg.eax = aTime == 0 ? INT_MAX : aTime;
		reg.eip = Asm_Ret();
		});
	HookBegin((LPVOID)0x431500, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.eax, { CoinEventStage::UpdateBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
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
		// 有附件时保留原版的绘制和 Graphics 清理流程。
		if (aNewCoin && aCoin->mAttachmentID == ATTACHMENTID_NULL)
		{
			reg.eip = 0x431F0F;
		}
		});
	HookBegin((LPVOID)0x4319DC, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.ebp, { CoinEventStage::DrawAfterAttachment, *(Sexy::Graphics**)(reg.esp + 0xAC) }))
		{
			reg.eip = 0x431F0F;
			return;
		}
		if (GetNewCoin((Coin*)reg.ebp)) reg.eip = 0x431F0F;
		});
	// 原版在此已保存寄存器，但尚未记录拾取起点。重复拾取不能重置飞行。
	HookBegin((LPVOID)0x432084, [](Register& reg) {
		Coin* aCoin = (Coin*)reg.ebp;
		if (aCoin->mDead) return;
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (aCoin->mIsBeingCollected)
		{
			if (aNewCoin) reg.eip = 0x432986;
			return;
		}
		if (EventStages::Dispatch(aCoin, { CoinEventStage::CollectAfterChecks }))
		{
			reg.eip = 0x432986;
			return;
		}
		if (aNewCoin && aNewCoin->GetVTableVersion() >= 3) return;

		// 旧版 Mod 在 Collect 中直接发奖，不访问新增的虚函数。
		if (aNewCoin) aCoin->mIsBeingCollected = true;
		NotifyCollect(aCoin, aNewCoin);
		if (aNewCoin && !aCoin->mDead) aCoin->Die();
		});
	// 大地图已换算屏幕坐标，原版已写入 mCollectX/Y 和 mIsBeingCollected。
	HookBegin((LPVOID)0x4320A6, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.ebp, { CoinEventStage::CollectAfterMark }))
		{
			reg.eip = 0x432986;
			return;
		}
		Coin* aCoin = (Coin*)reg.ebp;
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (!aNewCoin || aNewCoin->GetVTableVersion() < 3) return;
		aCoin->mFadeCount = 0;
		aCoin->mDisappearCounter = 0;
		aCoin->mCollectionDistance = 0;
		NotifyCollect(aCoin, aNewCoin);
		reg.eip = 0x432986;
		});
	// 从原版 UpdateCollected 入口接管，保留 Update 的场景检查和附件更新。
	HookBegin((LPVOID)0x430E40, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.ecx, { CoinEventStage::UpdateCollectedBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Coin* aCoin = (Coin*)reg.ecx;
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (!aNewCoin || aNewCoin->GetVTableVersion() < 3) return;
		reg.eip = Asm_Ret();
		if (aCoin->mDead || !aCoin->mIsBeingCollected) return;

		IExtraClass* aExtra = gModManager->getIExtraClass();
		float aX = aCoin->mCollectX, aY = aCoin->mCollectY;
		aCoin->mDisappearCounter++;
		aNewCoin->GetCollectTarget(aCoin, aExtra, aX, aY);
		if (aCoin->mDead || !aCoin->mIsBeingCollected) return;
		if (EventStages::Dispatch(aCoin, { .mStage = CoinEventStage::UpdateCollectedAfterTarget,
			.mTargetX = aX, .mTargetY = aY })) return;
		if (aNewCoin->UpdateCollected(aCoin, aExtra, aX, aY) && !aCoin->mDead && aCoin->mIsBeingCollected &&
			!EventStages::Dispatch(aCoin, { CoinEventStage::UpdateCollectedBeforeScore }))
		{
			aCoin->ScoreCoin();
		}
		});
	// 过关时 Board 也会直接调用 ScoreCoin，统一在这里结算。
	HookBegin((LPVOID)0x4309D0, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.eax, { CoinEventStage::ScoreBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
		Coin* aCoin = (Coin*)reg.eax;
		INewCoin* aNewCoin = GetNewCoin(aCoin);
		if (!aNewCoin || aNewCoin->GetVTableVersion() < 3) return;
		reg.eip = Asm_Ret();
		if (aCoin->mDead || !aCoin->mIsBeingCollected) return;
		aCoin->mIsBeingCollected = false;
		aCoin->Die();
		if (!EventStages::Dispatch(aCoin, { CoinEventStage::ScoreAfterDie }))
			aNewCoin->ScoreCoin(aCoin, gModManager->getIExtraClass());
		});
	HookBegin((LPVOID)0x432DD0, [](Register& reg) {
		if (EventStages::Dispatch((Coin*)reg.esi, { CoinEventStage::DieBegin }))
		{
			reg.eip = Asm_Ret(0);
			return;
		}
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
