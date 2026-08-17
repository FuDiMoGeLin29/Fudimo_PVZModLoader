#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ColorOverrider.h"

#include "../PVZ/Color.h"
#include "../PVZ/SexyMatrix.h"
#include "../PVZ/SexyVector.h"
#include "../PVZ/Plant.h"
#include "../PVZ/Projectile.h"
#include "../PVZ/Zombie.h"
#include "IExtraClass.h"

class INewPlant : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//Version 1
	virtual PlantDefinition GetPlantDef() = 0;
	virtual bool IsShowInSeedPacket() { return true; };
	virtual void GetDamageRangeFlags(Plant* thePlant, IExtraClass* theIExtraClass, PlantWeapon thePlantWeapon, _Out_ int& theDamageFlags) {};
	virtual void Initialize(Plant* thePlant, IExtraClass* theIExtraClass) {};
	virtual void UpdateAbilities(Plant* thePlant, IExtraClass* theIExtraClass) {};
	virtual bool OnFire(Plant* thePlant, IExtraClass* theIExtraClass, Zombie* theTargetZombie, int theRow, PlantWeapon thePlantWeapon) { return false; };
	virtual ProjectileType GetFireProjectileType(Plant* thePlant, IExtraClass* theIExtraClass) { return PROJECTILE_PEA; };
	virtual void OverrideColor(Plant* thePlant, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) {};
	virtual void OverrideReanimMatrix(Plant* thePlant, IExtraClass* theIExtraClass, Sexy::SexyTransform2D& theMatrix) {};
	virtual void OverrideShadowScale(Plant* thePlant, IExtraClass* theIExtraClass, Sexy::SexyVector2& theScale) {};
	virtual void GetPlantAttackRect(Plant* thePlant, IExtraClass* theIExtraClass, PlantWeapon thePlantWeapon, _Out_ Sexy::Rect& theAttackRect) {};
};