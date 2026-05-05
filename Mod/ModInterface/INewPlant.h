#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ColorOverrider.h"

#include "../PVZ/Color.h"
#include "../PVZ/SexyMatrix.h"
#include "../PVZ/Plant.h"
#include "../PVZ/Projectile.h"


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
	virtual int GetDamageRangeFlags() { return 0; };
	virtual ProjectileType GetFireProjectileType() { return PROJECTILE_PEA; };
	virtual void Initialize(Plant* thePlant) {};
	virtual void UpdateAbilities() {};
	virtual void OverrideColor(ColorOverrider& theColorOverride) {};
	virtual void OverrideReanimMatrix(Sexy::SexyTransform2D& theMatrix) {};
};