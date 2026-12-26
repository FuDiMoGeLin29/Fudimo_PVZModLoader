#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Plant.h"

// 头盔和护盾分别使用原版两组血量字段。每个接口实例代表一种装备。
class INewZombieEquipment : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual int GetHealth(Zombie* theZombie) = 0;
	virtual void Initialize(Zombie* theZombie) {}
	virtual void Update(Zombie* theZombie) {}
	// 绘制在僵尸主体前，冰块和黄油后绘制。坐标系与 Zombie::Draw 一致。
	virtual void Draw(Zombie* theZombie, Sexy::Graphics* g, const ZombieDrawPosition& thePosition) {}
	// 原版已判断穿盾等伤害标志，修改后的非负伤害仍走原版扣血、溢出和破损流程。
	virtual void TakeDamage(Zombie* theZombie, int& theDamage, unsigned int theDamageFlags) {}
	// 默认不能吸走。可指定原版或新增的吸附物，按破损程度选择外观。
	virtual MagnetItemType GetMagnetItem(Zombie* theZombie) { return MAGNET_ITEM_NONE; }
	// 此时槽位已清空。被吸走时 theItem 指向磁力菇持有的对象，其他情况为空。
	virtual void Dropped(Zombie* theZombie, unsigned int theDamageFlags, MagnetItem* theItem) {}
};

class INewHelm : public INewZombieEquipment {};
class INewShield : public INewZombieEquipment {};
