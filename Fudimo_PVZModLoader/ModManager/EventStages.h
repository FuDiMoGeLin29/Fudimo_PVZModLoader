#pragma once
#include "../ModInterface/Internal/EventStages.h"

namespace EventStages
{
	// 中断初始化后仍走原版函数尾声以恢复寄存器。这个出口和旧 Initialize 回调共用，
	// 仅在立即跳到该出口时标记当前对象，避免误触发初始化或清空刚写入的附加数据。
	inline thread_local const void* gInitializationExit = nullptr;

	inline bool ConsumeInitializationExit(const void* theObject)
	{
		if (!theObject || gInitializationExit != theObject) return false;
		gInitializationExit = nullptr;
		return true;
	}

	bool Dispatch(Plant* thePlant, const PlantEventContext& theEvent);
	bool Dispatch(Projectile* theProjectile, const ProjectileEventContext& theEvent);
	bool Dispatch(Zombie* theZombie, const ZombieEventContext& theEvent);
	bool Dispatch(GridItem* theGridItem, const GridItemEventContext& theEvent);
	bool CoinInitialization(Coin* theCoin, CoinEventStage theStage);
	bool Dispatch(Coin* theCoin, const CoinEventContext& theEvent);
	bool Dispatch(LawnMower* theLawnMower, const LawnMowerEventContext& theEvent);
	bool Dispatch(Reanimation* theReanimation, const ReanimationEventContext& theEvent);
	bool TakeAnimationInitialization(Reanimation* theAnimation, const ReanimationEventContext& theEvent);
	bool TakeAnimationDeath(Reanimation* theAnimation);
	bool Dispatch(Board* theBoard, const BoardEventContext& theEvent);
	bool Dispatch(SeedPacket* theSeedPacket, const SeedPacketEventContext& theEvent);
}
