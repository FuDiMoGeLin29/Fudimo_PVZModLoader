#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/GridItem.h"

class IExtraClass;

// 容器仍是 GRIDITEM_SCARY_POT。mGridItemState 选择问号、叶子或僵尸罐外壳，mScaryPotType 决定内容。
class INewScaryPot : public ModInterface
{
public:
	int GetVTableVersion() override { return 2; }
	virtual const char* GetTypeId() = 0;
	// 透视时由原版在罐子内层和半透明前盖之间调用，坐标为罐子左上角。
	virtual void DrawContent(GridItem* thePot, Sexy::Graphics* g, int theX, int theY) {}
	// 坐标为格子左上角。框架随后执行原版破罐、通关检查、音效和碎片，勿再次销毁罐子。
	virtual void Open(GridItem* thePot, int theX, int theY) = 0;

	// v2。阴影偏移相对罐子左上角，共用场地物品的阴影。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(GridItem* thePot, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}
};
