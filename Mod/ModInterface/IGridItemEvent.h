#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/GridItem.h"

namespace Sexy
{
	class Graphics;
}

class IGridItemEvent : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 3;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回指定事件的场地物品类型，-1 表示所有类型
	virtual int getGridItemType() { return -1; }
	virtual void Update(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	virtual void Draw(GridItem* theGridItem, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void Die(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	virtual void Initialize(GridItem* theGridItem, IExtraClass* theIExtraClass) {}

	// v2。阴影偏移相对罐子左上角或新增物品的 mPosX、mPosY。新增物品默认缩放为 0。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(GridItem* theGridItem, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	// v3。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 3;
	virtual bool OnGridItemStage(GridItem* theGridItem, IExtraClass* theIExtraClass, const GridItemEventContext& theEvent) { return false; }
};
