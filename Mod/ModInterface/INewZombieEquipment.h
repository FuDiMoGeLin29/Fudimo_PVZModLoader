#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Plant.h"

/// <summary>
/// 为僵尸头盔和护盾提供共同的装备行为。
/// </summary>
/// <remarks>一种装备对应一个接口实例。头盔和护盾分别使用各自的原版耐久字段。</remarks>
class INewZombieEquipment : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此僵尸装备类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 装备前为当前僵尸计算装备耐久。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <returns>同时写入当前耐久和最大耐久的正整数，返回 0 或负数时取消装备。</returns>
	virtual int GetHealth(Zombie* theZombie) = 0;
	/// <summary>
	/// 装备类型及耐久写入僵尸后初始化附加状态。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	virtual void Initialize(Zombie* theZombie) {}
	/// <summary>
	/// 更新僵尸当前佩戴的装备。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	virtual void Update(Zombie* theZombie) {}
	/// <summary>
	/// 在僵尸主体之后、冰块和黄油之前绘制装备。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <param name="thePosition">本帧的僵尸绘制位置，与 Zombie::Draw 使用相同的坐标系。</param>
	virtual void Draw(Zombie* theZombie, Sexy::Graphics* g, const ZombieDrawPosition& thePosition) {}
	/// <summary>
	/// 原版判断穿盾等伤害标志后，调整装备承受的伤害。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theDamage">可改写的伤害值，负数按 0 处理。</param>
	/// <param name="theDamageFlags">本次伤害使用的标志位组合。</param>
	/// <remarks>后续扣血、伤害溢出和破损由原版处理。</remarks>
	virtual void TakeDamage(Zombie* theZombie, int& theDamage, unsigned int theDamageFlags) {}
	/// <summary>
	/// 根据当前装备和破损程度选择磁力菇吸走的物品。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <returns>原版或新增的吸附物类型。默认返回 MAGNET_ITEM_NONE，表示无法吸走。</returns>
	virtual MagnetItemType GetMagnetItem(Zombie* theZombie) { return MAGNET_ITEM_NONE; }
	/// <summary>
	/// 装备槽和耐久清空后处理装备脱落。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theDamageFlags">本次伤害使用的标志位组合。</param>
	/// <param name="theItem">被吸走时指向磁力菇持有的物品，其他情况为 nullptr。</param>
	/// <remarks>此时可以重新装备。</remarks>
	virtual void Dropped(Zombie* theZombie, unsigned int theDamageFlags, MagnetItem* theItem) {}
};

/// <summary>
/// 定义使用头盔耐久字段的僵尸装备。
/// </summary>
/// <remarks>通过 RegisterNewHelm 登记，具体行为由 INewZombieEquipment 的回调实现。</remarks>
class INewHelm : public INewZombieEquipment {};
/// <summary>
/// 定义使用护盾耐久字段的僵尸装备。
/// </summary>
/// <remarks>通过 RegisterNewShield 登记，具体行为由 INewZombieEquipment 的回调实现。</remarks>
class INewShield : public INewZombieEquipment {};
