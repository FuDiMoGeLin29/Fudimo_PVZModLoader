#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Zombie.h"

#include "IExtraClass.h"

class Plant;

class INewZombie : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 3;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 返回僵尸定义，mZombieType 填写作为模板的原版僵尸类型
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
};
