#include "FudimoIExtraClass.h"
#include "ModManager.h"
#include "../PVZ/PVZ.h"
#include "ExtraClassManager.h"
#include "ExtendedState.h"
#include "ModResourceFiles.h"

static const char* GetModId(const char* theModId, LPVOID theReturnAddress)
{
	if (theModId != nullptr)
	{
		return theModId;
	}
	const ModInformation* aMod = gModManager->getCurrentMod(theReturnAddress);
	if (!aMod) aMod = ModResourceFiles::gOwner;
	return aMod != nullptr ? aMod->mModId.c_str() : nullptr;
}

void* FudimoIExtraClass::getProjectileExtraClassPointer(int theProjectileIndex)
{
	return getProjectileExtraClassPointer(theProjectileIndex, GetModId(nullptr, _ReturnAddress()));
}

void* FudimoIExtraClass::getProjectileExtraClassPointer(int theProjectileIndex, const char* theModId)
{
	return gModManager->getProjectileExtraClass().getPointer(theProjectileIndex, theModId);
}

void* FudimoIExtraClass::getProjectileExtraClassPointer(Projectile* theProjectile)
{
	return getProjectileExtraClassPointer(theProjectile, GetModId(nullptr, _ReturnAddress()));
}

void* FudimoIExtraClass::getProjectileExtraClassPointer(Projectile* theProjectile, const char* theModId)
{
	if (theProjectile == nullptr || theProjectile->mBoard == nullptr)
	{
		return nullptr;
	}
	auto& aExtraClass = gModManager->getProjectileExtraClass();
	int theProjectileIndex = aExtraClass.GetObjectIndex(theProjectile->mBoard->mProjectiles, theProjectile);
	return aExtraClass.getPointer(theProjectileIndex, theModId);
}

size_t FudimoIExtraClass::getModProjectileExtraClassSize()
{
	return getModProjectileExtraClassSize(GetModId(nullptr, _ReturnAddress()));
}

size_t FudimoIExtraClass::getModProjectileExtraClassSize(const char* theModId)
{
	return gModManager->getProjectileExtraClass().getSize(theModId);
}

void FudimoIExtraClass::setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize)
{
	setProjectileExtraClassData(theProjectileIndex, theData, theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize, const char* theModId)
{
	gModManager->getProjectileExtraClass().setData(theProjectileIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize)
{
	setProjectileExtraClassData(theProjectile, theData, theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize, const char* theModId)
{
	if (theProjectile == nullptr || theProjectile->mBoard == nullptr)
	{
		return;
	}
	auto& aExtraClass = gModManager->getProjectileExtraClass();
	int theProjectileIndex = aExtraClass.GetObjectIndex(theProjectile->mBoard->mProjectiles, theProjectile);
	aExtraClass.setData(theProjectileIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setModProjectileExtraClassSize(size_t theSize)
{
	setModProjectileExtraClassSize(theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setModProjectileExtraClassSize(size_t theSize, const char* theModId)
{
	if (theModId == nullptr || !gModManager->IsMainThread() || !gModManager->IsInitializing())
	{
		return;
	}
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && aMod->mModId == theModId)
	{
		gModManager->getProjectileExtraClass().setSize(theModId, theSize);
	}
}

void* FudimoIExtraClass::getReanimationExtraClassPointer(int theReanimationIndex)
{
	return getReanimationExtraClassPointer(theReanimationIndex, GetModId(nullptr, _ReturnAddress()));
}

void* FudimoIExtraClass::getReanimationExtraClassPointer(int theReanimationIndex, const char* theModId)
{
	return gModManager->getReanimationExtraClass().getPointer(theReanimationIndex, theModId);
}

void* FudimoIExtraClass::getReanimationExtraClassPointer(Reanimation* theReanimation)
{
	return getReanimationExtraClassPointer(theReanimation, GetModId(nullptr, _ReturnAddress()));
}

void* FudimoIExtraClass::getReanimationExtraClassPointer(Reanimation* theReanimation, const char* theModId)
{
	if (theReanimation == nullptr || theReanimation->mReanimationHolder == nullptr)
	{
		return nullptr;
	}
	auto& aExtraClass = gModManager->getReanimationExtraClass();
	int theReanimationIndex = aExtraClass.GetObjectIndex(theReanimation->mReanimationHolder->mReanimations, theReanimation);
	return aExtraClass.getPointer(theReanimationIndex, theModId);
}

size_t FudimoIExtraClass::getModReanimationExtraClassSize()
{
	return getModReanimationExtraClassSize(GetModId(nullptr, _ReturnAddress()));
}

size_t FudimoIExtraClass::getModReanimationExtraClassSize(const char* theModId)
{
	return gModManager->getReanimationExtraClass().getSize(theModId);
}

void FudimoIExtraClass::setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize)
{
	setReanimationExtraClassData(theReanimationIndex, theData, theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize, const char* theModId)
{
	gModManager->getReanimationExtraClass().setData(theReanimationIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize)
{
	setReanimationExtraClassData(theReanimation, theData, theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize, const char* theModId)
{
	if (theReanimation == nullptr || theReanimation->mReanimationHolder == nullptr)
	{
		return;
	}
	auto& aExtraClass = gModManager->getReanimationExtraClass();
	int theReanimationIndex = aExtraClass.GetObjectIndex(theReanimation->mReanimationHolder->mReanimations, theReanimation);
	aExtraClass.setData(theReanimationIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setModReanimationExtraClassSize(size_t theSize)
{
	setModReanimationExtraClassSize(theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setModReanimationExtraClassSize(size_t theSize, const char* theModId)
{
	if (theModId == nullptr || !gModManager->IsMainThread() || !gModManager->IsInitializing())
	{
		return;
	}
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && aMod->mModId == theModId)
	{
		gModManager->getReanimationExtraClass().setSize(theModId, theSize);
	}
}

void* FudimoIExtraClass::getPlantExtraClassPointer(int thePlantIndex)
{
	return getPlantExtraClassPointer(thePlantIndex, GetModId(nullptr, _ReturnAddress()));
}

void* FudimoIExtraClass::getPlantExtraClassPointer(int thePlantIndex, const char* theModId)
{
	return gModManager->getPlantExtraClass().getPointer(thePlantIndex, theModId);
}

void* FudimoIExtraClass::getPlantExtraClassPointer(Plant* thePlant)
{
	return getPlantExtraClassPointer(thePlant, GetModId(nullptr, _ReturnAddress()));
}

void* FudimoIExtraClass::getPlantExtraClassPointer(Plant* thePlant, const char* theModId)
{
	if (thePlant == nullptr || thePlant->mBoard == nullptr)
	{
		return nullptr;
	}
	auto& aExtraClass = gModManager->getPlantExtraClass();
	int thePlantIndex = aExtraClass.GetObjectIndex(thePlant->mBoard->mPlants, thePlant);
	return aExtraClass.getPointer(thePlantIndex, theModId);
}

size_t FudimoIExtraClass::getModPlantExtraClassSize()
{
	return getModPlantExtraClassSize(GetModId(nullptr, _ReturnAddress()));
}

size_t FudimoIExtraClass::getModPlantExtraClassSize(const char* theModId)
{
	return gModManager->getPlantExtraClass().getSize(theModId);
}

void FudimoIExtraClass::setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize)
{
	setPlantExtraClassData(thePlantIndex, theData, theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize, const char* theModId)
{
	gModManager->getPlantExtraClass().setData(thePlantIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize)
{
	setPlantExtraClassData(thePlant, theData, theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize, const char* theModId)
{
	if (thePlant == nullptr || thePlant->mBoard == nullptr)
	{
		return;
	}
	auto& aExtraClass = gModManager->getPlantExtraClass();
	int thePlantIndex = aExtraClass.GetObjectIndex(thePlant->mBoard->mPlants, thePlant);
	aExtraClass.setData(thePlantIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setModPlantExtraClassSize(size_t theSize)
{
	setModPlantExtraClassSize(theSize, GetModId(nullptr, _ReturnAddress()));
}

void FudimoIExtraClass::setModPlantExtraClassSize(size_t theSize, const char* theModId)
{
	if (theModId == nullptr || !gModManager->IsMainThread() || !gModManager->IsInitializing())
	{
		return;
	}
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && aMod->mModId == theModId)
	{
		gModManager->getPlantExtraClass().setSize(theModId, theSize);
	}
}

void* FudimoIExtraClass::getGridItemExtraClassPointer(int theGridItemIndex, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	return gModManager->getGridItemExtraClass().getPointer(theGridItemIndex, theModId);
}

void* FudimoIExtraClass::getGridItemExtraClassPointer(GridItem* theGridItem, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	if (theGridItem == nullptr || theGridItem->mBoard == nullptr)
	{
		return nullptr;
	}
	auto& aExtraClass = gModManager->getGridItemExtraClass();
	int theGridItemIndex = aExtraClass.GetObjectIndex(theGridItem->mBoard->mGridItems, theGridItem);
	return aExtraClass.getPointer(theGridItemIndex, theModId);
}

size_t FudimoIExtraClass::getModGridItemExtraClassSize(const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	return gModManager->getGridItemExtraClass().getSize(theModId);
}

void FudimoIExtraClass::setGridItemExtraClassData(int theGridItemIndex, const void* theData, size_t theSize, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	gModManager->getGridItemExtraClass().setData(theGridItemIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setGridItemExtraClassData(GridItem* theGridItem, const void* theData, size_t theSize, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	if (theGridItem == nullptr || theGridItem->mBoard == nullptr)
	{
		return;
	}
	auto& aExtraClass = gModManager->getGridItemExtraClass();
	int theGridItemIndex = aExtraClass.GetObjectIndex(theGridItem->mBoard->mGridItems, theGridItem);
	aExtraClass.setData(theGridItemIndex, theData, theSize, theModId);
}

void* FudimoIExtraClass::getLawnMowerExtraClassPointer(int theLawnMowerIndex, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	return gModManager->getLawnMowerExtraClass().getPointer(theLawnMowerIndex, theModId);
}

void* FudimoIExtraClass::getLawnMowerExtraClassPointer(LawnMower* theLawnMower, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	if (theLawnMower == nullptr || theLawnMower->mBoard == nullptr)
	{
		return nullptr;
	}
	auto& aExtraClass = gModManager->getLawnMowerExtraClass();
	int theLawnMowerIndex = aExtraClass.GetObjectIndex(theLawnMower->mBoard->mLawnMowers, theLawnMower);
	return aExtraClass.getPointer(theLawnMowerIndex, theModId);
}

size_t FudimoIExtraClass::getModLawnMowerExtraClassSize(const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	return gModManager->getLawnMowerExtraClass().getSize(theModId);
}

void FudimoIExtraClass::setLawnMowerExtraClassData(int theLawnMowerIndex, const void* theData, size_t theSize, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	gModManager->getLawnMowerExtraClass().setData(theLawnMowerIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setLawnMowerExtraClassData(LawnMower* theLawnMower, const void* theData, size_t theSize, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	if (theLawnMower == nullptr || theLawnMower->mBoard == nullptr)
	{
		return;
	}
	auto& aExtraClass = gModManager->getLawnMowerExtraClass();
	int theLawnMowerIndex = aExtraClass.GetObjectIndex(theLawnMower->mBoard->mLawnMowers, theLawnMower);
	aExtraClass.setData(theLawnMowerIndex, theData, theSize, theModId);
}

void* FudimoIExtraClass::getCoinExtraClassPointer(int theCoinIndex, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	return gModManager->getCoinExtraClass().getPointer(theCoinIndex, theModId);
}

void* FudimoIExtraClass::getCoinExtraClassPointer(Coin* theCoin, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	if (theCoin == nullptr || theCoin->mBoard == nullptr)
	{
		return nullptr;
	}
	auto& aExtraClass = gModManager->getCoinExtraClass();
	int theCoinIndex = aExtraClass.GetObjectIndex(theCoin->mBoard->mCoins, theCoin);
	return aExtraClass.getPointer(theCoinIndex, theModId);
}

size_t FudimoIExtraClass::getModCoinExtraClassSize(const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	return gModManager->getCoinExtraClass().getSize(theModId);
}

void FudimoIExtraClass::setCoinExtraClassData(int theCoinIndex, const void* theData, size_t theSize, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	gModManager->getCoinExtraClass().setData(theCoinIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setCoinExtraClassData(Coin* theCoin, const void* theData, size_t theSize, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	if (theCoin == nullptr || theCoin->mBoard == nullptr)
	{
		return;
	}
	auto& aExtraClass = gModManager->getCoinExtraClass();
	int theCoinIndex = aExtraClass.GetObjectIndex(theCoin->mBoard->mCoins, theCoin);
	aExtraClass.setData(theCoinIndex, theData, theSize, theModId);
}

void* FudimoIExtraClass::getZombieExtraClassPointer(int theZombieIndex, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	return gModManager->getZombieExtraClass().getPointer(theZombieIndex, theModId);
}

void* FudimoIExtraClass::getZombieExtraClassPointer(Zombie* theZombie, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	if (theZombie == nullptr || theZombie->mBoard == nullptr)
	{
		return nullptr;
	}
	auto& aExtraClass = gModManager->getZombieExtraClass();
	int theZombieIndex = aExtraClass.GetObjectIndex(theZombie->mBoard->mZombies, theZombie);
	return aExtraClass.getPointer(theZombieIndex, theModId);
}

size_t FudimoIExtraClass::getModZombieExtraClassSize(const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	return gModManager->getZombieExtraClass().getSize(theModId);
}

void FudimoIExtraClass::setZombieExtraClassData(int theZombieIndex, const void* theData, size_t theSize, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	gModManager->getZombieExtraClass().setData(theZombieIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setZombieExtraClassData(Zombie* theZombie, const void* theData, size_t theSize, const char* theModId)
{
	theModId = GetModId(theModId, _ReturnAddress());
	if (theZombie == nullptr || theZombie->mBoard == nullptr)
	{
		return;
	}
	auto& aExtraClass = gModManager->getZombieExtraClass();
	int theZombieIndex = aExtraClass.GetObjectIndex(theZombie->mBoard->mZombies, theZombie);
	aExtraClass.setData(theZombieIndex, theData, theSize, theModId);
}

void* FudimoIExtraClass::ExtendedPointer(const ExtraClassKey& key, const void* object, unsigned index,
	unsigned second, const char* modId)
{
	return ExtendedState::Pointer(key, object, index, second, GetModId(modId, _ReturnAddress()));
}

size_t FudimoIExtraClass::ExtendedSize(const ExtraClassKey& key, const char* modId)
{
	return ExtendedState::Size(key, GetModId(modId, _ReturnAddress()));
}
