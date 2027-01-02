#include "EventStages.h"
#include "SeedCardHook.h"
#include "SeedBankPages.h"
#include "../HookAsm/HookAsm.h"
#include "ModManager.h"
#include "ModEventManager.h"
#include "MiniGameManager.h"
#include "NewTerrainManager.h"
#include "../ModInterface/INewSpecialSeedCard.h"
#include "../PVZ/PVZ.h"
#include "../PVZ/Lawn/CursorObject.h"
#include <algorithm>
#include <new>

using namespace HookAsm;

namespace SeedCards
{
	using ModEventManager::gSeedPacketEvents;

	// 同一张卡的回调可以调用对应的原版函数。例如 Draw 里先画原卡面，再加角标。
	// 每个事件使用独立的 lambda 类型。只跳过当前调用链里已在处理的卡，不影响其他卡或事件。
	template<typename Key, typename Func>
	static bool Handle(Key theKey, Func theFunc)
	{
		struct Frame { Key mKey; Frame* mPrevious; };
		static thread_local Frame* aCurrent = nullptr;
		for (auto p = aCurrent; p; p = p->mPrevious)
			if (p->mKey == theKey) return false;

		Frame aFrame{ theKey, aCurrent };
		aCurrent = &aFrame;
		struct Pop { ~Pop() { aCurrent = aCurrent->mPrevious; } } aPop;
		return ModEventManager::Consumed(gSeedPacketEvents, theFunc);
	}

	template<typename Key, typename Func>
	static void Notify(Key theKey, Func theFunc)
	{
		Handle(theKey, [&](ISeedPacketEvent* e) {
			theFunc(e);
			return false;
			});
	}

	struct Card
	{
		INewSpecialSeedCard* mCard;
		ModInformation* mMod;

		NewSpecialSeedCardDefinition Definition() const
		{
			ModResourceFiles::Scope aScope(*mMod);
			return mCard->GetCardDef();
		}
	};

	static int gFirstCard;
	static std::vector<Card> gCards;

	static SeedType ActualType(SeedType theType, SeedType theImitater)
	{
		return theType == SEED_IMITATER && theImitater != SEED_NONE ? theImitater : theType;
	}

	static const Card* Find(SeedType theType)
	{
		unsigned int i = (unsigned int)theType - gFirstCard;
		return i < gCards.size() && gCards[i].mCard ? &gCards[i] : nullptr;
	}

	// 1051 内联了两次 GetRefreshTime。特殊卡紧跟在植物表之后，不能用它的编号读植物表。
	static bool RefreshTime(SeedType theType, SeedType theImitater, int& theTime)
	{
		theTime = 0;
		if (EventStages::Dispatch((SeedPacket*)nullptr, { .mStage = SeedPacketEventStage::RefreshBegin,
			.mSeedType = theType, .mImitaterType = theImitater, .mValue = &theTime }))
		{
			theTime = std::clamp(theTime, 0, INT_MAX - 1);
			return true;
		}
		if (theType >= SEED_ZOMBIE_NORMAL && theType <= SEED_ZOMBIE_IMP) return false;
		SeedType aType = ActualType(theType, theImitater);
		if (auto aCard = Find(aType))
			theTime = aCard->Definition().mRefreshTime;
		else if (aType < 0 || aType >= gFirstCard)
			theTime = 0;
		else if (gSeedPacketEvents.empty() && !ModEventManager::Listening(ModEventKind::SeedPacket))
			return false;
		else
			theTime = gPlantDefs[aType].mRefreshTime;
		if (!EventStages::Dispatch((SeedPacket*)nullptr, { .mStage = SeedPacketEventStage::RefreshAfterBase,
			.mSeedType = theType, .mImitaterType = theImitater, .mValue = &theTime }))
			Notify(aType, [&](ISeedPacketEvent* e) { e->GetRefreshTime(theType, theImitater, theTime); });
		theTime = std::clamp(theTime, 0, INT_MAX - 1);
		return true;
	}

	static void ReturnText(Register& reg, void* theResult, const char* theString)
	{
		// 这里是返回值的未构造空间，按原版约定构造并把地址放回 EAX。
		reg.eax = (int)new (theResult) std_string_PVZ(theString ? theString : "");
		reg.eip = Asm_Ret();
	}

	static int UseCard(const Card& theCard, Board* theBoard, SeedType theType, int theGridX, int theGridY)
	{
		constexpr int aCancel = 0x410EF3;
		constexpr int aDone = 0x410F52;
		auto aCursor = theBoard->mCursorObject;
		auto aBank = theBoard->mSeedBank;
		if (!aCursor) return aDone;
		if (aCursor->mCursorType != CURSOR_TYPE_PLANT_FROM_BANK) return aCancel;
		int i = aCursor->mSeedBankIndex;
		// 0x410EF3 会按原下标把卡槽重新激活。卡槽已被移除或替换时只能清理光标。
		auto aSlot = SeedBankPages::Packet(aBank, i);
		if (!aSlot || i >= aBank->mNumPackets || ActualType(aSlot->mPacketType, aSlot->mImitaterType) != theType)
		{
			theBoard->ClearCursor();
			return aDone;
		}
		auto& aPacket = *aSlot;
		auto aReason = MiniGameManager::GetPlantingReason(theBoard, theGridX, theGridY, theType);
		if (aReason != PLANTING_OK)
		{
			NewTerrainManager::Reject(aReason, theBoard, theGridX, theGridY, theType);
			return aCancel;
		}

		int aCost = 0;
		if (!theBoard->HasConveyorBeltSeedBank())
		{
			aCost = theBoard->GetCurrentPlantCost(aPacket.mPacketType, aPacket.mImitaterType);
			if (!theBoard->TakeSunMoney(aCost)) return aDone;
		}

		{
			ModResourceFiles::Scope aScope(*theCard.mMod);
			if (!theCard.mCard->OnPlanting(theBoard, theGridX, theGridY))
			{
				// 只回滚本次扣费。AddSunMoney 会再次触发阳光事件，也会截断原有余额。
				theBoard->mSunMoney = (int)std::min<long long>((long long)theBoard->mSunMoney + aCost, INT_MAX);
				return aCancel;
			}
		}
		aPacket.WasPlanted();
		theBoard->ClearCursor();
		return aDone;
	}

	static bool CanPickUp(SeedPacket* thePacket)
	{
		return !Handle(thePacket, [=](ISeedPacketEvent* e) { return !e->CanPickUp(thePacket); });
	}
}

bool SeedCardHook::InitHooks()
{
	using namespace SeedCards;
	auto& aCards = gModManager->getINewSpecialSeedCards();
	gFirstCard = SEED_ZOMBIE_IMP + 1 + (int)gModManager->getINewPlants().size();
	gCards.assign(aCards.size(), {});
	for (auto& aMod : gModManager->getMods())
		for (int i = 0; i < aMod.mNewSpecialSeedCardCount; ++i)
		{
			int n = aMod.mNewSpecialSeedCardStartType - gFirstCard + i;
			if ((unsigned)n >= gCards.size() || !aCards[n]) return false;
			gCards[n] = { aCards[n], &aMod };
		}
	for (auto& aCard : gCards)
		if (!aCard.mCard) return false;

	bool aSuccess = true;
	auto Install = [&](LPVOID theAddress, HookCallBack theCallback) {
		if (HookBegin(theAddress, theCallback) != ErrorOk) aSuccess = false;
		};

	const bool hasEvents = !gSeedPacketEvents.empty() || ModEventManager::MaySubscribe(ModEventKind::SeedPacket);
	if (!gCards.empty() || hasEvents)
	{
		Install((LPVOID)0x467E30, [](Register& reg) {
			int aTime;
			if (!RefreshTime((SeedType)reg.ecx, (SeedType)reg.edx, aTime)) return;
			reg.eax = aTime;
			reg.eip = Asm_Ret();
			});
		// 生存模式重新选卡时恢复上一轮的冷却。
		Install((LPVOID)0x486D94, [](Register& reg) {
			auto aPacket = (SeedPacket*)reg.esi;
			int aTime;
			if (!RefreshTime(aPacket->mPacketType, aPacket->mImitaterType, aTime)) return;
			reg.eax = aTime;
			reg.eip = 0x486E06;
			});
		// SeedPacket::WasPlanted，保留使用次数、传送带移除、特殊模式处理。
		Install((LPVOID)0x488F44, [](Register& reg) {
			if (EventStages::Dispatch((SeedPacket*)reg.edi, { SeedPacketEventStage::WasPlantedAfterCount }))
			{
				reg.eip = 0x488EE1;
				return;
			}
			int aTime;
			if (!RefreshTime((SeedType)reg.ecx, (SeedType)reg.edx, aTime)) return;
			reg.eax = aTime;
			reg.eip = 0x488F7D;
			});
	}

	if (!gCards.empty())
	{
		Install((LPVOID)0x467B4D, [](Register& reg) {
			auto aCard = Find(ActualType((SeedType)reg.eax, (SeedType)reg.edx));
			if (!aCard) return;
			reg.eax = (std::max)(0, aCard->Definition().mSunMoney);
			reg.eip = Asm_Ret();
			});
		// 从原版函数返回名称和提示，选卡、卡槽和 Mod 调用共用这两个入口。
		Install((LPVOID)0x467C00, [](Register& reg) {
			auto aArgs = (int*)reg.esp;
			if (auto aCard = Find(ActualType((SeedType)aArgs[2], (SeedType)aArgs[3])))
				ReturnText(reg, (void*)aArgs[1], aCard->Definition().mName);
			});
		Install((LPVOID)0x467DB0, [](Register& reg) {
			if (auto aCard = Find(*(SeedType*)(reg.esp + 4)))
				ReturnText(reg, (void*)reg.ecx, aCard->Definition().mTooltip);
			});
		Install((LPVOID)0x46620E, [](Register& reg) {
			auto aCard = Find((SeedType)reg.ecx);
			if (!aCard) return;
			auto aDef = aCard->Definition();
			if (aDef.mImage)
			{
				float x = *(float*)(reg.esp + 0xA0);
				float y = *(float*)(reg.esp + 0xA4);
				auto g = (Sexy::Graphics*)(reg.esp + 0x1C);
				TodDrawImageScaledF(g, aDef.mImage, x + g->mScaleX * aDef.mImageOffset.x,
					y + g->mScaleY * aDef.mImageOffset.y, g->mScaleX * aDef.mImageScale.x, g->mScaleY * aDef.mImageScale.y);
			}
			reg.eip = 0x466367;
			});
		Install((LPVOID)0x40FE25, [](Register& reg) {
			SeedType aType = *(SeedType*)(reg.esp + 0x20);
			if (auto aCard = Find(aType))
				reg.eip = UseCard(*aCard, (Board*)reg.ebp, aType, *(int*)(reg.esp + 0x1C), *(int*)(reg.esp + 0x18));
			});
	}

	if (!hasEvents) return aSuccess;
	Install((LPVOID)0x487280, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.edi, { SeedPacketEventStage::UpdateBeforeCooldown }))
			reg.eip = 0x487375;
		});
	Install((LPVOID)0x4872AC, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.edi, { SeedPacketEventStage::UpdateAfterCooldown }))
			reg.eip = 0x487375;
		});
	Install((LPVOID)0x4871B2, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.edi, { SeedPacketEventStage::FlashAfterChecks }))
			reg.eip = 0x48724A;
		});
	Install((LPVOID)0x487201, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.edi, { SeedPacketEventStage::FlashBeforeTutorial }))
			reg.eip = 0x48724A;
		});
	Install((LPVOID)0x488D1E, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.ebp, { SeedPacketEventStage::MouseDownAfterChecks }))
			reg.eip = 0x488E80;
		});
	Install((LPVOID)0x488DD9, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.ebp, { SeedPacketEventStage::MouseDownBeforeCursor }))
			reg.eip = 0x488E80;
		});
	Install((LPVOID)0x488E17, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.ebp, { SeedPacketEventStage::MouseDownAfterCursor }))
			reg.eip = 0x488E80;
		});
	Install((LPVOID)0x488E2A, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.ebp, { SeedPacketEventStage::MouseDownAfterSound }))
			reg.eip = 0x488E80;
		});
	Install((LPVOID)0x488ED3, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.edi, { SeedPacketEventStage::WasPlantedBeforeRemove }))
			reg.eip = 0x488EE1;
		});
	Install((LPVOID)0x488F33, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.edi, { SeedPacketEventStage::WasPlantedBeforeCount }))
			reg.eip = 0x488EE1;
		});
	// DrawSeedPacket 是调用方清栈。滚动卡的两个分支还要析构临时 Graphics。
	Install((LPVOID)0x4884D7, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.ebp, { SeedPacketEventStage::DrawBeforeFace, *(Sexy::Graphics**)reg.esp }))
			reg.eip = 0x4884DC;
		});
	Install((LPVOID)0x48831C, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.ebp, { SeedPacketEventStage::DrawBeforeFace, *(Sexy::Graphics**)reg.esp }))
			reg.eip = 0x488358;
		});
	Install((LPVOID)0x488353, [](Register& reg) {
		if (EventStages::Dispatch((SeedPacket*)reg.ebp, { SeedPacketEventStage::DrawBeforeSecondFace, *(Sexy::Graphics**)reg.esp }))
			reg.eip = 0x488358;
		});
	Install((LPVOID)0x488554, [](Register& reg) {
		bool aResult = false;
		if (EventStages::Dispatch((SeedPacket*)reg.esi, { .mStage = SeedPacketEventStage::CanPickUpBeforeCost, .mCanPickUp = &aResult }))
			reg.eip = aResult ? 0x488583 : 0x488589;
		});
	Install((LPVOID)0x488575, [](Register& reg) {
		bool aResult = false;
		if (EventStages::Dispatch((SeedPacket*)reg.esi, { .mStage = SeedPacketEventStage::CanPickUpBeforeRequirements, .mCanPickUp = &aResult }))
			reg.eip = aResult ? 0x488583 : 0x488589;
		});
	Install((LPVOID)0x41DAE4, [](Register& reg) {
		// 仍由原版计算基础阳光、小游戏特殊价格和之后的生存无尽加价。
		auto aType = (SeedType)reg.eax;
		auto anImitater = (SeedType)reg.edx;
		auto aBoard = (Board*)reg.edi;
		int aCost = 0;
		SeedPacketEventContext aQuery{ .mStage = SeedPacketEventStage::CostBegin, .mBoard = aBoard,
			.mSeedType = aType, .mImitaterType = anImitater, .mValue = &aCost };
		bool aHandled = EventStages::Dispatch((SeedPacket*)nullptr, aQuery);
		if (!aHandled)
		{
			aCost = Plant::GetCost(aType, anImitater);
			aQuery.mStage = SeedPacketEventStage::CostAfterBase;
			aHandled = EventStages::Dispatch((SeedPacket*)nullptr, aQuery);
		}
		if (aHandled)
		{
			reg.eax = (std::max)(aCost, 0);
			reg.eip = 0x41DB35; // 不再执行无尽升级卡加价
			return;
		}
		Notify(std::pair{ aBoard, ActualType(aType, anImitater) }, [&](ISeedPacketEvent* e) {
			e->GetPlantCost(aBoard, aType, anImitater, aCost);
			});
		// 为每株升级植物 50 阳光的原版加价预留空间。对象池 ID 的低 16 位是下标。
		int aMaxCost = aType >= SEED_GATLINGPEA && aType <= SEED_COBCANNON ? INT_MAX - 50 * 65536 : INT_MAX;
		reg.eax = std::clamp(aCost, 0, aMaxCost);
		reg.eip = 0x41DAE9;
		});
	Install((LPVOID)0x488500, [](Register& reg) {
		bool aResult = false;
		if (EventStages::Dispatch((SeedPacket*)reg.esi, { .mStage = SeedPacketEventStage::CanPickUpBegin, .mCanPickUp = &aResult }))
		{
			reg.eax = aResult;
			reg.eip = Asm_Ret();
		}
		else if (!CanPickUp((SeedPacket*)reg.esi))
		{
			reg.eax = 0;
			reg.eip = Asm_Ret();
		}
		});
	// 1051 的 MouseDown 内联了检查，没有调用 CanPickUp。
	Install((LPVOID)0x488590, [](Register& reg) {
		auto aPacket = *(SeedPacket**)(reg.esp + 4);
		if (EventStages::Dispatch(aPacket, { SeedPacketEventStage::MouseDownBegin }) ||
			!CanPickUp(aPacket) || Handle(aPacket, [=](ISeedPacketEvent* e) { return e->MouseDown(aPacket); }))
			reg.eip = Asm_Ret(4);
		});
	Install((LPVOID)0x488220, [](Register& reg) {
		auto aPacket = *(SeedPacket**)(reg.esp + 4);
		auto g = *(Sexy::Graphics**)(reg.esp + 8);
		if (EventStages::Dispatch(aPacket, { SeedPacketEventStage::DrawBegin, g }) ||
			Handle(aPacket, [=](ISeedPacketEvent* e) {
			g->PushState();
			bool aDrawn = e->Draw(aPacket, g);
			g->PopState();
			return aDrawn;
			})) reg.eip = Asm_Ret(8);
		});
	Install((LPVOID)0x487190, [](Register& reg) {
		auto aPacket = (SeedPacket*)reg.edi;
		if (EventStages::Dispatch(aPacket, { SeedPacketEventStage::FlashBegin }) ||
			Handle(aPacket, [=](ISeedPacketEvent* e) { return e->FlashIfReady(aPacket); }))
			reg.eip = Asm_Ret();
		});
	Install((LPVOID)0x487250, [](Register& reg) {
		auto aPacket = (SeedPacket*)reg.eax;
		if (EventStages::Dispatch(aPacket, { SeedPacketEventStage::UpdateBegin }))
			reg.eip = Asm_Ret();
		else
			Notify(aPacket, [=](ISeedPacketEvent* e) { e->Update(aPacket); });
		});
	Install((LPVOID)0x488EC0, [](Register& reg) {
		auto aPacket = (SeedPacket*)reg.eax;
		if (EventStages::Dispatch(aPacket, { SeedPacketEventStage::WasPlantedBegin }))
			reg.eip = Asm_Ret();
		else
			Notify(aPacket, [=](ISeedPacketEvent* e) { e->WasPlanted(aPacket); });
		});
	return aSuccess;
}
