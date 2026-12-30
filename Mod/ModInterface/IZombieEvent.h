#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "IExtraClass.h"
#include "IAlmanacDemo.h"
#include "../PVZ/Lawn/Zombie.h"

namespace Sexy
{
	class Graphics;
}

class Plant;

class IZombieEvent : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 5;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回指定事件的僵尸类型，-1 表示所有类型
	virtual int getZombieType() { return -1; }
	virtual void Update(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	virtual void Draw(Zombie* theZombie, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void Die(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	virtual void Initialize(Zombie* theZombie, IExtraClass* theIExtraClass) {}

	//版本 2。以下返回 bool 的事件返回 true 时跳过该次原版操作。
	virtual void TakeDamage(Zombie* theZombie, IExtraClass* theIExtraClass, int& theDamage, unsigned int& theDamageFlags) {}
	virtual bool EatPlant(Zombie* theZombie, IExtraClass* theIExtraClass, Plant* thePlant) { return false; }
	virtual void StartEating(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	virtual void StopEating(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	virtual void UpdateActions(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	virtual bool ApplyChill(Zombie* theZombie, IExtraClass* theIExtraClass, bool theIsIceTrap) { return false; }
	virtual void HitIceTrap(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	virtual void ApplyButter(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	virtual void RemoveColdEffects(Zombie* theZombie, IExtraClass* theIExtraClass) {}
	virtual bool DropLoot(Zombie* theZombie, IExtraClass* theIExtraClass) { return false; }
	virtual void DieWithLoot(Zombie* theZombie, IExtraClass* theIExtraClass) {}

	// v3。阴影偏移相对僵尸绘制起点，包含陆地或水面高度。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(Zombie* theZombie, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	// v4。选中图鉴条目时配置特性展示。可补充或替换已有布置。
	virtual void ConfigureAlmanacDemo(ZombieType theType, IAlmanacDemo* theDemo) {}

	// v5。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 5;
	virtual bool OnZombieStage(Zombie* theZombie, IExtraClass* theIExtraClass, const ZombieEventContext& theEvent) { return false; }
};
