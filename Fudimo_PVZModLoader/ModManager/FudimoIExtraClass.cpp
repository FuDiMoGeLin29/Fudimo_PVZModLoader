#include "FudimoIExtraClass.h"
#include "ModManager.h"
#include "../PVZ/PVZ.h"
#include "ProjectileExtraClassManager.h"

void* FudimoIExtraClass::getProjectileExtraClassPointer(int theProjectileIndex)
{
	return getProjectileExtraClassPointer(theProjectileIndex, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void* FudimoIExtraClass::getProjectileExtraClassPointer(int theProjectileIndex, const char* theModId)
{
	uint8_t* aNowPosProjectileExtraClass = (gProjectileExtraClassManager->getProjectileExtraClassData() + gModManager->getProjectileExtraClassAllSize() * theProjectileIndex);
	return (aNowPosProjectileExtraClass + gModManager->getModProjectileExtraClassOffsets()[theModId]);
}

void* FudimoIExtraClass::getProjectileExtraClassPointer(Projectile* theProjectile)
{
	return getProjectileExtraClassPointer(theProjectile, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void* FudimoIExtraClass::getProjectileExtraClassPointer(Projectile* theProjectile, const char* theModId)
{
	Board* theBoard = theProjectile->mBoard;
	int theProjectileIndex = theBoard->mProjectiles.DataArrayGetID(theProjectile) & DATA_ARRAY_INDEX_MASK;
	return getProjectileExtraClassPointer(theProjectileIndex, theModId);
}

size_t FudimoIExtraClass::getModProjectileExtraClassSize()
{
	return getModProjectileExtraClassSize(gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

size_t FudimoIExtraClass::getModProjectileExtraClassSize(const char* theModId)
{
	return gModManager->getModProjectileExtraClassSizes()[theModId];
}

void FudimoIExtraClass::setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize)
{
	setProjectileExtraClassData(theProjectileIndex, theData, theSize, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void FudimoIExtraClass::setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize, const char* theModId)
{
	uint8_t* aNowPosProjectileExtraClass = (gProjectileExtraClassManager->getProjectileExtraClassData() + gModManager->getProjectileExtraClassAllSize() * theProjectileIndex);
	uint8_t* aProjectileExtraClassDataPtr = (aNowPosProjectileExtraClass + gModManager->getModProjectileExtraClassOffsets()[theModId]);
	memcpy(aProjectileExtraClassDataPtr, theData, theSize);
}

void FudimoIExtraClass::setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize)
{
	setProjectileExtraClassData(theProjectile, theData, theSize, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void FudimoIExtraClass::setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize, const char* theModId)
{
	Board* theBoard = theProjectile->mBoard;
	int theProjectileIndex = theBoard->mProjectiles.DataArrayGetID(theProjectile) & DATA_ARRAY_INDEX_MASK;
	setProjectileExtraClassData(theProjectileIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setModProjectileExtraClassSize(size_t theSize)
{
	gModManager->getModProjectileExtraClassSizes()[gModManager->getCurrentMod(_ReturnAddress())->mModId] = theSize;
}

void FudimoIExtraClass::setModProjectileExtraClassSize(size_t theSize, const char* theModId)
{
	gModManager->getModProjectileExtraClassSizes()[theModId] = theSize;
}