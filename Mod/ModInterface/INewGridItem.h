#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/GridItemDefinition.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/GridItem.h"

namespace Sexy
{
	class Graphics;
}

class INewGridItem : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 5;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual void Update(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	virtual void Draw(GridItem* theGridItem, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void Die(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	virtual void Initialize(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	//同一个 Mod 的同类对象内保持唯一。未指定时沿用该类在 Mod 内的注册顺序。
	virtual const char* GetTypeId() { return nullptr; }
	// 类型参数，返回的轨道名应在 Mod 运行期间保持有效。
	virtual GridItemDefinition GetGridItemDefinition() { return {}; }

	// v4。阴影偏移相对罐子左上角或新增物品的 mPosX、mPosY。新增物品默认缩放为 0。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(GridItem* theGridItem, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	// v5。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 5;
	virtual bool OnGridItemStage(GridItem* theGridItem, IExtraClass* theIExtraClass, const GridItemEventContext& theEvent) { return false; }
};
