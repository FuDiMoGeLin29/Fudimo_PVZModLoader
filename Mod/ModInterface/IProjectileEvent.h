#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ColorOverrider.h"

class IExtraClass;
class Projectile;
class ProjectileDefinition;
class Zombie;
namespace Sexy {
	class Graphics;
	class Image;
}

class IProjectileEvent : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回需要指定事件的子弹类型
	virtual int getProjectileType() = 0;
	virtual void Initialize(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	virtual void OverrideColor(Projectile* theProjectile, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) {}
	virtual void Update(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	virtual void UpdateMotion(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	//此函数在子弹绘制完自己的贴图后调用
	virtual void Draw(Projectile* theProjectile, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void OverrideScaleAndMirror(Projectile* theProjectile, IExtraClass* theIExtraClass, float& theScale, bool& theMirror) {}
	/// <summary>
	/// 子弹命中事件，僵尸指针为nullptr时则命中地面
	/// </summary>
	/// <param name="theProjectile">子弹指针</param>
	/// <param name="theIExtraClass">额外类</param>
	/// <param name="theZombie">僵尸指针</param>
	/// <returns>子弹是否破碎</returns>
	virtual bool OnImpact(Projectile* theProjectile, IExtraClass* theIExtraClass, Zombie* theZombie) { return true; }
	virtual void OverrideShadowOffsetAndScaleAndStretch(Projectile* theProjectile, IExtraClass* theIExtraClass, float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}
};