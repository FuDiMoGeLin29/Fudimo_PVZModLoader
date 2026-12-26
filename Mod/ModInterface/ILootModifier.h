#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ZombieLoot.h"

class Zombie;

class ILootModifier : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
	virtual void ModifyLoot(Zombie* theZombie, ZombieLoot& theLoot) = 0;
};
