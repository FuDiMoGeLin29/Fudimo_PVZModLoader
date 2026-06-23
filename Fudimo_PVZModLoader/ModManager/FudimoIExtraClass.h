#pragma once
#include "../ModInterface/IExtraClass.h"

class FudimoIExtraClass : public IExtraClass
{
public:
	virtual void* getProjectileExtraClassPointer(int theProjectileIndex) override;
	virtual void* getProjectileExtraClassPointer(int theProjectileIndex, const char* theModId) override;
	virtual void* getProjectileExtraClassPointer(Projectile* theProjectile) override;
	virtual void* getProjectileExtraClassPointer(Projectile* theProjectile, const char* theModId) override;
	virtual size_t getModProjectileExtraClassSize() override;
	virtual size_t getModProjectileExtraClassSize(const char* theModId) override;
	virtual void setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize) override;
	virtual void setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize) override;
	virtual void setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setModProjectileExtraClassSize(size_t theSize) override;
	virtual void setModProjectileExtraClassSize(size_t theSize, const char* theModId) override;
};