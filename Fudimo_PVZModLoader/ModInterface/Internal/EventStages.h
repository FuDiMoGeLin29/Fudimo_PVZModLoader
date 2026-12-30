#pragma once
#include "../../PVZ/PVZForward.h"

// 阴影调用的实际绘制坐标和缩放。子弹使用左上角，其它对象为中心点。
// 返回 true 只跳过这次阴影，保留本体。BeforeImage 可读取旧接口调整后的最终参数。
struct ShadowDrawParams
{
	float mX = 0;
	float mY = 0;
	float mScaleX = 1;
	float mScaleY = 1;
};

// 各 On...Stage 只在原版实际经过相应位置时触发。按优先级调用，首个 true 接管本次操作剩余部分。
// Begin 在旧事件和原处理之前。After... 的前序效果已生效，不会回滚。返回 false 照常继续。
// 同一对象、同一操作在该回调内重入时跳过分段回调，可在此调用一次原方法再返回 true。
// 上下文和其中的输出指针仅本次回调有效。InitializeBegin 的类型取自传入参数，对象尚未初始化，
// 接管时须完成初始化。AfterPlacement 已有基础坐标，AfterType 已执行相应类型的专用分支。
// 中途接管不会再调用末尾的旧 Initialize。Die 等清理操作被接管时，同样由接管者保证对象生命周期正确。
// 同一操作的阶段共享高位编号。后续版本只追加阶段，不能按枚举值的差计算执行次序。
enum class PlantEventStage
{
	InitializeBegin = 0x100, InitializeAfterPlacement, InitializeAfterAnimation, InitializeAfterType,
	UpdateBegin = 0x200, UpdateAfterAbilities, UpdateAfterAnimation,
	DrawBegin = 0x300, DrawAfterShadow,
	DieBegin = 0x400, DieAfterEffects,
	SquishBegin = 0x500, SquishAfterEffects,
	SpecialBegin = 0x600, SpecialAfterDamageRange,
	SetSleepingBegin = 0x700, SetSleepingAfterChecks,
	ProductionBegin = 0x800, ProductionAfterReset, ProductionAfterSound,
	ShootingBegin = 0x900, ShootingAfterCountdown, ShootingAfterTarget, // 仅 UpdateShooting 内调用 FindTargetZombie 的分支。
	AbilitiesBegin = 0xA00, AbilitiesAfterChecks,
	DamageRangeBegin = 0xB00, DamageRangeAfterModifiers, // true 时采用 *mDamageFlags，允许返回 0。
	AttackRectBegin = 0xC00, AttackRectAfterChecks, AttackRectAfterModifiers, // true 时采用 *mAttackRect。
	FireBegin = 0xD00,             // 所有植物，包括不创建普通子弹的分支。
	FireAfterType,                 // 已选定 mProjectileType，尚未播放发射音效。
	FireAfterSound,
	FireAfterOrigin,               // mX、mY 为原版发射位置，尚未生成枪口特效。
	FireBeforeProjectile,          // 即将 AddProjectile。
	FireAfterProjectile,           // mProjectile 已创建，尚未设置伤害范围。
	FireAfterDamageFlags,   // 伤害范围已设置，尚未处理具体弹道。
	DrawShadowBeforeAdjust = 0xE00, DrawShadowBeforeImage
};

struct PlantEventContext
{
	PlantEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	Zombie* mTargetZombie = nullptr;
	int mRow = -1;
	PlantWeapon mWeapon = (PlantWeapon)0;
	ProjectileType mProjectileType = (ProjectileType)-1;
	int mX = 0;
	int mY = 0;
	Projectile* mProjectile = nullptr;
	SeedType mSeedType = (SeedType)-1;
	SeedType mImitaterType = (SeedType)-1;
	bool mSleeping = false;
	int* mDamageFlags = nullptr;
	Sexy::Rect* mAttackRect = nullptr;
	ShadowDrawParams mShadow{};
};

enum class ProjectileEventStage
{
	InitializeBegin = 0x100, InitializeAfterPosition, InitializeAfterType,
	UpdateBegin = 0x200, UpdateAfterMotion,
	DrawBegin = 0x300, DrawBeforeAttachments,
	DieBegin = 0x400, DieAfterMark,
	MotionBegin = 0x500, MotionAfterMove,
	CollisionBegin = 0x600, CollisionBeforeImpact,
	SplashBegin = 0x700, SplashAfterCalculation, SplashBeforeHit,
	ToFireballBegin = 0x800, ToFireballAfterSound,
	ToPeaBegin = 0x900, ToPeaAfterType,
	ImpactBegin = 0xA00, ImpactAfterSound, ImpactAfterDamage, ImpactBeforeDie,
	DrawShadowBegin = 0xB00, DrawShadowBeforeImage
};

struct ProjectileEventContext
{
	ProjectileEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	Zombie* mTargetZombie = nullptr;
	int mGridX = -1;
	ProjectileType mProjectileType = (ProjectileType)-1;
	int mX = 0;
	int mY = 0;
	int mRenderOrder = 0;
	int mRow = -1;
	int mDamage = 0;          // SplashBeforeHit 当前目标将受到的伤害，true 结束本轮全部剩余溅射。
	ShadowDrawParams mShadow{};
};

enum class ZombieEventStage
{
	InitializeBegin = 0x100, InitializeAfterPlacement, InitializeAfterType, InitializeBeforeSound,
	UpdateBegin = 0x200, UpdateAfterBehavior, UpdateAfterAnimation,
	DrawBegin = 0x300, DrawBeforeBody, DrawAfterBody,
	DieBegin = 0x400, DieAfterAward,
	ActionsBegin = 0x500, ActionsAfterTerrain,
	DamageBegin = 0x600, DamageAfterFlight, DamageAfterShield, DamageAfterHelm,
	EatPlantBegin = 0x700, EatPlantAfterStart,
	StartEatingBegin = 0x800, StartEatingAfterMark,
	StopEatingBegin = 0x900, StopEatingAfterMark,
	ChillBegin = 0xA00, ChillAfterSound, ChillAfterTimer,
	IceTrapBegin = 0xB00, IceTrapAfterChill, IceTrapBeforeDamage,
	ButterBegin = 0xC00, ButterBeforeAnimSpeed,
	RemoveColdBegin = 0xD00, RemoveColdAfterIce,
	DropLootBegin = 0xE00, DropLootAfterAward, DropLootBeforePiece,
	DieWithLootBegin = 0xF00, DieWithLootBeforeLoot,
	PlayingBegin = 0x1000, PlayingAfterTimers, PlayingAfterActions, PlayingAfterPosition, PlayingAfterPrey, PlayingBeforeEdge,
	DrawShadowBeforeAdjust = 0x1100, DrawShadowBeforeImage
};

struct ZombieEventContext
{
	ZombieEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	Plant* mPlant = nullptr;
	int mDamage = 0;            // 当前剩余伤害。护具已经扣除的生命不会恢复。
	int mDamageFlags = 0;
	bool mIsIceTrap = false;
	ZombieType mZombieType = (ZombieType)-1;
	int mRow = -1;
	bool mVariant = false;
	Zombie* mParent = nullptr;
	int mFromWave = 0;
	int mLootX = 0;
	int mLootY = 0;
	ShadowDrawParams mShadow{};
};

enum class CoinEventStage
{
	InitializeBegin = 0x100, InitializeAfterPlacement, InitializeBeforeMotion, InitializeAfterMotion, InitializeBeforeArrow,
	UpdateBegin = 0x200, UpdateAfterMotion,
	DrawBegin = 0x300, DrawAfterAttachment,
	DieBegin = 0x400, DieBeforeAttachment,
	CollectBegin = 0x500, CollectAfterChecks, CollectAfterMark,
	UpdateCollectedBegin = 0x600, UpdateCollectedAfterTarget, UpdateCollectedBeforeScore,
	ScoreBegin = 0x700, ScoreAfterDie
};

struct CoinEventContext
{
	CoinEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	CoinType mCoinType = (CoinType)-1;
	CoinMotion mMotion = (CoinMotion)0;
	int mX = 0;
	int mY = 0;
	float mTargetX = 0.0f;    // UpdateCollectedAfterTarget
	float mTargetY = 0.0f;
};

enum class GridItemEventStage
{
	InitializeBegin = 0x100, InitializeAfterPlacement,
	UpdateBegin = 0x200, UpdateAfterAnimation, UpdateAfterParticles,
	DrawBegin = 0x300, DrawAfterAnimation,
	DieBegin = 0x400, DieAfterAnimation,
	DrawShadowBeforeAdjust = 0x500, DrawShadowBeforeImage
};

struct GridItemEventContext
{
	GridItemEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	GridItemType mGridItemType = (GridItemType)-1;
	int mGridX = -1;
	int mGridY = -1;
	ShadowDrawParams mShadow{};
};

enum class LawnMowerEventStage
{
	InitializeBegin = 0x100, InitializeAfterPlacement, InitializeAfterType, // 原版入口未选型。显式指定类型时从 Begin 即可按类型监听。
	UpdateBegin = 0x200, UpdateBeforeCollision, UpdateBeforeMove, UpdateAfterMove, UpdateBeforeAnimation,
	DrawBegin = 0x300, DrawAfterShadow,
	DieBegin = 0x400, DieBeforeReplacement,
	StartBegin = 0x500, StartAfterSound, StartAfterRecord,
	DrawShadowBeforeAdjust = 0x600, DrawShadowBeforeImage
};

struct LawnMowerEventContext
{
	LawnMowerEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	int mRow = -1;
	LawnMowerType mMowerType = (LawnMowerType)-1;
	ShadowDrawParams mShadow{};
};

enum class ReanimationEventStage
{
	InitializeBegin = 0x100, InitializeAfterLoad, InitializeAfterTracks,
	UpdateBegin = 0x200, UpdateAfterTime, UpdateBeforeAttachment,
	DrawBegin = 0x300, DrawBeforeTrack, DrawBeforeAttachment,
	DieBegin = 0x400, DieAfterMark
};

struct ReanimationEventContext
{
	ReanimationEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	int mRenderGroup = 0;
	ReanimationType mReanimationType = (ReanimationType)-1;
	float mX = 0;
	float mY = 0;
	ReanimatorDefinition* mDefinition = nullptr; // 按类型初始化时 Begin 尚无定义。按定义初始化时从 Begin 起可用。
	int mTrackIndex = -1;     // 中断轨道处理将保留前面的轨道，终止本次调用。
};

enum class SeedPacketEventStage
{
	UpdateBegin = 0x100, UpdateBeforeCooldown, UpdateAfterCooldown,
	DrawBegin = 0x200, DrawBeforeFace, DrawBeforeSecondFace,
	CanPickUpBegin = 0x300, CanPickUpBeforeCost, CanPickUpBeforeRequirements,
	MouseDownBegin = 0x400, MouseDownAfterChecks, MouseDownBeforeCursor, MouseDownAfterCursor, MouseDownAfterSound,
	FlashBegin = 0x500, FlashAfterChecks, FlashBeforeTutorial,
	WasPlantedBegin = 0x600, WasPlantedBeforeRemove, WasPlantedBeforeCount, WasPlantedAfterCount,
	CostBegin = 0x700, CostAfterBase,
	RefreshBegin = 0x800, RefreshAfterBase
};

struct SeedPacketEventContext
{
	SeedPacketEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	bool* mCanPickUp = nullptr;  // CanPickUp... 返回 true 时使用该结果。
	// 费用与冷却可在无卡片实例时查询，此时 theSeedPacket 为空。返回 true 直接采用 *mValue。
	Board* mBoard = nullptr;
	SeedType mSeedType = (SeedType)-1;
	SeedType mImitaterType = (SeedType)-1;
	int* mValue = nullptr;
};

struct MiniGameWave;

enum class BoardEventStage
{
	UpdateBegin = 0x100, UpdateAfterObjects, UpdateBeforeSun, UpdateBeforeZombies, UpdateBeforeIce, UpdateBeforeProgress,
	DrawBegin = 0x200, DrawBeforeObjects, DrawAfterObjects,
	PickZombieWaveBegin = 0x300, PickZombieWaveAfterCount,
	MouseDownBegin = 0x400, MouseDownAfterHitTest, MouseDownAfterChallenge,
	MouseUpBegin = 0x500, MouseUpAfterWidget, MouseUpAfterChallenge,
	MouseMoveBegin = 0x600, MouseMoveBeforeChallenge,
	KeyDownBegin = 0x700, KeyDownAfterTyping,
	AddSunMoneyBegin = 0x800, AddSunMoneyAfterModifiers,
	CanPlantAtBegin = 0x900, CanPlantAtBeforeChallenge,
	InitializeBegin = 0xA00, InitializeAfterBackground, InitializeAfterWaves, InitializeBeforeChallenge, InitializeAfterChallenge,
	StartLevelBegin = 0xB00, StartLevelAfterChallenge, StartLevelBeforeMusic,
	SpawnWaveBegin = 0xC00, SpawnWaveAfterChallenge, SpawnWaveBeforeCount,
	PlantBegin = 0xD00, PlantAfterChecks, PlantBeforeCost, PlantAfterPayment, PlantAfterCreation, PlantAfterUse,
	ChooseLawnMowerBegin = 0xE00, ChooseLawnMowerAfterModifiers,
	EditWaveBegin = 0xF00, EditWaveAfterGame,
	ChangeSeedBankPageBegin = 0x1000, ChangeSeedBankPageAfterChange,
	MouseWheelBegin = 0x1100, MouseWheelBeforeMap,
	// MouseDownWithTool。Begin 提供像素坐标。命中后的位置是植物格子，接管时可自行 ClearCursor。
	ToolBegin = 0x1200, ToolAfterHitTest, ToolBeforeShovel, ToolAfterSound, ToolAfterShovel, ToolBeforeTutorial, ToolBeforeClear, ToolAfterCustom
};

struct BoardEventContext
{
	BoardEventStage mStage;
	Sexy::Graphics* mGraphics = nullptr;
	int mX = 0;                  // 鼠标及 PlantBegin 为控件坐标，后续 Plant 和 CanPlantAt 为格子坐标。
	int mY = 0;
	int mClickCount = 0;
	int mKey = 0;
	int mSunMoney = 0;
	SeedType mSeedType = (SeedType)-1;
	PlantingReason* mReason = nullptr;
	HitResult* mHit = nullptr;
	int mWave = -1;              // 从 0 开始。SpawnWaveBeforeCount 在原版递增波次前触发。
	MiniGameWave* mZombies = nullptr;
	Plant* mPlant = nullptr;
	LawnMower* mMower = nullptr;
	LawnMowerType* mMowerType = nullptr;
	SeedBank* mSeedBank = nullptr;
	int mOldPage = -1;
	int mNewPage = -1;
	int mWheelDelta = 0;
	CursorType mCursorType = (CursorType)-1;
};
