#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "../PVZ/Lawn/Zombie.h"

#include "IExtraClass.h"
#include "IAlmanacDemo.h"

class Plant;

namespace Sexy { class Image; }

class INewZombie : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 7;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 返回僵尸定义。加载器建表时将注册编号写入 mZombieType。
	/// </summary>
	virtual ZombieDefinition GetZombieDefinition() = 0;
	virtual bool IsShownInAlmanac() { return true; }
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
	//同一个 Mod 的同类对象内保持唯一。未指定时沿用该类在 Mod 内的注册顺序。
	virtual const char* GetTypeId() { return nullptr; }

	// v4：首次生成缓存帧时调用。僵尸，默认画布 200x210。
	// 返回的图片由 Mod 或资源管理器持有，加载器复制一帧放入游戏缓存。nullptr 使用默认绘制。
	virtual Sexy::Image* GetCachedImage(ZombieType theType) { return nullptr; }

	// v5。阴影偏移相对僵尸绘制起点，包含陆地或水面高度。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(Zombie* theZombie, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	// v6。选中图鉴条目时配置特性展示。不指定地图则不显示入口。
	virtual void ConfigureAlmanacDemo(ZombieType theType, IAlmanacDemo* theDemo) {}

	// v7。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 7;
	virtual bool OnZombieStage(Zombie* theZombie, IExtraClass* theIExtraClass, const ZombieEventContext& theEvent) { return false; }
};
