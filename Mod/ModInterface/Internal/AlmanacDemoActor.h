#pragma once
#include "../../PVZ/Lawn/SeedPacket.h"
#include "../../PVZ/Lawn/Coin.h"

enum class AlmanacDemoActorKind
{
	None = -1,
	Plant, Zombie, GridItem, Projectile, Coin, LawnMower, GameObject,
	Reanimation, ParticleSystem, Trail, Attachment, IceTrail, Action
};

// 描述出场配置，不是正在运行的对象。名称由框架持有，继续修改配置前请复制。
struct AlmanacDemoActorInfo
{
	AlmanacDemoActorKind mKind = AlmanacDemoActorKind::None;
	int mType = -1;				// 对应种类的 Type。附件、冰道、动作没有 Type
	const char* mName = nullptr;
	int mRowOffset = 0;
	int mOffsetX = 0;
	int mOffsetY = 0;
	int mDelay = 0;				// 从第 0 帧开始
	SeedType mImitaterType = SEED_NONE;
	SeedType mPacketType = SEED_NONE;
	CoinMotion mMotion = COIN_MOTION_COIN;
	int mIceDuration = 0;
	bool mHypnotized = false;
	bool mBungee = false;
	bool mStart = false;			// 小推车是否出场时立即启动
};
