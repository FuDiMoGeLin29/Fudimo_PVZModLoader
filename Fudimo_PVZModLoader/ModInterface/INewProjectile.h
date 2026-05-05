#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ColorOverrider.h"

//#include "../PVZ/Projectile.h"

class IExtraClass;
class Projectile;
class ProjectileDefinition;
class Zombie;
namespace Sexy {
    class Graphics;
    class Image;
}

class INewProjectile : public ModInterface {
private:
    //请不要随便修改此值！！！
    constexpr static int VTableVersion = 1;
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
    virtual void OverrideScaleAndMirror(Projectile* theProjectile, IExtraClass* theIExtraClass,float& theScale,bool& theMirror) {}
    /// <summary>
    /// 命中僵尸事件
    /// </summary>
    /// <param name="theZombie">僵尸指针</param>
    /// <returns>子弹是否破碎</returns>
    virtual bool OnHitZombie(Projectile* theProjectile, IExtraClass* theIExtraClass, Zombie* theZombie) { return true; }
};