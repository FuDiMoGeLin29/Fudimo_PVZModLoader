#pragma once
#include "Internal/ModInterface.h"
#include "IExtraClass.h"
#include "../PVZ/GridItem.h"

namespace Sexy
{
	class Graphics;
}

class IGridItemEvent : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回指定事件的场地物品类型，-1 表示所有类型
	virtual int getGridItemType() { return -1; }
	virtual void Update(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	virtual void Draw(GridItem* theGridItem, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void Die(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	virtual void Initialize(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
};
