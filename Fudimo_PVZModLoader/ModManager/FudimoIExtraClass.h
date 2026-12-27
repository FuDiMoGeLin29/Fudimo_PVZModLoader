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

	virtual void* getReanimationExtraClassPointer(int theReanimationIndex) override;
	virtual void* getReanimationExtraClassPointer(int theReanimationIndex, const char* theModId) override;
	virtual void* getReanimationExtraClassPointer(Reanimation* theReanimation) override;
	virtual void* getReanimationExtraClassPointer(Reanimation* theReanimation, const char* theModId) override;
	virtual size_t getModReanimationExtraClassSize() override;
	virtual size_t getModReanimationExtraClassSize(const char* theModId) override;
	virtual void setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize) override;
	virtual void setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize) override;
	virtual void setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setModReanimationExtraClassSize(size_t theSize) override;
	virtual void setModReanimationExtraClassSize(size_t theSize, const char* theModId) override;

	virtual void* getPlantExtraClassPointer(int thePlantIndex) override;
	virtual void* getPlantExtraClassPointer(int thePlantIndex, const char* theModId) override;
	virtual void* getPlantExtraClassPointer(Plant* thePlant) override;
	virtual void* getPlantExtraClassPointer(Plant* thePlant, const char* theModId) override;
	virtual size_t getModPlantExtraClassSize() override;
	virtual size_t getModPlantExtraClassSize(const char* theModId) override;
	virtual void setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize) override;
	virtual void setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize) override;
	virtual void setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setModPlantExtraClassSize(size_t theSize) override;
	virtual void setModPlantExtraClassSize(size_t theSize, const char* theModId) override;
	virtual void* getGridItemExtraClassPointer(int theGridItemIndex, const char* theModId) override;
	virtual void* getGridItemExtraClassPointer(GridItem* theGridItem, const char* theModId) override;
	virtual size_t getModGridItemExtraClassSize(const char* theModId) override;
	virtual void setGridItemExtraClassData(int theGridItemIndex, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setGridItemExtraClassData(GridItem* theGridItem, const void* theData, size_t theSize, const char* theModId) override;
	virtual void* getLawnMowerExtraClassPointer(int theLawnMowerIndex, const char* theModId) override;
	virtual void* getLawnMowerExtraClassPointer(LawnMower* theLawnMower, const char* theModId) override;
	virtual size_t getModLawnMowerExtraClassSize(const char* theModId) override;
	virtual void setLawnMowerExtraClassData(int theLawnMowerIndex, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setLawnMowerExtraClassData(LawnMower* theLawnMower, const void* theData, size_t theSize, const char* theModId) override;
	virtual void* getCoinExtraClassPointer(int theCoinIndex, const char* theModId) override;
	virtual void* getCoinExtraClassPointer(Coin* theCoin, const char* theModId) override;
	virtual size_t getModCoinExtraClassSize(const char* theModId) override;
	virtual void setCoinExtraClassData(int theCoinIndex, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setCoinExtraClassData(Coin* theCoin, const void* theData, size_t theSize, const char* theModId) override;
	virtual void* getZombieExtraClassPointer(int theZombieIndex, const char* theModId) override;
	virtual void* getZombieExtraClassPointer(Zombie* theZombie, const char* theModId) override;
	virtual size_t getModZombieExtraClassSize(const char* theModId) override;
	virtual void setZombieExtraClassData(int theZombieIndex, const void* theData, size_t theSize, const char* theModId) override;
	virtual void setZombieExtraClassData(Zombie* theZombie, const void* theData, size_t theSize, const char* theModId) override;
private:
	void* ExtendedPointer(const ExtraClassKey& key, const void* object, unsigned index,
		unsigned second, const char* modId) override;
	size_t ExtendedSize(const ExtraClassKey& key, const char* modId) override;
};
