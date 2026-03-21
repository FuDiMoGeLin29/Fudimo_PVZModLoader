#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ColorOverrider.h"

#include "../PVZ/Projectile.h"

class INewProjectile : public ModInterface {
private:
    //请不要随便修改此值！！！
    constexpr static int VTableVersion = 1;
public:
    virtual int GetVTableVersion() override { return VTableVersion; }
public:
    virtual ProjectileDefinition GetProjectile() = 0;
    virtual void Initialize(Projectile* theProjectile) {}
    virtual void OverrideColor(ColorOverrider& theColorOverride) {}
    virtual void Update() {}
    /// <summary>
    /// 命中僵尸事件
    /// </summary>
    /// <param name="theZombie">僵尸指针</param>
    /// <returns>子弹是否破碎</returns>
    virtual bool OnHitZombie(Zombie* theZombie) {  }
};

void* GetProjectileExtraClass(const char* theModId, Projectile* theProjectile);