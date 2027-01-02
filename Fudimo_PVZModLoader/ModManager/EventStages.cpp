#include "EventStages.h"
#include <type_traits>
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "BoardEvents.h"
#include "MiniGameManager.h"
#include "../ModInterface/INewMiniGame.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/IPlantEvent.h"
#include "../ModInterface/INewProjectile.h"
#include "../ModInterface/IProjectileEvent.h"
#include "../ModInterface/INewZombie.h"
#include "../ModInterface/IZombieEvent.h"
#include "../ModInterface/INewGridItem.h"
#include "../ModInterface/IGridItemEvent.h"
#include "../ModInterface/INewCoin.h"
#include "../ModInterface/ICoinEvent.h"
#include "../ModInterface/INewLawnMower.h"
#include "../ModInterface/ILawnMowerEvent.h"
#include "../ModInterface/INewReanimation.h"
#include "../ModInterface/IReanimationEvent.h"

namespace EventStages
{
	// 允许监听者在回调里主动调用一次原方法。只略过本对象、同操作的嵌套分发。
	template<class Key, class Stage>
	struct Call
	{
		Key mObject;
		int mOperation;
		Call* mPrevious;
		inline static thread_local Call* sCurrent = nullptr;

		Call(Key theObject, Stage theStage) :
			mObject(theObject), mOperation((int)theStage >> 8), mPrevious(sCurrent)
		{
			sCurrent = this;
		}

		~Call() { sCurrent = mPrevious; }

		bool Nested() const
		{
			for (auto aCall = mPrevious; aCall; aCall = aCall->mPrevious)
				if (aCall->mObject == mObject && aCall->mOperation == mOperation) return true;
			return false;
		}
	};

	template<class Listener, class Callback>
	static bool Invoke(Listener* theListener, Sexy::Graphics* g, Callback theCallback)
	{
		if (!theListener || theListener->GetVTableVersion() < Listener::StageVersion) return false;
		if (g) g->PushState();
		bool aHandled = theCallback(theListener);
		if (g) g->PopState();
		return aHandled;
	}

	template<class Context, class Definition, class Listener, class GetType, class Callback>
	static bool DispatchObject(ModEventKind theKind, void* theObject, const Context& theEvent, int theType, Definition* theDefinition,
		const std::vector<Listener*>& theListeners, GetType theGetType, Callback theCallback)
	{
		if (!theDefinition && theListeners.empty() && !ModEventManager::Listening(theKind)) return false;
		Call aCall(theObject, theEvent.mStage);
		if (aCall.Nested()) return false;
		ModEventManager::Dispatch dispatch({ theKind, (int)theEvent.mStage, theType, theObject, &theEvent }, theEvent.mGraphics);
		if (dispatch.Before(EventPriority::Highest) && Invoke(theDefinition, theEvent.mGraphics, theCallback))
			dispatch.Cancel();
		for (auto aListener : theListeners)
		{
			if (!aListener || !dispatch.BeforeListener(aListener)) continue;
			int aType = (aListener->*theGetType)();
			// 植物、子弹旧接口只认 -1。保留其他对象对任意负数的约定。
			constexpr bool strict = std::is_same_v<Listener, IPlantEvent> ||
				std::is_same_v<Listener, IProjectileEvent> || std::is_same_v<Listener, IReanimationEvent>;
			if ((aType == theType || (strict ? aType == -1 : aType < 0)) &&
				Invoke(aListener, theEvent.mGraphics, theCallback))
				dispatch.Cancel();
		}
		return dispatch.Finish();
	}

	bool Dispatch(Plant* thePlant, const PlantEventContext& theEvent)
	{
		if (!thePlant || !gModManager) return false;
		int aType = theEvent.mStage == PlantEventStage::InitializeBegin ? theEvent.mSeedType : thePlant->mSeedType;
		auto aNew = aType >= SEED_ZOMBIE_IMP + 1 ? gModManager->getNewPlant(aType - (SEED_ZOMBIE_IMP + 1)) : nullptr;
		return DispatchObject(ModEventKind::Plant, thePlant, theEvent, aType, aNew, gModManager->getIPlantEvents(),
			&IPlantEvent::getPlantType, [&](auto* e) {
				return e->OnPlantStage(thePlant, gModManager->getIExtraClass(), theEvent);
			});
	}

	bool Dispatch(Projectile* theProjectile, const ProjectileEventContext& theEvent)
	{
		if (!theProjectile || !gModManager) return false;
		int aType = theEvent.mStage == ProjectileEventStage::InitializeBegin ? theEvent.mProjectileType : theProjectile->mProjectileType;
		auto aNew = aType >= NUM_PROJECTILES ? gModManager->getNewProjectile(aType - (NUM_PROJECTILES)) : nullptr;
		return DispatchObject(ModEventKind::Projectile, theProjectile, theEvent, aType, aNew, gModManager->getIProjectileEvents(),
			&IProjectileEvent::getProjectileType, [&](auto* e) {
				return e->OnProjectileStage(theProjectile, gModManager->getIExtraClass(), theEvent);
			});
	}

	bool Dispatch(Zombie* theZombie, const ZombieEventContext& theEvent)
	{
		if (!theZombie || !gModManager) return false;
		int aType = theEvent.mStage == ZombieEventStage::InitializeBegin ? theEvent.mZombieType : theZombie->mZombieType;
		auto aNew = aType >= NUM_ZOMBIE_TYPES ? gModManager->getNewZombie(aType - (NUM_ZOMBIE_TYPES)) : nullptr;
		return DispatchObject(ModEventKind::Zombie, theZombie, theEvent, aType, aNew, gModManager->getIZombieEvents(),
			&IZombieEvent::getZombieType, [&](auto* e) {
				return e->OnZombieStage(theZombie, gModManager->getIExtraClass(), theEvent);
			});
	}

	bool Dispatch(GridItem* theGridItem, const GridItemEventContext& theEvent)
	{
		if (!theGridItem || !gModManager) return false;
		int aType = theEvent.mStage == GridItemEventStage::InitializeBegin ? theEvent.mGridItemType : theGridItem->mGridItemType;
		auto aNew = aType >= GRIDITEM_IZOMBIE_BRAIN + 1 ? gModManager->getNewGridItem(aType - (GRIDITEM_IZOMBIE_BRAIN + 1)) : nullptr;
		return DispatchObject(ModEventKind::GridItem, theGridItem, theEvent, aType, aNew, gModManager->getIGridItemEvents(),
			&IGridItemEvent::getGridItemType, [&](auto* e) {
				return e->OnGridItemStage(theGridItem, gModManager->getIExtraClass(), theEvent);
			});
	}

	bool CoinInitialization(Coin* theCoin, CoinEventStage theStage)
	{
		if (!Dispatch(theCoin, { .mStage = theStage, .mCoinType = theCoin->mType, .mMotion = theCoin->mCoinMotion,
			.mX = (int)theCoin->mPosX, .mY = (int)theCoin->mPosY })) return false;
		gInitializationExit = theCoin;
		return true;
	}

	bool Dispatch(Coin* theCoin, const CoinEventContext& theEvent)
	{
		if (!theCoin || !gModManager) return false;
		int aType = theEvent.mStage == CoinEventStage::InitializeBegin ? theEvent.mCoinType : theCoin->mType;
		auto aNew = aType >= COIN_PRESENT_SURVIVAL_MODE + 1 ? gModManager->getNewCoin(aType - (COIN_PRESENT_SURVIVAL_MODE + 1)) : nullptr;
		return DispatchObject(ModEventKind::Coin, theCoin, theEvent, aType, aNew, gModManager->getICoinEvents(),
			&ICoinEvent::getCoinType, [&](auto* e) {
				return e->OnCoinStage(theCoin, gModManager->getIExtraClass(), theEvent);
			});
	}

	bool Dispatch(LawnMower* theLawnMower, const LawnMowerEventContext& theEvent)
	{
		if (!theLawnMower || !gModManager) return false;
		int aType = theEvent.mStage == LawnMowerEventStage::InitializeBegin ||
			theEvent.mStage == LawnMowerEventStage::InitializeAfterPlacement ? theEvent.mMowerType : theLawnMower->mMowerType;
		auto aNew = aType >= NUM_MOWER_TYPES ? gModManager->getNewLawnMower(aType - (NUM_MOWER_TYPES)) : nullptr;
		return DispatchObject(ModEventKind::LawnMower, theLawnMower, theEvent, aType, aNew, gModManager->getILawnMowerEvents(),
			&ILawnMowerEvent::getLawnMowerType, [&](auto* e) {
				return e->OnLawnMowerStage(theLawnMower, gModManager->getIExtraClass(), theEvent);
			});
	}

	bool Dispatch(Reanimation* theReanimation, const ReanimationEventContext& theEvent)
	{
		if (!theReanimation || !gModManager) return false;
		int aType = theEvent.mStage == ReanimationEventStage::InitializeBegin ? theEvent.mReanimationType : theReanimation->mReanimationType;
		auto aNew = aType >= NUM_REANIMS ? gModManager->getNewReanimation(aType - (NUM_REANIMS)) : nullptr;
		return DispatchObject(ModEventKind::Reanimation, theReanimation, theEvent, aType, aNew, gModManager->getIReanimationEvents(),
			&IReanimationEvent::getReanimationType, [&](auto* e) {
				return e->OnReanimationStage(theReanimation, gModManager->getIExtraClass(), theEvent);
			});
	}

	// 1051 析构时总会调用 ReanimationDie，原版直接读取 mDefinition->mTrackCount。
	static bool AnimationReady(const Reanimation* theAnimation)
	{
		return theAnimation->mDefinition &&
			(theAnimation->mDefinition->mTrackCount == 0 || theAnimation->mTrackInstances);
	}

	bool TakeAnimationInitialization(Reanimation* theAnimation, const ReanimationEventContext& theEvent)
	{
		if (!Dispatch(theAnimation, theEvent)) return false;
		// 保留接管者自己创建的动画。如果仅取消原版创建，则留一个可以安全析构的空对象。
		if (!AnimationReady(theAnimation))
		{
			static ReanimatorDefinition anEmptyDefinition{};
			theAnimation->mDefinition = &anEmptyDefinition;
			theAnimation->mFrameCount = 0;
			theAnimation->mDead = true;
		}
		return true;
	}

	bool TakeAnimationDeath(Reanimation* theAnimation)
	{
		if (Dispatch(theAnimation, { ReanimationEventStage::DieBegin })) return true;
		if (AnimationReady(theAnimation)) return false;
		// Mod 直接构造的栈对象也可能从未调用过初始化函数。
		theAnimation->mDead = true;
		return true;
	}

	bool Dispatch(Board* theBoard, const BoardEventContext& theEvent)
	{
		if (!theBoard || theBoard != BoardEvents::gBoard) return false;
		auto aGame = MiniGameManager::GetStageListener(theBoard);
		if (!aGame && ModEventManager::gBoardEvents.empty() && !ModEventManager::Listening(ModEventKind::Board)) return false;
		Call aCall(theBoard, theEvent.mStage);
		if (aCall.Nested()) return false;
		auto aCallback = [&](auto* e) {
			bool aHandled = e->OnBoardStage(theBoard, theEvent);
			return aHandled || theBoard != BoardEvents::gBoard;
		};
		ModEventManager::Dispatch dispatch({ ModEventKind::Board, (int)theEvent.mStage, -1, theBoard, &theEvent }, theEvent.mGraphics);
		if (dispatch.Before(EventPriority::Highest) && Invoke(aGame, theEvent.mGraphics, aCallback)) dispatch.Cancel();
		for (auto& e : ModEventManager::gBoardEvents)
		{
			if (!dispatch.Before(e.mPriority)) continue;
			ModResourceFiles::Scope scope(*e.mMod);
			if (Invoke(e.mEvent, theEvent.mGraphics, aCallback)) dispatch.Cancel();
		}
		return dispatch.Finish();
	}

	bool Dispatch(SeedPacket* theSeedPacket, const SeedPacketEventContext& theEvent)
	{
		if (ModEventManager::gSeedPacketEvents.empty() && !ModEventManager::Listening(ModEventKind::SeedPacket)) return false;
		// 费用和冷却查询没有 SeedPacket 实例。查询 A 时允许读取 B 的修改值，
		// 若 B 再查询 A，仅跳过同一场地同一卡种的嵌套查询。
		struct CardKey
		{
			SeedPacket* mPacket;
			Board* mBoard;
			SeedType mType, mImitater;
			bool operator==(const CardKey&) const = default;
		};
		auto key = theSeedPacket ? CardKey{ theSeedPacket, nullptr, SEED_NONE, SEED_NONE } :
			CardKey{ nullptr, theEvent.mBoard, theEvent.mSeedType, theEvent.mImitaterType };
		Call aCall(key, theEvent.mStage);
		if (aCall.Nested()) return false;
		int type = theEvent.mSeedType;
		if (type < 0 && theSeedPacket) type = theSeedPacket->mPacketType;
		ModEventManager::Dispatch dispatch({ ModEventKind::SeedPacket, (int)theEvent.mStage, type, theSeedPacket, &theEvent }, theEvent.mGraphics);
		for (auto& e : ModEventManager::gSeedPacketEvents)
		{
			if (!dispatch.Before(e.mPriority)) continue;
			ModResourceFiles::Scope scope(*e.mMod);
			if (Invoke(e.mEvent, theEvent.mGraphics, [&](ISeedPacketEvent* listener) {
				return listener->OnSeedPacketStage(theSeedPacket, theEvent);
			})) dispatch.Cancel();
		}
		return dispatch.Finish();
	}
}
