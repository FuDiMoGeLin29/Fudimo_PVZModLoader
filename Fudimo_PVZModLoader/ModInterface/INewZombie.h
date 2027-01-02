#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "../PVZ/Lawn/Zombie.h"

#include "IExtraClass.h"
#include "IAlmanacDemo.h"

class Plant;

namespace Sexy { class Image; }

/// <summary>
/// 定义新增僵尸的数据和运行时行为。
/// </summary>
/// <remarks>通过 IObjectRegistry::RegisterNewZombie 注册，每个接口实例对应一种类型。</remarks>
class INewZombie : public ModInterface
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
	/// 提供新增僵尸的定义表数据。
	/// </summary>
	/// <returns>用于建表的 ZombieDefinition，加载器会将注册编号写入 mZombieType。</returns>
	virtual ZombieDefinition GetZombieDefinition() = 0;
	/// <summary>
	/// 控制是否将此僵尸列入图鉴。
	/// </summary>
	/// <returns>返回 true 时列入图鉴，返回 false 时隐藏。</returns>
	virtual bool IsShownInAlmanac() { return true; }
	/// <summary>
	/// 在僵尸更新时处理本帧逻辑。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Update(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在僵尸绘制时添加自定义内容。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(Zombie* theZombie, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	/// <summary>
	/// 在僵尸被移除时处理实例清理。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Die(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在僵尸初始化时设置实例状态。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Initialize(Zombie* theZombie, IExtraClass* theIExtraClass) {}

	/// <summary>
	/// 在扣血前调整僵尸受到的伤害及其标志。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theDamage">准备结算的伤害量，可直接修改。</param>
	/// <param name="theDamageFlags">可改写的伤害标志位组合。</param>
	virtual void TakeDamage(Zombie* theZombie, IExtraClass* theIExtraClass, int& theDamage, unsigned int& theDamageFlags) {}
	/// <summary>
	/// 处理僵尸本次对植物的啃食。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="thePlant">本次啃食的目标植物。</param>
	/// <returns>返回 true 跳过原版啃食，返回 false 继续处理。</returns>
	virtual bool EatPlant(Zombie* theZombie, IExtraClass* theIExtraClass, Plant* thePlant) { return false; }
	/// <summary>
	/// 处理僵尸进入啃食状态时的逻辑。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void StartEating(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 处理僵尸退出啃食状态时的逻辑。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void StopEating(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在僵尸更新行动时执行附加逻辑。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void UpdateActions(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 处理僵尸受到的减速效果。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theIsIceTrap">本次减速是否由冰冻陷阱引起。</param>
	/// <returns>返回 true 跳过原版减速，返回 false 继续处理。</returns>
	virtual bool ApplyChill(Zombie* theZombie, IExtraClass* theIExtraClass, bool theIsIceTrap) { return false; }
	/// <summary>
	/// 处理僵尸受到冰冻陷阱影响时的逻辑。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void HitIceTrap(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 处理僵尸被黄油固定时的逻辑。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void ApplyButter(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 处理僵尸解除冰冻或减速效果时的逻辑。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void RemoveColdEffects(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 决定是否执行本次僵尸掉落。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <returns>返回 true 接管掉落，返回 false 继续原版掉落。</returns>
	virtual bool DropLoot(Zombie* theZombie, IExtraClass* theIExtraClass) { return false; }
	/// <summary>
	/// 处理会触发掉落结算的僵尸死亡流程。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <remarks>如需单独阻止掉落，请使用 DropLoot。</remarks>
	virtual void DieWithLoot(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 提供此僵尸类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，返回 nullptr 时按同类对象的注册顺序识别。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() { return nullptr; }

	/// <summary>
	/// 首次生成僵尸缓存帧时提供自定义图片。
	/// </summary>
	/// <param name="theType">要缓存的僵尸类型。</param>
	/// <returns>由 Mod 或资源管理器持有的图片，返回 nullptr 使用默认绘制。</returns>
	/// <remarks>框架复制一帧到游戏缓存。默认画布 200×210。</remarks>
	virtual Sexy::Image* GetCachedImage(ZombieType theType) { return nullptr; }

	/// <summary>
	/// 调整僵尸阴影的位置、大小和宽高比。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theOffsetX">可改写的水平偏移，单位为像素。</param>
	/// <param name="theOffsetY">可改写的垂直偏移，单位为像素。</param>
	/// <param name="theScale">同时作用于宽度和高度的缩放倍数。</param>
	/// <param name="theStretch">仅作用于宽度的附加拉伸倍数。</param>
	/// <remarks>偏移相对于已计入陆地或水面高度的僵尸绘制起点。阴影宽度乘以 theScale × theStretch，高度乘以 theScale。</remarks>
	virtual void OverrideShadowOffsetAndScaleAndStretch(Zombie* theZombie, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	/// <summary>
	/// 在图鉴选中僵尸时配置特性演示。
	/// </summary>
	/// <param name="theType">当前选中的僵尸类型。</param>
	/// <param name="theDemo">当前图鉴条目的演示配置接口。</param>
	/// <remarks>未指定演示地图时不显示演示入口。</remarks>
	virtual void ConfigureAlmanacDemo(ZombieType theType, IAlmanacDemo* theDemo) {}

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 7;
	/// <summary>
	/// 在僵尸操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnZombieStage(Zombie* theZombie, IExtraClass* theIExtraClass, const ZombieEventContext& theEvent) { return false; }
};
