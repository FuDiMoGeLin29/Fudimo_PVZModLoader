#pragma once
#include "../../PVZ/PVZForward.h"

/// <summary>
/// 一次阴影绘制实际使用的位置和缩放。
/// </summary>
/// <remarks>子弹以左上角为原点，其余对象使用中心点。BeforeImage 阶段可以读取旧接口调整后的最终值。接管阴影绘制只跳过本次阴影，保留对象本体。</remarks>
struct ShadowDrawParams
{
	/// <summary>阴影绘制原点的横坐标。</summary>
	float mX = 0;
	/// <summary>阴影绘制原点的纵坐标。</summary>
	float mY = 0;
	/// <summary>阴影的水平缩放倍数。</summary>
	float mScaleX = 1;
	/// <summary>阴影的垂直缩放倍数。</summary>
	float mScaleY = 1;
};

/// <summary>
/// 植物事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>
/// 仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。
/// Begin 在旧回调和原版操作之前触发，After 表示对应处理已经完成。对同一对象重入同一操作时跳过分阶段回调。
/// 阶段值的高位标识操作。新阶段可在后续版本追加，请用枚举名匹配，勿按编号差值推断执行顺序。
/// 接管初始化时需自行完成剩余初始化，末尾的旧 Initialize 回调不会补调。接管死亡时需处理对象清理。
/// </remarks>
enum class PlantEventStage
{
	/// <summary>准备初始化植物，此时使用传入的类型和格子坐标。</summary>
	InitializeBegin = 0x100,
	/// <summary>已确定植物的基础位置。</summary>
	InitializeAfterPlacement,
	/// <summary>已完成初始化中的动画设置。</summary>
	InitializeAfterAnimation,
	/// <summary>已执行该植物类型的专用初始化逻辑。</summary>
	InitializeAfterType,
	/// <summary>即将更新植物。</summary>
	UpdateBegin = 0x200,
	/// <summary>已处理本帧的植物能力。</summary>
	UpdateAfterAbilities,
	/// <summary>已完成本帧的动画更新。</summary>
	UpdateAfterAnimation,
	/// <summary>即将绘制植物。</summary>
	DrawBegin = 0x300,
	/// <summary>已处理阴影，即将绘制植物主体。</summary>
	DrawAfterShadow,
	/// <summary>即将处理植物死亡。</summary>
	DieBegin = 0x400,
	/// <summary>已处理植物死亡时的效果。</summary>
	DieAfterEffects,
	/// <summary>即将处理植物被压扁。</summary>
	SquishBegin = 0x500,
	/// <summary>已处理压扁效果。</summary>
	SquishAfterEffects,
	/// <summary>即将触发植物特殊能力。</summary>
	SpecialBegin = 0x600,
	/// <summary>已确定特殊能力的伤害范围。</summary>
	SpecialAfterDamageRange,
	/// <summary>即将设置植物睡眠状态。</summary>
	SetSleepingBegin = 0x700,
	/// <summary>已完成切换睡眠状态前的条件检查。</summary>
	SetSleepingAfterChecks,
	/// <summary>即将触发植物生产。</summary>
	ProductionBegin = 0x800,
	/// <summary>已重置生产计数。</summary>
	ProductionAfterReset,
	/// <summary>已处理生产音效。</summary>
	ProductionAfterSound,
	/// <summary>即将更新射击逻辑。</summary>
	ShootingBegin = 0x900,
	/// <summary>已处理射击倒计时。</summary>
	ShootingAfterCountdown,
	/// <summary>UpdateShooting 中调用 FindTargetZombie 的分支已完成目标搜索。</summary>
	ShootingAfterTarget,
	/// <summary>即将更新植物能力。</summary>
	AbilitiesBegin = 0xA00,
	/// <summary>已完成能力触发前的检查。</summary>
	AbilitiesAfterChecks,
	/// <summary>开始查询伤害范围，接管时使用 *mDamageFlags，允许为 0。</summary>
	DamageRangeBegin = 0xB00,
	/// <summary>已应用伤害范围修正，接管时使用 *mDamageFlags。</summary>
	DamageRangeAfterModifiers,
	/// <summary>开始查询攻击范围，接管时使用 *mAttackRect。</summary>
	AttackRectBegin = 0xC00,
	/// <summary>已检查攻击条件。</summary>
	AttackRectAfterChecks,
	/// <summary>已应用攻击范围修正，接管时使用 *mAttackRect。</summary>
	AttackRectAfterModifiers,
	/// <summary>进入植物发射流程，包含不创建普通子弹的分支。</summary>
	FireBegin = 0xD00,
	/// <summary>已确定 mProjectileType，尚未播放发射音效。</summary>
	FireAfterType,
	/// <summary>已处理发射音效。</summary>
	FireAfterSound,
	/// <summary>mX 和 mY 已给出原版发射位置，尚未生成发射点特效。</summary>
	FireAfterOrigin,
	/// <summary>即将调用 AddProjectile 创建子弹。</summary>
	FireBeforeProjectile,
	/// <summary>mProjectile 已创建，尚未设置伤害范围。</summary>
	FireAfterProjectile,
	/// <summary>已设置子弹的伤害范围，尚未处理具体弹道。</summary>
	FireAfterDamageFlags,
	/// <summary>即将调整植物阴影参数。</summary>
	DrawShadowBeforeAdjust = 0xE00,
	/// <summary>即将绘制植物阴影图片，此时可读取最终参数。</summary>
	DrawShadowBeforeImage
};

/// <summary>
/// 提供植物事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。InitializeBegin 的类型来自传入参数，此时对象尚未初始化。</remarks>
struct PlantEventContext
{
	/// <summary>当前触发的植物事件阶段。</summary>
	PlantEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>本次搜索或攻击的目标，未指定或未找到时可为空。</summary>
	Zombie* mTargetZombie = nullptr;
	/// <summary>目标行号，从 0 开始。</summary>
	int mRow = -1;
	/// <summary>选择攻击范围或执行攻击时使用的武器。</summary>
	PlantWeapon mWeapon = (PlantWeapon)0;
	/// <summary>FireAfterType 起可读取的子弹类型。</summary>
	ProjectileType mProjectileType = (ProjectileType)-1;
	/// <summary>初始化阶段为植物列号，FireAfterOrigin 起为发射点横坐标。</summary>
	int mX = 0;
	/// <summary>初始化阶段为植物行号，FireAfterOrigin 起为发射点纵坐标。</summary>
	int mY = 0;
	/// <summary>FireAfterProjectile 起可访问的新子弹，未创建子弹时为空。</summary>
	Projectile* mProjectile = nullptr;
	/// <summary>初始化时传入的植物类型。</summary>
	SeedType mSeedType = (SeedType)-1;
	/// <summary>初始化模仿者时指定的目标植物类型。</summary>
	SeedType mImitaterType = (SeedType)-1;
	/// <summary>SetSleeping 请求设置的睡眠状态。</summary>
	bool mSleeping = false;
	/// <summary>伤害范围查询的可写标志位。接管查询时采用指向的值，允许为 0。</summary>
	int* mDamageFlags = nullptr;
	/// <summary>攻击范围查询的可写矩形。接管查询时采用指向的矩形。</summary>
	Sexy::Rect* mAttackRect = nullptr;
	/// <summary>当前阴影的位置和缩放，可在绘制图片前读取最终参数。</summary>
	ShadowDrawParams mShadow{};
};

/// <summary>
/// 子弹事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>
/// 仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。
/// 接管初始化时需自行完成剩余初始化，末尾的旧 Initialize 回调不会补调。接管死亡时需处理对象清理。
/// </remarks>
enum class ProjectileEventStage
{
	/// <summary>准备按传入的位置和类型初始化子弹。</summary>
	InitializeBegin = 0x100,
	/// <summary>已确定子弹初始位置。</summary>
	InitializeAfterPosition,
	/// <summary>已执行子弹类型专用的初始化逻辑。</summary>
	InitializeAfterType,
	/// <summary>即将更新子弹。</summary>
	UpdateBegin = 0x200,
	/// <summary>已处理本帧的子弹运动。</summary>
	UpdateAfterMotion,
	/// <summary>即将绘制子弹。</summary>
	DrawBegin = 0x300,
	/// <summary>即将绘制子弹附件。</summary>
	DrawBeforeAttachments,
	/// <summary>即将处理子弹死亡。</summary>
	DieBegin = 0x400,
	/// <summary>子弹已被标记为死亡。</summary>
	DieAfterMark,
	/// <summary>即将计算子弹运动。</summary>
	MotionBegin = 0x500,
	/// <summary>已移动子弹。</summary>
	MotionAfterMove,
	/// <summary>即将检查子弹碰撞。</summary>
	CollisionBegin = 0x600,
	/// <summary>碰撞已命中，即将处理冲击。</summary>
	CollisionBeforeImpact,
	/// <summary>即将处理溅射。</summary>
	SplashBegin = 0x700,
	/// <summary>已计算溅射伤害。</summary>
	SplashAfterCalculation,
	/// <summary>即将对当前目标造成伤害。接管会终止本轮剩余溅射。</summary>
	SplashBeforeHit,
	/// <summary>即将把子弹转化为火球。</summary>
	ToFireballBegin = 0x800,
	/// <summary>已处理转化为火球的音效。</summary>
	ToFireballAfterSound,
	/// <summary>即将把子弹转化为普通豌豆。</summary>
	ToPeaBegin = 0x900,
	/// <summary>已切换为普通豌豆类型。</summary>
	ToPeaAfterType,
	/// <summary>开始处理子弹命中。</summary>
	ImpactBegin = 0xA00,
	/// <summary>已处理命中音效。</summary>
	ImpactAfterSound,
	/// <summary>已结算命中伤害。</summary>
	ImpactAfterDamage,
	/// <summary>命中处理即将销毁子弹。</summary>
	ImpactBeforeDie,
	/// <summary>即将绘制子弹阴影。</summary>
	DrawShadowBegin = 0xB00,
	/// <summary>即将绘制子弹阴影图片，此时可读取最终参数。</summary>
	DrawShadowBeforeImage
};

/// <summary>
/// 提供子弹事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。InitializeBegin 的类型来自传入参数，此时对象尚未初始化。</remarks>
struct ProjectileEventContext
{
	/// <summary>当前触发的子弹事件阶段。</summary>
	ProjectileEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>碰撞、命中或溅射阶段正在处理的目标僵尸。</summary>
	Zombie* mTargetZombie = nullptr;
	/// <summary>处理火球或豌豆转换时涉及的格子列号。</summary>
	int mGridX = -1;
	/// <summary>初始化时传入的子弹类型。</summary>
	ProjectileType mProjectileType = (ProjectileType)-1;
	/// <summary>子弹初始化时的水平位置。</summary>
	int mX = 0;
	/// <summary>子弹初始化时的垂直位置。</summary>
	int mY = 0;
	/// <summary>子弹初始化时的绘制顺序。</summary>
	int mRenderOrder = 0;
	/// <summary>子弹所在行，从 0 开始。</summary>
	int mRow = -1;
	/// <summary>SplashBeforeHit 中当前目标将受到的伤害。接管会结束本轮所有剩余溅射。</summary>
	int mDamage = 0;
	/// <summary>当前阴影的位置和缩放，可在绘制图片前读取最终参数。</summary>
	ShadowDrawParams mShadow{};
};

/// <summary>
/// 僵尸事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>
/// 仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。
/// 接管初始化时需自行完成剩余初始化，末尾的旧 Initialize 回调不会补调。接管死亡时需处理对象清理。
/// </remarks>
enum class ZombieEventStage
{
	/// <summary>准备按传入的类型和行号初始化僵尸。</summary>
	InitializeBegin = 0x100,
	/// <summary>已完成僵尸的基础定位。</summary>
	InitializeAfterPlacement,
	/// <summary>已执行僵尸类型专用的初始化逻辑。</summary>
	InitializeAfterType,
	/// <summary>即将处理出场音效。</summary>
	InitializeBeforeSound,
	/// <summary>即将更新僵尸。</summary>
	UpdateBegin = 0x200,
	/// <summary>已处理本帧的僵尸行为。</summary>
	UpdateAfterBehavior,
	/// <summary>已完成本帧的僵尸动画更新。</summary>
	UpdateAfterAnimation,
	/// <summary>即将绘制僵尸。</summary>
	DrawBegin = 0x300,
	/// <summary>即将绘制僵尸主体。</summary>
	DrawBeforeBody,
	/// <summary>已绘制僵尸主体。</summary>
	DrawAfterBody,
	/// <summary>即将处理僵尸死亡。</summary>
	DieBegin = 0x400,
	/// <summary>已处理僵尸死亡时的奖励。</summary>
	DieAfterAward,
	/// <summary>即将更新僵尸动作。</summary>
	ActionsBegin = 0x500,
	/// <summary>已处理动作中的地形逻辑。</summary>
	ActionsAfterTerrain,
	/// <summary>即将结算僵尸受到的伤害。</summary>
	DamageBegin = 0x600,
	/// <summary>已处理飞行状态的伤害。</summary>
	DamageAfterFlight,
	/// <summary>已处理护盾伤害，mDamage 为剩余伤害。</summary>
	DamageAfterShield,
	/// <summary>已处理头盔伤害，mDamage 为剩余伤害。</summary>
	DamageAfterHelm,
	/// <summary>即将处理啃食植物。</summary>
	EatPlantBegin = 0x700,
	/// <summary>已开始啃食目标植物。</summary>
	EatPlantAfterStart,
	/// <summary>即将开始进食。</summary>
	StartEatingBegin = 0x800,
	/// <summary>已标记僵尸进入进食状态。</summary>
	StartEatingAfterMark,
	/// <summary>即将停止进食。</summary>
	StopEatingBegin = 0x900,
	/// <summary>已清除进食状态标记。</summary>
	StopEatingAfterMark,
	/// <summary>即将对僵尸施加寒冷效果。</summary>
	ChillBegin = 0xA00,
	/// <summary>已处理减速音效。</summary>
	ChillAfterSound,
	/// <summary>已设置寒冷效果计时。</summary>
	ChillAfterTimer,
	/// <summary>即将冰冻僵尸。</summary>
	IceTrapBegin = 0xB00,
	/// <summary>已施加减速效果。</summary>
	IceTrapAfterChill,
	/// <summary>即将结算冰冻伤害。</summary>
	IceTrapBeforeDamage,
	/// <summary>即将施加黄油效果。</summary>
	ButterBegin = 0xC00,
	/// <summary>即将按黄油效果调整动画速度。</summary>
	ButterBeforeAnimSpeed,
	/// <summary>即将移除寒冷效果。</summary>
	RemoveColdBegin = 0xD00,
	/// <summary>已处理冰冻状态的清除。</summary>
	RemoveColdAfterIce,
	/// <summary>即将处理僵尸掉落。</summary>
	DropLootBegin = 0xE00,
	/// <summary>已处理掉落流程中的奖励。</summary>
	DropLootAfterAward,
	/// <summary>即将处理掉落物品。</summary>
	DropLootBeforePiece,
	/// <summary>进入会产生掉落的死亡流程。</summary>
	DieWithLootBegin = 0xF00,
	/// <summary>即将执行死亡掉落。</summary>
	DieWithLootBeforeLoot,
	/// <summary>进入战斗中的僵尸更新。</summary>
	PlayingBegin = 0x1000,
	/// <summary>已更新战斗计时。</summary>
	PlayingAfterTimers,
	/// <summary>已处理战斗动作。</summary>
	PlayingAfterActions,
	/// <summary>已更新位置。</summary>
	PlayingAfterPosition,
	/// <summary>已处理猎物判定。</summary>
	PlayingAfterPrey,
	/// <summary>即将检查地图边界。</summary>
	PlayingBeforeEdge,
	/// <summary>即将调整僵尸阴影参数。</summary>
	DrawShadowBeforeAdjust = 0x1100,
	/// <summary>即将绘制僵尸阴影图片。</summary>
	DrawShadowBeforeImage
};

/// <summary>
/// 提供僵尸事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。InitializeBegin 的类型来自传入参数，此时对象尚未初始化。</remarks>
struct ZombieEventContext
{
	/// <summary>当前触发的僵尸事件阶段。</summary>
	ZombieEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>僵尸当前尝试啃食的植物。</summary>
	Plant* mPlant = nullptr;
	/// <summary>本阶段的剩余伤害。此前已扣除的护具耐久不会恢复。</summary>
	int mDamage = 0;
	/// <summary>此次伤害的标志位组合。</summary>
	int mDamageFlags = 0;
	/// <summary>本次减速是否由冰冻引起。</summary>
	bool mIsIceTrap = false;
	/// <summary>初始化时传入的僵尸类型。</summary>
	ZombieType mZombieType = (ZombieType)-1;
	/// <summary>僵尸初始化时的行号。</summary>
	int mRow = -1;
	/// <summary>初始化时是否选择该僵尸的变体。</summary>
	bool mVariant = false;
	/// <summary>创建此僵尸的父僵尸，没有时为 nullptr。</summary>
	Zombie* mParent = nullptr;
	/// <summary>创建此僵尸时传入的来源波次。</summary>
	int mFromWave = 0;
	/// <summary>掉落物生成位置的横坐标。</summary>
	int mLootX = 0;
	/// <summary>掉落物生成位置的纵坐标。</summary>
	int mLootY = 0;
	/// <summary>当前阴影的位置和缩放，可在绘制图片前读取最终参数。</summary>
	ShadowDrawParams mShadow{};
};

/// <summary>
/// 掉落物事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>
/// 仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。
/// 接管初始化时需自行完成剩余初始化，末尾的旧 Initialize 回调不会补调。接管死亡时需处理对象清理。
/// </remarks>
enum class CoinEventStage
{
	/// <summary>准备初始化掉落物。</summary>
	InitializeBegin = 0x100,
	/// <summary>已确定掉落物的基础位置。</summary>
	InitializeAfterPlacement,
	/// <summary>准备应用掉落物运动方式。</summary>
	InitializeBeforeMotion,
	/// <summary>已应用掉落物运动方式。</summary>
	InitializeAfterMotion,
	/// <summary>即将处理掉落物的指示箭头。</summary>
	InitializeBeforeArrow,
	/// <summary>即将更新掉落物。</summary>
	UpdateBegin = 0x200,
	/// <summary>已处理掉落物的移动。</summary>
	UpdateAfterMotion,
	/// <summary>即将绘制掉落物。</summary>
	DrawBegin = 0x300,
	/// <summary>已处理掉落物的附件绘制。</summary>
	DrawAfterAttachment,
	/// <summary>即将销毁掉落物。</summary>
	DieBegin = 0x400,
	/// <summary>即将清理掉落物的附件。</summary>
	DieBeforeAttachment,
	/// <summary>收到收集请求。</summary>
	CollectBegin = 0x500,
	/// <summary>已完成收集条件检查。</summary>
	CollectAfterChecks,
	/// <summary>已标记为正在收集。</summary>
	CollectAfterMark,
	/// <summary>即将更新收集中的掉落物。</summary>
	UpdateCollectedBegin = 0x600,
	/// <summary>已计算收集目标位置，可读取 mTargetX 和 mTargetY。</summary>
	UpdateCollectedAfterTarget,
	/// <summary>掉落物即将结算。</summary>
	UpdateCollectedBeforeScore,
	/// <summary>进入掉落物结算流程。</summary>
	ScoreBegin = 0x700,
	/// <summary>已执行结算中的掉落物销毁操作。</summary>
	ScoreAfterDie
};

/// <summary>
/// 提供掉落物事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。InitializeBegin 的类型来自传入参数，此时对象尚未初始化。</remarks>
struct CoinEventContext
{
	/// <summary>当前触发的掉落物事件阶段。</summary>
	CoinEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>正在初始化或处理的掉落物类型。</summary>
	CoinType mCoinType = (CoinType)-1;
	/// <summary>本次掉落使用的运动方式。</summary>
	CoinMotion mMotion = (CoinMotion)0;
	/// <summary>掉落物的初始横坐标。</summary>
	int mX = 0;
	/// <summary>掉落物的初始纵坐标。</summary>
	int mY = 0;
	/// <summary>UpdateCollectedAfterTarget 阶段确定的收集目标横坐标。</summary>
	float mTargetX = 0.0f;
	/// <summary>UpdateCollectedAfterTarget 阶段确定的收集目标纵坐标。</summary>
	float mTargetY = 0.0f;
};

/// <summary>
/// 场地物品事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>
/// 仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。
/// 接管初始化时需自行完成剩余初始化，末尾的旧 Initialize 回调不会补调。接管死亡时需处理对象清理。
/// </remarks>
enum class GridItemEventStage
{
	/// <summary>准备初始化场地物品。</summary>
	InitializeBegin = 0x100,
	/// <summary>已确定场地物品的基础位置。</summary>
	InitializeAfterPlacement,
	/// <summary>即将更新场地物品。</summary>
	UpdateBegin = 0x200,
	/// <summary>已更新场地物品动画。</summary>
	UpdateAfterAnimation,
	/// <summary>已处理场地物品粒子效果。</summary>
	UpdateAfterParticles,
	/// <summary>即将绘制场地物品。</summary>
	DrawBegin = 0x300,
	/// <summary>已绘制场地物品动画。</summary>
	DrawAfterAnimation,
	/// <summary>即将销毁场地物品。</summary>
	DieBegin = 0x400,
	/// <summary>已处理动画清理。</summary>
	DieAfterAnimation,
	/// <summary>即将调整场地物品的阴影参数。</summary>
	DrawShadowBeforeAdjust = 0x500,
	/// <summary>即将绘制场地物品的阴影图片。</summary>
	DrawShadowBeforeImage
};

/// <summary>
/// 提供场地物品事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。InitializeBegin 的类型来自传入参数，此时对象尚未初始化。</remarks>
struct GridItemEventContext
{
	/// <summary>当前触发的场地物品事件阶段。</summary>
	GridItemEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>初始化时指定的场地物品类型。</summary>
	GridItemType mGridItemType = (GridItemType)-1;
	/// <summary>物品所在的格子列号。</summary>
	int mGridX = -1;
	/// <summary>物品所在的格子行号。</summary>
	int mGridY = -1;
	/// <summary>当前阴影的位置和缩放，可在绘制图片前读取最终参数。</summary>
	ShadowDrawParams mShadow{};
};

/// <summary>
/// 小推车事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>
/// 仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。
/// 接管初始化时需自行完成剩余初始化，末尾的旧 Initialize 回调不会补调。接管死亡时需处理对象清理。
/// </remarks>
enum class LawnMowerEventStage
{
	/// <summary>准备初始化小推车。原版入口尚未选型，显式指定类型时可从本阶段按类型监听。</summary>
	InitializeBegin = 0x100,
	/// <summary>已确定小推车位置。</summary>
	InitializeAfterPlacement,
	/// <summary>已执行小推车类型专用的初始化逻辑。</summary>
	InitializeAfterType,
	/// <summary>即将更新小推车。</summary>
	UpdateBegin = 0x200,
	/// <summary>即将检查碾压碰撞。</summary>
	UpdateBeforeCollision,
	/// <summary>即将移动小推车。</summary>
	UpdateBeforeMove,
	/// <summary>已完成小推车移动。</summary>
	UpdateAfterMove,
	/// <summary>即将更新小推车动画。</summary>
	UpdateBeforeAnimation,
	/// <summary>即将绘制小推车。</summary>
	DrawBegin = 0x300,
	/// <summary>已处理小推车阴影。</summary>
	DrawAfterShadow,
	/// <summary>即将销毁小推车。</summary>
	DieBegin = 0x400,
	/// <summary>即将处理小推车的替换。</summary>
	DieBeforeReplacement,
	/// <summary>即将启动小推车。</summary>
	StartBegin = 0x500,
	/// <summary>已处理启动音效。</summary>
	StartAfterSound,
	/// <summary>已记录本行的小推车启动信息。</summary>
	StartAfterRecord,
	/// <summary>即将调整小推车阴影参数。</summary>
	DrawShadowBeforeAdjust = 0x600,
	/// <summary>即将绘制小推车的阴影图片。</summary>
	DrawShadowBeforeImage
};

/// <summary>
/// 提供小推车事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。</remarks>
struct LawnMowerEventContext
{
	/// <summary>当前触发的小推车事件阶段。</summary>
	LawnMowerEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>放置小推车的行号。</summary>
	int mRow = -1;
	/// <summary>本次处理的小推车类型，原版尚未选型时可为 -1。</summary>
	LawnMowerType mMowerType = (LawnMowerType)-1;
	/// <summary>当前阴影的位置和缩放，可在绘制图片前读取最终参数。</summary>
	ShadowDrawParams mShadow{};
};

/// <summary>
/// 动画事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>
/// 仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。中断轨道处理会保留前面已处理的轨道，并结束本次调用。
/// 接管初始化时需自行完成剩余初始化，末尾的旧 Initialize 回调不会补调。接管死亡时需处理对象清理。
/// </remarks>
enum class ReanimationEventStage
{
	/// <summary>即将初始化动画。</summary>
	InitializeBegin = 0x100,
	/// <summary>已加载动画定义。</summary>
	InitializeAfterLoad,
	/// <summary>已准备动画轨道。</summary>
	InitializeAfterTracks,
	/// <summary>即将更新动画。</summary>
	UpdateBegin = 0x200,
	/// <summary>已推进动画时间。</summary>
	UpdateAfterTime,
	/// <summary>即将更新动画附件。</summary>
	UpdateBeforeAttachment,
	/// <summary>即将绘制动画。</summary>
	DrawBegin = 0x300,
	/// <summary>即将绘制当前轨道，接管后不再处理后续轨道。</summary>
	DrawBeforeTrack,
	/// <summary>即将绘制当前轨道的附件。</summary>
	DrawBeforeAttachment,
	/// <summary>即将销毁动画。</summary>
	DieBegin = 0x400,
	/// <summary>已将动画标记为死亡。</summary>
	DieAfterMark
};

/// <summary>
/// 提供动画事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。</remarks>
struct ReanimationEventContext
{
	/// <summary>当前触发的动画事件阶段。</summary>
	ReanimationEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>当前绘制的动画分组。</summary>
	int mRenderGroup = 0;
	/// <summary>按类型初始化时传入的动画编号。</summary>
	ReanimationType mReanimationType = (ReanimationType)-1;
	/// <summary>初始化动画的横坐标。</summary>
	float mX = 0;
	/// <summary>初始化动画的纵坐标。</summary>
	float mY = 0;
	/// <summary>本次动画定义。按定义初始化时从 Begin 起可用，按类型初始化时需等待加载。</summary>
	ReanimatorDefinition* mDefinition = nullptr;
	/// <summary>当前处理的轨道下标，-1 表示本阶段未指定轨道。</summary>
	int mTrackIndex = -1;
};

/// <summary>
/// 卡片事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。</remarks>
enum class SeedPacketEventStage
{
	/// <summary>即将更新卡片。</summary>
	UpdateBegin = 0x100,
	/// <summary>即将处理卡片冷却。</summary>
	UpdateBeforeCooldown,
	/// <summary>已处理卡片冷却。</summary>
	UpdateAfterCooldown,
	/// <summary>即将绘制卡片。</summary>
	DrawBegin = 0x200,
	/// <summary>即将绘制卡面。</summary>
	DrawBeforeFace,
	/// <summary>即将第二次绘制卡面。</summary>
	DrawBeforeSecondFace,
	/// <summary>开始判断能否拿起卡片，接管时采用 *mCanPickUp。</summary>
	CanPickUpBegin = 0x300,
	/// <summary>即将检查阳光费用。</summary>
	CanPickUpBeforeCost,
	/// <summary>即将检查使用卡片的前置条件。</summary>
	CanPickUpBeforeRequirements,
	/// <summary>收到卡片点击。</summary>
	MouseDownBegin = 0x400,
	/// <summary>已完成卡片点击条件检查。</summary>
	MouseDownAfterChecks,
	/// <summary>即将设置手持卡片状态。</summary>
	MouseDownBeforeCursor,
	/// <summary>已设置手持卡片状态。</summary>
	MouseDownAfterCursor,
	/// <summary>已处理拿卡音效。</summary>
	MouseDownAfterSound,
	/// <summary>准备触发卡片闪光。</summary>
	FlashBegin = 0x500,
	/// <summary>已完成闪光条件检查。</summary>
	FlashAfterChecks,
	/// <summary>即将处理闪光相关的教程逻辑。</summary>
	FlashBeforeTutorial,
	/// <summary>进入卡片使用后的处理流程。</summary>
	WasPlantedBegin = 0x600,
	/// <summary>即将移除已用卡片。</summary>
	WasPlantedBeforeRemove,
	/// <summary>即将统计卡片使用次数。</summary>
	WasPlantedBeforeCount,
	/// <summary>已统计卡片使用次数。</summary>
	WasPlantedAfterCount,
	/// <summary>开始查询卡片费用，接管时采用 *mValue。</summary>
	CostBegin = 0x700,
	/// <summary>已取得卡片基础费用。</summary>
	CostAfterBase,
	/// <summary>开始查询冷却时间，接管时采用 *mValue。</summary>
	RefreshBegin = 0x800,
	/// <summary>已取得卡片基础冷却时间。</summary>
	RefreshAfterBase
};

/// <summary>
/// 提供卡片事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。查询费用和冷却时可能没有卡片实例，此时 theSeedPacket 为 nullptr。</remarks>
struct SeedPacketEventContext
{
	/// <summary>当前触发的卡片事件阶段。</summary>
	SeedPacketEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>接管 CanPickUp 查询时用于返回是否可以拿起卡片的结果。</summary>
	bool* mCanPickUp = nullptr;
	/// <summary>查询费用或冷却时关联的场地，使用前检查是否为空。</summary>
	Board* mBoard = nullptr;
	/// <summary>当前查询的卡片类型。</summary>
	SeedType mSeedType = (SeedType)-1;
	/// <summary>模仿者卡片所模仿的植物类型。</summary>
	SeedType mImitaterType = (SeedType)-1;
	/// <summary>费用或冷却查询的可写结果。返回 true 接管查询时直接采用指向的值。</summary>
	int* mValue = nullptr;
};

struct MiniGameWave;

/// <summary>
/// 场地事件中可接管原版操作的阶段。
/// </summary>
/// <remarks>仅在原版执行到对应位置时触发。返回 true 请求接管本次操作的剩余部分，已经生效的操作不会回滚。</remarks>
enum class BoardEventStage
{
	/// <summary>即将更新场地。</summary>
	UpdateBegin = 0x100,
	/// <summary>已完成场上对象的更新。</summary>
	UpdateAfterObjects,
	/// <summary>即将处理自然阳光。</summary>
	UpdateBeforeSun,
	/// <summary>即将处理僵尸出场。</summary>
	UpdateBeforeZombies,
	/// <summary>即将处理冰道。</summary>
	UpdateBeforeIce,
	/// <summary>即将更新关卡进度。</summary>
	UpdateBeforeProgress,
	/// <summary>即将绘制场地。</summary>
	DrawBegin = 0x200,
	/// <summary>即将绘制场上对象。</summary>
	DrawBeforeObjects,
	/// <summary>已处理场上对象绘制。</summary>
	DrawAfterObjects,
	/// <summary>开始为一波选择僵尸。</summary>
	PickZombieWaveBegin = 0x300,
	/// <summary>已处理本波的数量计算。</summary>
	PickZombieWaveAfterCount,
	/// <summary>收到鼠标按下事件。</summary>
	MouseDownBegin = 0x400,
	/// <summary>已完成鼠标命中检测。</summary>
	MouseDownAfterHitTest,
	/// <summary>关卡已处理鼠标按下。</summary>
	MouseDownAfterChallenge,
	/// <summary>收到鼠标松开事件。</summary>
	MouseUpBegin = 0x500,
	/// <summary>控件已处理鼠标松开。</summary>
	MouseUpAfterWidget,
	/// <summary>关卡已处理鼠标松开。</summary>
	MouseUpAfterChallenge,
	/// <summary>收到鼠标移动事件。</summary>
	MouseMoveBegin = 0x600,
	/// <summary>即将交给关卡处理鼠标移动。</summary>
	MouseMoveBeforeChallenge,
	/// <summary>收到按键事件。</summary>
	KeyDownBegin = 0x700,
	/// <summary>已处理输入字符。</summary>
	KeyDownAfterTyping,
	/// <summary>即将增加阳光。</summary>
	AddSunMoneyBegin = 0x800,
	/// <summary>已完成阳光增量修正。</summary>
	AddSunMoneyAfterModifiers,
	/// <summary>开始检查格子是否允许种植。</summary>
	CanPlantAtBegin = 0x900,
	/// <summary>即将执行关卡专用的种植检查。</summary>
	CanPlantAtBeforeChallenge,
	/// <summary>即将初始化场地。</summary>
	InitializeBegin = 0xA00,
	/// <summary>已处理关卡背景。</summary>
	InitializeAfterBackground,
	/// <summary>已处理出怪波次。</summary>
	InitializeAfterWaves,
	/// <summary>即将初始化挑战逻辑。</summary>
	InitializeBeforeChallenge,
	/// <summary>已完成挑战逻辑初始化。</summary>
	InitializeAfterChallenge,
	/// <summary>即将开始关卡。</summary>
	StartLevelBegin = 0xB00,
	/// <summary>已处理挑战模式的开局逻辑。</summary>
	StartLevelAfterChallenge,
	/// <summary>即将开始播放关卡音乐。</summary>
	StartLevelBeforeMusic,
	/// <summary>即将生成本波僵尸。</summary>
	SpawnWaveBegin = 0xC00,
	/// <summary>已处理本波的挑战模式逻辑。</summary>
	SpawnWaveAfterChallenge,
	/// <summary>原版即将递增波次，mWave 仍为当前波次。</summary>
	SpawnWaveBeforeCount,
	/// <summary>开始处理种植操作，坐标为控件像素。</summary>
	PlantBegin = 0xD00,
	/// <summary>已完成种植检查，坐标为格子下标。</summary>
	PlantAfterChecks,
	/// <summary>即将计算种植费用。</summary>
	PlantBeforeCost,
	/// <summary>已扣除种植费用，接管不会退款。</summary>
	PlantAfterPayment,
	/// <summary>已创建植物，可读取 mPlant。</summary>
	PlantAfterCreation,
	/// <summary>已处理种植后的卡片使用逻辑。</summary>
	PlantAfterUse,
	/// <summary>开始选择本行的小推车类型。</summary>
	ChooseLawnMowerBegin = 0xE00,
	/// <summary>已处理类型修正，可通过 mMowerType 返回选定类型。</summary>
	ChooseLawnMowerAfterModifiers,
	/// <summary>开始编辑本波出怪列表。</summary>
	EditWaveBegin = 0xF00,
	/// <summary>小游戏已完成本波列表编辑。</summary>
	EditWaveAfterGame,
	/// <summary>准备切换卡槽页。</summary>
	ChangeSeedBankPageBegin = 0x1000,
	/// <summary>已完成卡槽页切换。</summary>
	ChangeSeedBankPageAfterChange,
	/// <summary>收到滚轮输入。</summary>
	MouseWheelBegin = 0x1100,
	/// <summary>即将把滚轮输入交给地图。</summary>
	MouseWheelBeforeMap,
	/// <summary>工具按下时提供界面像素坐标。接管时可自行调用 ClearCursor。</summary>
	ToolBegin = 0x1200,
	/// <summary>已完成工具命中检测，命中植物时提供格子坐标。</summary>
	ToolAfterHitTest,
	/// <summary>即将使用铲子。</summary>
	ToolBeforeShovel,
	/// <summary>已处理铲子音效。</summary>
	ToolAfterSound,
	/// <summary>已执行铲除操作。</summary>
	ToolAfterShovel,
	/// <summary>即将执行工具相关的教程逻辑。</summary>
	ToolBeforeTutorial,
	/// <summary>即将清除手持工具。</summary>
	ToolBeforeClear,
	/// <summary>已处理自定义工具操作。</summary>
	ToolAfterCustom
};

/// <summary>
/// 提供场地事件当前阶段的输入和结果。
/// </summary>
/// <remarks>只读取当前阶段提供的字段。上下文和其中的输出指针仅在本次回调期间有效。</remarks>
struct BoardEventContext
{
	/// <summary>当前触发的场地事件阶段。</summary>
	BoardEventStage mStage;
	/// <summary>当前绘制使用的图形上下文，非绘制阶段通常为 nullptr。</summary>
	Sexy::Graphics* mGraphics = nullptr;
	/// <summary>鼠标和 PlantBegin 阶段的控件横坐标。后续种植阶段和 CanPlantAt 中为格子列号。</summary>
	int mX = 0;
	/// <summary>鼠标和 PlantBegin 阶段的控件纵坐标。后续种植阶段和 CanPlantAt 中为格子行号，选择小推车时为目标行。</summary>
	int mY = 0;
	/// <summary>鼠标事件携带的点击计数。</summary>
	int mClickCount = 0;
	/// <summary>本次按下的键码。</summary>
	int mKey = 0;
	/// <summary>本次 AddSunMoney 增加的阳光数，在修正阶段后可读取调整结果。</summary>
	int mSunMoney = 0;
	/// <summary>本次种植或工具操作关联的植物类型。</summary>
	SeedType mSeedType = (SeedType)-1;
	/// <summary>CanPlantAt 的可写种植判定结果，允许种植时为 PLANTING_OK。</summary>
	PlantingReason* mReason = nullptr;
	/// <summary>鼠标或工具操作的命中信息，尚未命中时可为 nullptr。</summary>
	HitResult* mHit = nullptr;
	/// <summary>当前波次，从 0 开始。SpawnWaveBeforeCount 在原版递增波次前触发。</summary>
	int mWave = -1;
	/// <summary>编辑波次时可修改的僵尸列表。</summary>
	MiniGameWave* mZombies = nullptr;
	/// <summary>刚创建的植物或工具命中的植物，未提供时为 nullptr。</summary>
	Plant* mPlant = nullptr;
	/// <summary>当前正在选择类型的小推车。</summary>
	LawnMower* mMower = nullptr;
	/// <summary>选择小推车类型时的可写结果。接管后采用有效的类型编号。</summary>
	LawnMowerType* mMowerType = nullptr;
	/// <summary>正在切换页面的卡槽栏。</summary>
	SeedBank* mSeedBank = nullptr;
	/// <summary>切换前的卡槽页码，从 0 开始。</summary>
	int mOldPage = -1;
	/// <summary>目标卡槽页码，从 0 开始。</summary>
	int mNewPage = -1;
	/// <summary>本次滚轮操作的滚动量。</summary>
	int mWheelDelta = 0;
	/// <summary>本次工具操作的光标类型。</summary>
	CursorType mCursorType = (CursorType)-1;
};
