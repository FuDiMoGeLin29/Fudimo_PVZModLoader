#pragma once
#include "../../PVZ/Lawn/SeedPacket.h"
#include "../../PVZ/Lawn/Coin.h"

/// <summary>
/// 图鉴演示中可以编排的出场对象和动作类别。
/// </summary>
enum class AlmanacDemoActorKind
{
	/// <summary>未指定对象类别。</summary>
	None = -1,
	/// <summary>植物。</summary>
	Plant,
	/// <summary>僵尸。</summary>
	Zombie,
	/// <summary>场地物品。</summary>
	GridItem,
	/// <summary>子弹。</summary>
	Projectile,
	/// <summary>掉落物。</summary>
	Coin,
	/// <summary>小推车。</summary>
	LawnMower,
	/// <summary>自定义场上对象。</summary>
	GameObject,
	/// <summary>动画。</summary>
	Reanimation,
	/// <summary>粒子系统。</summary>
	ParticleSystem,
	/// <summary>拖尾。</summary>
	Trail,
	/// <summary>附件。</summary>
	Attachment,
	/// <summary>冰道。</summary>
	IceTrail,
	/// <summary>定时执行的演示动作。</summary>
	Action
};

/// <summary>
/// 描述一项演示出场配置，供查询演示计划时使用。
/// </summary>
/// <remarks>这些值描述出场时的配置。读取运行中的状态请查询对应的场上实例。</remarks>
struct AlmanacDemoActorInfo
{
	/// <summary>出场对象或动作的类别。</summary>
	AlmanacDemoActorKind mKind = AlmanacDemoActorKind::None;
	/// <summary>该类别下的类型编号。附件、冰道和动作不使用此字段。</summary>
	int mType = -1;
	/// <summary>由框架持有的名称。如果需要在修改配置后使用，请先复制。</summary>
	const char* mName = nullptr;
	/// <summary>相对演示主角初始行的行差，向下为正。</summary>
	int mRowOffset = 0;
	/// <summary>相对主角起始位置的水平偏移，单位为像素。</summary>
	int mOffsetX = 0;
	/// <summary>相对出场基准位置的垂直偏移，单位为像素。</summary>
	int mOffsetY = 0;
	/// <summary>从第 0 帧起等待的更新帧数。</summary>
	int mDelay = 0;
	/// <summary>模仿者要模仿的植物类型。</summary>
	SeedType mImitaterType = SEED_NONE;
	/// <summary>卡片掉落物中携带的植物类型。</summary>
	SeedType mPacketType = SEED_NONE;
	/// <summary>掉落物出场时的运动方式。</summary>
	CoinMotion mMotion = COIN_MOTION_COIN;
	/// <summary>冰道持续的更新帧数。</summary>
	int mIceDuration = 0;
	/// <summary>僵尸出场时是否已被魅惑。</summary>
	bool mHypnotized = false;
	/// <summary>是否由蹦极僵尸运送僵尸出场。</summary>
	bool mBungee = false;
	/// <summary>小推车出场时是否立即启动。</summary>
	bool mStart = false;
};
