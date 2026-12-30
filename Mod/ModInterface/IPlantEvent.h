#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/ColorOverrider.h"
#include "IExtraClass.h"
#include "IAlmanacDemo.h"

#include "../PVZ/SexyAppFramework/Color.h"
#include "../PVZ/SexyAppFramework/SexyMatrix.h"
#include "../PVZ/Lawn/Plant.h"
#include "../PVZ/Lawn/Projectile.h"

class IPlantEvent : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 5;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回指定事件的植物类型
	virtual int getPlantType() { return -1; } //-1 监听全部类型
	virtual void GetDamageRangeFlags(Plant* thePlant, IExtraClass* theIExtraClass, PlantWeapon thePlantWeapon, _Out_ int& theDamageFlags) {};
	virtual void Initialize(Plant* thePlant, IExtraClass* theIExtraClass) {};
	virtual void UpdateAbilities(Plant* thePlant, IExtraClass* theIExtraClass) {};
	virtual bool OnFire(Plant* thePlant, IExtraClass* theIExtraClass, Zombie* theTargetZombie, int theRow, PlantWeapon thePlantWeapon) { return false; };
	//返回 -1 保留植物或上一个事件选定的子弹类型。
	virtual ProjectileType GetFireProjectileType(Plant* thePlant, IExtraClass* theIExtraClass) { return (ProjectileType)-1; };
	virtual void OverrideColor(Plant* thePlant, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) {};
	virtual void OverrideReanimMatrix(Plant* thePlant, IExtraClass* theIExtraClass, Sexy::SexyTransform2D& theMatrix) {};
private:
	// 保留旧 DLL 的虚表位置，加载器不调用这个槽。
	virtual void ReservedPlantSlot(Plant*, IExtraClass*, Sexy::SexyVector2&) {}
public:
	virtual void GetPlantAttackRect(Plant* thePlant, IExtraClass* theIExtraClass, PlantWeapon thePlantWeapon, _Out_ Sexy::Rect& theAttackRect) {};

	//版本 2。以下返回 bool 的事件返回 true 时跳过该次原版操作。
	virtual void Update(Plant* thePlant, IExtraClass* theIExtraClass) {}
	virtual void Draw(Plant* thePlant, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void Die(Plant* thePlant, IExtraClass* theIExtraClass) {}
	virtual void Squish(Plant* thePlant, IExtraClass* theIExtraClass) {}
	virtual bool DoSpecial(Plant* thePlant, IExtraClass* theIExtraClass) { return false; }
	virtual void SetSleeping(Plant* thePlant, IExtraClass* theIExtraClass, bool theIsAsleep) {}
	virtual void UpdateProductionPlant(Plant* thePlant, IExtraClass* theIExtraClass) {}
	virtual void UpdateShooting(Plant* thePlant, IExtraClass* theIExtraClass) {}

	// v3。阴影偏移相对植物绘制起点。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(Plant* thePlant, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	// v4。选中图鉴条目时配置特性展示。可补充或替换已有布置。
	virtual void ConfigureAlmanacDemo(SeedType theType, IAlmanacDemo* theDemo) {}

	// v5。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 5;
	virtual bool OnPlantStage(Plant* thePlant, IExtraClass* theIExtraClass, const PlantEventContext& theEvent) { return false; }
};
