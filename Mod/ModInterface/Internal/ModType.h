#pragma once

// 每种表单独查找。Mod 的编号只在本次运行中有效，跨存档使用 ModId:TypeId。
enum class ModType : int
{
	Plant, SpecialSeedCard, Projectile, Zombie, Reanimation, LawnMower,
	Coin, GridItem, Background, Cursor, GameMode,
	Particle, Trail,
	GridSquare, PlantRow,
	StorePage, StoreItem,
	GameObject,
	Garden,
	MessageStyle, Advice,
	Helm, Shield, MagnetItem, ProjectileMotion, CoinMotion,
	AttachEffect, FilterEffect, DrawVariation,
	ScaryPot, PottedPlantNeed,
	AlmanacPage, Award, Dialog,
	ChallengePage,
	Emitter, ParticleField, Curve,
	ZenTool,
	PlantingReason,
	PoolEffect, CutScene,
	GameScene,
	RenderItem,
	Music, Foley, Sound,
	CrazyDaveDialog,
	Count
};

// 同优先级按注册顺序。依赖项先于依赖它的 Mod 注册。
enum class EventPriority : int
{
	Highest, High, Normal, Low, Lowest
};

// 只在对象仍然有效时查询附加接口，不能跨对象释放或读档保留指针。
enum class CapabilityTarget : int
{
	Board, Plant, Zombie, Projectile, Reanimation, LawnMower, Coin, GridItem, Player, SeedPacket,
	ParticleSystem, ParticleEmitter, Particle, Trail, Attachment,
	StoreScreen,
	GameObject,
	ZenGarden, PottedPlant,
	MessageWidget,
	MagnetItem,
	AttachEffect,
	AlmanacDialog, AwardScreen, Dialog,
	TargetCount
};

// 递归发布同名事件、从其他线程发布或参数无效时返回 Invalid。
enum class ModEventResult : int
{
	Continue, Cancelled, Invalid
};
