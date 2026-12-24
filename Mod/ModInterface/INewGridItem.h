#pragma once
#include "Internal/ModInterface.h"
#include "Internal/GridItemDefinition.h"
#include "IExtraClass.h"
#include "../PVZ/GridItem.h"

namespace Sexy
{
	class Graphics;
}

class INewGridItem : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 3;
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
};
