#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Projectile.h"
#include "../PVZ/Reanimator.h"

class GridItem;
class LawnMower;
class Coin;
class Zombie;

// 未注册额外数据或找不到对应对象时，返回值可能为 nullptr，使用前请检查。
// 额外数据随对象槽位复用。对象释放或切换场地后，请重新获取指针。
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

	virtual void* getReanimationExtraClassPointer(int theReanimationIndex) = 0;
	virtual void* getReanimationExtraClassPointer(int theReanimationIndex, const char* theModId) = 0;
	virtual void* getReanimationExtraClassPointer(Reanimation* theReanimation) = 0;
	virtual void* getReanimationExtraClassPointer(Reanimation* theReanimation, const char* theModId) = 0;
	virtual size_t getModReanimationExtraClassSize() = 0;
	virtual size_t getModReanimationExtraClassSize(const char* theModId) = 0;
	virtual void setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize) = 0;
	virtual void setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize) = 0;
	virtual void setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setModReanimationExtraClassSize(size_t theSize) = 0;
	virtual void setModReanimationExtraClassSize(size_t theSize, const char* theModId) = 0;

	virtual void* getPlantExtraClassPointer(int thePlantIndex) = 0;
	virtual void* getPlantExtraClassPointer(int thePlantIndex, const char* theModId) = 0;
	virtual void* getPlantExtraClassPointer(Plant* thePlant) = 0;
	virtual void* getPlantExtraClassPointer(Plant* thePlant, const char* theModId) = 0;
	virtual size_t getModPlantExtraClassSize() = 0;
	virtual size_t getModPlantExtraClassSize(const char* theModId) = 0;
	virtual void setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize) = 0;
	virtual void setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize) = 0;
	virtual void setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setModPlantExtraClassSize(size_t theSize) = 0;
	virtual void setModPlantExtraClassSize(size_t theSize, const char* theModId) = 0;

	virtual void* getGridItemExtraClassPointer(int theGridItemIndex, const char* theModId = nullptr) = 0;
	virtual void* getGridItemExtraClassPointer(GridItem* theGridItem, const char* theModId = nullptr) = 0;
	virtual size_t getModGridItemExtraClassSize(const char* theModId = nullptr) = 0;
	virtual void setGridItemExtraClassData(int theGridItemIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void setGridItemExtraClassData(GridItem* theGridItem, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;

	virtual void* getLawnMowerExtraClassPointer(int theLawnMowerIndex, const char* theModId = nullptr) = 0;
	virtual void* getLawnMowerExtraClassPointer(LawnMower* theLawnMower, const char* theModId = nullptr) = 0;
	virtual size_t getModLawnMowerExtraClassSize(const char* theModId = nullptr) = 0;
	virtual void setLawnMowerExtraClassData(int theLawnMowerIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void setLawnMowerExtraClassData(LawnMower* theLawnMower, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;

	virtual void* getCoinExtraClassPointer(int theCoinIndex, const char* theModId = nullptr) = 0;
	virtual void* getCoinExtraClassPointer(Coin* theCoin, const char* theModId = nullptr) = 0;
	virtual size_t getModCoinExtraClassSize(const char* theModId = nullptr) = 0;
	virtual void setCoinExtraClassData(int theCoinIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void setCoinExtraClassData(Coin* theCoin, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void* getZombieExtraClassPointer(int theZombieIndex, const char* theModId = nullptr) = 0;
	virtual void* getZombieExtraClassPointer(Zombie* theZombie, const char* theModId = nullptr) = 0;
	virtual size_t getModZombieExtraClassSize(const char* theModId = nullptr) = 0;
	virtual void setZombieExtraClassData(int theZombieIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void setZombieExtraClassData(Zombie* theZombie, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
};
