#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/ColorOverrider.h"

class IExtraClass;
class Projectile;
class ProjectileDefinition;
class Zombie;
namespace Sexy {
	class Graphics;
	class Image;
}

//为了适配旧版本，故不继承IProjectileEvent
class INewProjectile : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 4;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual ProjectileDefinition GetProjectileDef() = 0;
	virtual Sexy::Image* GetProjectileImage(Projectile* theProjectile, IExtraClass* theIExtraClass) = 0;
	virtual void Initialize(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	virtual void OverrideColor(Projectile* theProjectile, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) {}
	virtual void Update(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	virtual void UpdateMotion(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	//此函数在子弹绘制完自己的贴图后调用
	virtual void Draw(Projectile* theProjectile, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void OverrideScaleAndMirror(Projectile* theProjectile, IExtraClass* theIExtraClass,float& theScale, bool& theMirror) {}
	/// <summary>
	/// 子弹命中事件，僵尸指针为nullptr时则命中地面
	/// </summary>
	/// <param name="theProjectile">子弹指针</param>
	/// <param name="theIExtraClass">额外类</param>
	/// <param name="theZombie">僵尸指针</param>
	/// <returns>子弹是否破碎</returns>
	virtual bool OnImpact(Projectile* theProjectile, IExtraClass* theIExtraClass, Zombie* theZombie) { return true; }
	virtual void OverrideShadowOffsetAndScaleAndStretch(Projectile* theProjectile, IExtraClass* theIExtraClass, float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	//版本 2。以下返回 bool 的事件返回 true 时跳过该次原版操作。
	virtual void Die(Projectile* theProjectile, IExtraClass* theIExtraClass) {}
	virtual bool CheckForCollision(Projectile* theProjectile, IExtraClass* theIExtraClass) { return false; }
	virtual bool DoSplashDamage(Projectile* theProjectile, IExtraClass* theIExtraClass, Zombie* theZombie) { return false; }
	virtual bool ConvertToFireball(Projectile* theProjectile, IExtraClass* theIExtraClass, int theGridX) { return false; }
	virtual bool ConvertToPea(Projectile* theProjectile, IExtraClass* theIExtraClass, int theGridX) { return false; }
	//同一个 Mod 的同类对象内保持唯一。未指定时沿用该类在 Mod 内的注册顺序。
	virtual const char* GetTypeId() { return nullptr; }

	// v4。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 4;
	virtual bool OnProjectileStage(Projectile* theProjectile, IExtraClass* theIExtraClass, const ProjectileEventContext& theEvent) { return false; }
};
