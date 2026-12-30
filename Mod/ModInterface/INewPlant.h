#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/ColorOverrider.h"

#include "../PVZ/SexyAppFramework/Color.h"
#include "../PVZ/SexyAppFramework/SexyMatrix.h"
#include "../PVZ/SexyAppFramework/SexyVector.h"
#include "../PVZ/Lawn/Plant.h"
#include "../PVZ/Lawn/Projectile.h"
#include "../PVZ/Lawn/Zombie.h"
#include "IExtraClass.h"
#include "IAlmanacDemo.h"

namespace Sexy { class Image; }

class INewPlant : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 7;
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
	//同一个 Mod 的同类对象内保持唯一。未指定时沿用该类在 Mod 内的注册顺序。
	virtual const char* GetTypeId() { return nullptr; }

	// v4：首次生成缓存帧时调用。植物，按类型和外观分别缓存，默认画布 120x120，左上偏移 (-20,-20)。
	// 返回的图片由 Mod 或资源管理器持有，加载器复制一帧放入游戏缓存。nullptr 使用默认绘制。
	virtual Sexy::Image* GetCachedImage(SeedType theType, DrawVariation theVariation) { return nullptr; }

	// v5。阴影偏移相对植物绘制起点。宽度乘 theScale * theStretch，高度乘 theScale。
	virtual void OverrideShadowOffsetAndScaleAndStretch(Plant* thePlant, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	// v6。选中图鉴条目时配置特性展示。不指定地图则不显示入口。
	virtual void ConfigureAlmanacDemo(SeedType theType, IAlmanacDemo* theDemo) {}

	// v7。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 7;
	virtual bool OnPlantStage(Plant* thePlant, IExtraClass* theIExtraClass, const PlantEventContext& theEvent) { return false; }
};
