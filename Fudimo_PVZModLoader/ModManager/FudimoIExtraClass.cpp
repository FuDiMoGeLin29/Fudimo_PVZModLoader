#include "FudimoIExtraClass.h"
#include "ModManager.h"
#include "../PVZ/PVZ.h"
#include "ExtraClassManager.h"

void* FudimoIExtraClass::getProjectileExtraClassPointer(int theProjectileIndex)
{
	return getProjectileExtraClassPointer(theProjectileIndex, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void* FudimoIExtraClass::getProjectileExtraClassPointer(int theProjectileIndex, const char* theModId)
{
	uint8_t* aNowPosProjectileExtraClass = (gExtraClassManager->getProjectileExtraClassData() + gModManager->getProjectileExtraClassAllSize() * theProjectileIndex);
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
	uint8_t* aNowPosProjectileExtraClass = (gExtraClassManager->getProjectileExtraClassData() + gModManager->getProjectileExtraClassAllSize() * theProjectileIndex);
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

void* FudimoIExtraClass::getReanimationExtraClassPointer(int theReanimationIndex)
{
	return getReanimationExtraClassPointer(theReanimationIndex, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void* FudimoIExtraClass::getReanimationExtraClassPointer(int theReanimationIndex, const char* theModId)
{
	uint8_t* aNowPosReanimationExtraClass = (gExtraClassManager->getReanimationExtraClassData() + gModManager->getReanimationExtraClassAllSize() * theReanimationIndex);
	return (aNowPosReanimationExtraClass + gModManager->getModReanimationExtraClassOffsets()[theModId]);
}

void* FudimoIExtraClass::getReanimationExtraClassPointer(Reanimation* theReanimation)
{
	return getReanimationExtraClassPointer(theReanimation, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void* FudimoIExtraClass::getReanimationExtraClassPointer(Reanimation* theReanimation, const char* theModId)
{
	ReanimationHolder* theReanimationHolder = theReanimation->mReanimationHolder;
	int theReanimationIndex = theReanimationHolder->mReanimations.DataArrayGetID(theReanimation) & DATA_ARRAY_INDEX_MASK;
	return getReanimationExtraClassPointer(theReanimationIndex, theModId);
}

size_t FudimoIExtraClass::getModReanimationExtraClassSize()
{
	return getModReanimationExtraClassSize(gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

size_t FudimoIExtraClass::getModReanimationExtraClassSize(const char* theModId)
{
	return gModManager->getModReanimationExtraClassSizes()[theModId];
}

void FudimoIExtraClass::setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize)
{
	setReanimationExtraClassData(theReanimationIndex, theData, theSize, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void FudimoIExtraClass::setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize, const char* theModId)
{
	uint8_t* aNowPosReanimationExtraClass = (gExtraClassManager->getReanimationExtraClassData() + gModManager->getReanimationExtraClassAllSize() * theReanimationIndex);
	uint8_t* aReanimationExtraClassDataPtr = (aNowPosReanimationExtraClass + gModManager->getModReanimationExtraClassOffsets()[theModId]);
	memcpy(aReanimationExtraClassDataPtr, theData, theSize);
}

void FudimoIExtraClass::setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize)
{
	setReanimationExtraClassData(theReanimation, theData, theSize, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str());
}

void FudimoIExtraClass::setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize, const char* theModId)
{
	ReanimationHolder* theReanimationHolder = theReanimation->mReanimationHolder;
	int theReanimationIndex = theReanimationHolder->mReanimations.DataArrayGetID(theReanimation) & DATA_ARRAY_INDEX_MASK;
	setReanimationExtraClassData(theReanimationIndex, theData, theSize, theModId);
}

void FudimoIExtraClass::setModReanimationExtraClassSize(size_t theSize)
{
	gModManager->getModReanimationExtraClassSizes()[gModManager->getCurrentMod(_ReturnAddress())->mModId] = theSize;
}

void FudimoIExtraClass::setModReanimationExtraClassSize(size_t theSize, const char* theModId)
{
	gModManager->getModReanimationExtraClassSizes()[theModId] = theSize;
}