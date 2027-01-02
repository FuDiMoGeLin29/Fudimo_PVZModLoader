#pragma once

/// <summary>
/// 选择要注册或查询的对象类别，各类使用独立的编号表。
/// </summary>
/// <remarks>类型编号只在本次运行中有效，跨存档引用请使用 ModId:TypeId。</remarks>
enum class ModType : int
{
	/// <summary>植物。</summary>
	Plant,
	/// <summary>特殊卡片。</summary>
	SpecialSeedCard,
	/// <summary>子弹。</summary>
	Projectile,
	/// <summary>僵尸。</summary>
	Zombie,
	/// <summary>动画。</summary>
	Reanimation,
	/// <summary>小推车。</summary>
	LawnMower,
	/// <summary>掉落物。</summary>
	Coin,
	/// <summary>场地物品。</summary>
	GridItem,
	/// <summary>背景。</summary>
	Background,
	/// <summary>光标。</summary>
	Cursor,
	/// <summary>游戏模式，含新增小游戏。</summary>
	GameMode,
	/// <summary>粒子效果。</summary>
	Particle,
	/// <summary>拖尾。</summary>
	Trail,
	/// <summary>格子地形。</summary>
	GridSquare,
	/// <summary>行类型。</summary>
	PlantRow,
	/// <summary>商店页面。</summary>
	StorePage,
	/// <summary>商店商品。</summary>
	StoreItem,
	/// <summary>独立的场上对象。</summary>
	GameObject,
	/// <summary>花园类型。</summary>
	Garden,
	/// <summary>关卡消息样式。</summary>
	MessageStyle,
	/// <summary>操作提示。</summary>
	Advice,
	/// <summary>僵尸头盔。</summary>
	Helm,
	/// <summary>僵尸护盾。</summary>
	Shield,
	/// <summary>磁力菇吸附物。</summary>
	MagnetItem,
	/// <summary>子弹运动方式。</summary>
	ProjectileMotion,
	/// <summary>掉落物运动方式。</summary>
	CoinMotion,
	/// <summary>附件效果。</summary>
	AttachEffect,
	/// <summary>图像滤镜。</summary>
	FilterEffect,
	/// <summary>绘制变体。</summary>
	DrawVariation,
	/// <summary>砸罐子中的罐内物品。</summary>
	ScaryPot,
	/// <summary>盆栽需求。</summary>
	PottedPlantNeed,
	/// <summary>图鉴页面。</summary>
	AlmanacPage,
	/// <summary>关卡奖励。</summary>
	Award,
	/// <summary>对话框。</summary>
	Dialog,
	/// <summary>独立选关页。</summary>
	ChallengePage,
	/// <summary>粒子发射器。</summary>
	Emitter,
	/// <summary>粒子场。</summary>
	ParticleField,
	/// <summary>插值曲线。</summary>
	Curve,
	/// <summary>花园工具。</summary>
	ZenTool,
	/// <summary>拒绝种植的原因。</summary>
	PlantingReason,
	/// <summary>水面效果。</summary>
	PoolEffect,
	/// <summary>关卡过场。</summary>
	CutScene,
	/// <summary>独立的全屏场景。</summary>
	GameScene,
	/// <summary>加入场地绘制队列的自定义绘制项。</summary>
	RenderItem,
	/// <summary>音乐曲目。</summary>
	Music,
	/// <summary>组合音效。</summary>
	Foley,
	/// <summary>普通音效。</summary>
	Sound,
	/// <summary>戴夫对话或教程。</summary>
	CrazyDaveDialog,
	/// <summary>对象类别总数，不能用作实际类型。</summary>
	Count
};

/// <summary>
/// 事件回调优先级，同优先级按注册顺序执行。
/// </summary>
/// <remarks>依赖项先于依赖它的 Mod 注册。</remarks>
enum class EventPriority : int
{
	/// <summary>最高优先级，最先执行。</summary>
	Highest,
	/// <summary>高于普通优先级。</summary>
	High,
	/// <summary>默认优先级。</summary>
	Normal,
	/// <summary>低于普通优先级。</summary>
	Low,
	/// <summary>最低优先级，最后执行。</summary>
	Lowest
};

/// <summary>
/// 选择要查询附加能力接口的对象类别。
/// </summary>
/// <remarks>仅在目标有效期间查询。释放对象或读取存档后必须重新获取接口。</remarks>
enum class CapabilityTarget : int
{
	/// <summary>当前场地。</summary>
	Board,
	/// <summary>植物实例。</summary>
	Plant,
	/// <summary>僵尸实例。</summary>
	Zombie,
	/// <summary>子弹实例。</summary>
	Projectile,
	/// <summary>动画实例。</summary>
	Reanimation,
	/// <summary>小推车实例。</summary>
	LawnMower,
	/// <summary>掉落物实例。</summary>
	Coin,
	/// <summary>场地物品实例。</summary>
	GridItem,
	/// <summary>玩家档案。</summary>
	Player,
	/// <summary>卡片实例。</summary>
	SeedPacket,
	/// <summary>粒子系统实例。</summary>
	ParticleSystem,
	/// <summary>粒子发射器实例。</summary>
	ParticleEmitter,
	/// <summary>单个粒子。</summary>
	Particle,
	/// <summary>拖尾实例。</summary>
	Trail,
	/// <summary>附件实例。</summary>
	Attachment,
	/// <summary>商店界面。</summary>
	StoreScreen,
	/// <summary>独立场上对象。</summary>
	GameObject,
	/// <summary>花园实例。</summary>
	ZenGarden,
	/// <summary>盆栽实例。</summary>
	PottedPlant,
	/// <summary>关卡消息控件。</summary>
	MessageWidget,
	/// <summary>磁力菇吸附物。</summary>
	MagnetItem,
	/// <summary>附件中的单个效果。</summary>
	AttachEffect,
	/// <summary>图鉴界面。</summary>
	AlmanacDialog,
	/// <summary>奖励界面。</summary>
	AwardScreen,
	/// <summary>对话框。</summary>
	Dialog,
	/// <summary>能力目标类别总数，不能用作实际目标。</summary>
	TargetCount
};

/// <summary>
/// 发布自定义事件的结果。
/// </summary>
/// <remarks>递归发布同名事件、从其他线程发布或参数无效时返回 Invalid。</remarks>
enum class ModEventResult : int
{
	/// <summary>事件分发完成，允许继续。</summary>
	Continue,
	/// <summary>事件已被取消。</summary>
	Cancelled,
	/// <summary>事件未能正常发布。</summary>
	Invalid
};
