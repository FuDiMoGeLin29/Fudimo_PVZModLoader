#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/ColorOverrider.h"

#include "../PVZ/SexyAppFramework/Color.h"
#include "../PVZ/SexyAppFramework/SexyMatrix.h"
#include "../PVZ/SexyAppFramework/SexyVector.h"
#include "../PVZ/Lawn/Plant.h"
#include "../PVZ/Lawn/Projectile.h"
#include "../PVZ/Lawn/Zombie.h"
#include "IExtraClass.h"
#include "IAlmanacDemo.h"

namespace Sexy { class Image; }

/// <summary>
/// 定义新增植物的数据和运行时行为。
/// </summary>
/// <remarks>通过 IObjectRegistry::RegisterNewPlant 注册，每个接口实例对应一种类型。</remarks>
class INewPlant : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 7;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 7。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 提供新增植物的定义表数据。
	/// </summary>
	/// <returns>用于建表的 PlantDefinition，包含花费、冷却和动画等参数。</returns>
	virtual PlantDefinition GetPlantDef() = 0;
	/// <summary>
	/// 控制是否把此类型加入选卡列表。
	/// </summary>
	/// <returns>返回 true 时列入候选卡，返回 false 时隐藏。</returns>
	virtual bool IsShowInSeedPacket() { return true; };
	/// <summary>
	/// 调整当前武器能命中的目标范围。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="thePlantWeapon">本次攻击使用的植物武器。</param>
	/// <param name="theDamageFlags">可读写的伤害范围标志位组合。</param>
	virtual void GetDamageRangeFlags(Plant* thePlant, IExtraClass* theIExtraClass, PlantWeapon thePlantWeapon, _Out_ int& theDamageFlags) {};
	/// <summary>
	/// 在植物初始化时设置实例状态。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Initialize(Plant* thePlant, IExtraClass* theIExtraClass) {};
	/// <summary>
	/// 处理植物本帧的能力逻辑。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void UpdateAbilities(Plant* thePlant, IExtraClass* theIExtraClass) {};
	/// <summary>
	/// 处理植物本次发射。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theTargetZombie">当前瞄准的僵尸，无指定目标时可为 nullptr。</param>
	/// <param name="theRow">射击目标所在行，从 0 开始。</param>
	/// <param name="thePlantWeapon">本次攻击使用的植物武器。</param>
	/// <returns>返回 true 接管发射并跳过剩余的原版发射流程，返回 false 继续处理。</returns>
	/// <remarks>只需替换发射物时可使用 GetFireProjectileType。</remarks>
	virtual bool OnFire(Plant* thePlant, IExtraClass* theIExtraClass, Zombie* theTargetZombie, int theRow, PlantWeapon thePlantWeapon) { return false; };
	/// <summary>
	/// 指定此植物按标准发射流程生成的子弹。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <returns>要发射的 ProjectileType，默认及无效类型均按普通豌豆处理。</returns>
	virtual ProjectileType GetFireProjectileType(Plant* thePlant, IExtraClass* theIExtraClass) { return PROJECTILE_PEA; };
	/// <summary>
	/// 绘制前调整植物的颜色、叠加效果和滤镜。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theColorOverride">用于设置颜色、叠加色等绘制选项的对象。</param>
	virtual void OverrideColor(Plant* thePlant, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) {};
	/// <summary>
	/// 绘制前调整植物的变换矩阵。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theMatrix">供本次绘制读写的变换矩阵。</param>
	virtual void OverrideReanimMatrix(Plant* thePlant, IExtraClass* theIExtraClass, Sexy::SexyTransform2D& theMatrix) {};
private:
	/// <summary>
	/// 保留旧版植物接口的虚表位置。
	/// </summary>
	/// <remarks>旧参数依次为植物、附加数据接口和位置向量。加载器不会调用此槽位。</remarks>
	virtual void ReservedPlantSlot(Plant*, IExtraClass*, Sexy::SexyVector2&) {}
public:
	/// <summary>
	/// 调整植物当前武器的攻击判定矩形。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="thePlantWeapon">本次攻击使用的植物武器。</param>
	/// <param name="theAttackRect">供本次目标检测使用的矩形，可直接修改。</param>
	virtual void GetPlantAttackRect(Plant* thePlant, IExtraClass* theIExtraClass, PlantWeapon thePlantWeapon, _Out_ Sexy::Rect& theAttackRect) {};

	/// <summary>
	/// 在植物更新时处理本帧逻辑。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Update(Plant* thePlant, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在植物绘制时添加自定义内容。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(Plant* thePlant, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	/// <summary>
	/// 在植物被移除时处理实例清理。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Die(Plant* thePlant, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 处理植物被压扁时的状态变化。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Squish(Plant* thePlant, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 处理植物的特殊能力。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <returns>返回 true 接管本次特殊能力，返回 false 继续原版处理。</returns>
	virtual bool DoSpecial(Plant* thePlant, IExtraClass* theIExtraClass) { return false; }
	/// <summary>
	/// 处理植物的睡眠状态切换。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theIsAsleep">目标睡眠状态，true 表示入睡，false 表示唤醒。</param>
	virtual void SetSleeping(Plant* thePlant, IExtraClass* theIExtraClass, bool theIsAsleep) {}
	/// <summary>
	/// 在生产类植物更新产出时执行附加逻辑。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void UpdateProductionPlant(Plant* thePlant, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在植物更新射击状态时执行附加逻辑。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void UpdateShooting(Plant* thePlant, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 提供此植物类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，返回 nullptr 时按同类对象的注册顺序识别。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() { return nullptr; }

	/// <summary>
	/// 首次生成植物缓存帧时提供自定义图片。
	/// </summary>
	/// <param name="theType">要缓存的植物类型。</param>
	/// <param name="theVariation">本次绘制的植物外观类型。</param>
	/// <returns>由 Mod 或资源管理器持有的图片，返回 nullptr 使用默认绘制。</returns>
	/// <remarks>框架复制一帧到游戏缓存。按类型和外观分别缓存，默认画布 120×120，左上偏移 (-20, -20)。</remarks>
	virtual Sexy::Image* GetCachedImage(SeedType theType, DrawVariation theVariation) { return nullptr; }

	/// <summary>
	/// 调整植物阴影的位置、大小和宽高比。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theOffsetX">可改写的水平偏移，单位为像素。</param>
	/// <param name="theOffsetY">可改写的垂直偏移，单位为像素。</param>
	/// <param name="theScale">同时作用于宽度和高度的缩放倍数。</param>
	/// <param name="theStretch">仅作用于宽度的附加拉伸倍数。</param>
	/// <remarks>偏移相对于植物的绘制起点。阴影宽度乘以 theScale × theStretch，高度乘以 theScale。</remarks>
	virtual void OverrideShadowOffsetAndScaleAndStretch(Plant* thePlant, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	/// <summary>
	/// 在图鉴选中植物时配置特性演示。
	/// </summary>
	/// <param name="theType">当前选中的植物类型。</param>
	/// <param name="theDemo">当前图鉴条目的演示配置接口。</param>
	/// <remarks>未指定演示地图时不显示演示入口。</remarks>
	virtual void ConfigureAlmanacDemo(SeedType theType, IAlmanacDemo* theDemo) {}

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 7;
	/// <summary>
	/// 在植物操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnPlantStage(Plant* thePlant, IExtraClass* theIExtraClass, const PlantEventContext& theEvent) { return false; }
};
