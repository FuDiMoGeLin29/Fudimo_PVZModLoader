#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Projectile.h"

class IExtraClass : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual void* getProjectileExtraClassPointer(int theProjectileIndex) = 0;
	virtual void* getProjectileExtraClassPointer(int theProjectileIndex, const char* theModId) = 0;
	virtual void* getProjectileExtraClassPointer(Projectile* theProjectile) = 0;
	virtual void* getProjectileExtraClassPointer(Projectile* theProjectile, const char* theModId) = 0;
	virtual size_t getModProjectileExtraClassSize() = 0;
	virtual size_t getModProjectileExtraClassSize(const char* theModId) = 0;
	virtual void setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize) = 0;
	virtual void setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize) = 0;
	virtual void setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setModProjectileExtraClassSize(size_t theSize) = 0;
	virtual void setModProjectileExtraClassSize(size_t theSize, const char* theModId) = 0;
};

