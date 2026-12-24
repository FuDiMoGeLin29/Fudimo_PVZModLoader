#include "ExtraClassManager.h"
#include "ModManager.h"
#include "NewZombieManager.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"

void ExtraClassManager::RegisterExtraClass(const std::string& theModId, size_t theSize)
{
	size_t aSize = getSize(theModId.c_str());
	if (theSize > 0 && theSize <= SIZE_MAX - aSize)
	{
		setSize(theModId.c_str(), aSize + theSize);
	}
}

void ExtraClassManager::Alloc(const unsigned int& theMaxSize, const void* theOwner)
{
	mOwner = theOwner;
	mCapacity = &theMaxSize;
	mBlocks.clear();
}

void ExtraClassManager::Free(const void* theOwner)
{
	if (mOwner != theOwner) return;
	mOwner = nullptr;
	mCapacity = nullptr;
	mBlocks.clear();
}

uint8_t* ExtraClassManager::GetSlot(int theIndex, bool theCreate)
{
	if (!mCapacity || (unsigned int)theIndex >= *mCapacity || !mExtraClassAllSize ||
		mExtraClassAllSize > SIZE_MAX / ITEMS_PER_BLOCK) return nullptr;
	size_t block = theIndex / ITEMS_PER_BLOCK;
	if (block >= mBlocks.size())
	{
		if (!theCreate) return nullptr;
		mBlocks.resize(block + 1);
	}
	auto& data = mBlocks[block];
	if (data.empty())
	{
		if (!theCreate) return nullptr;
		data.resize(ITEMS_PER_BLOCK * mExtraClassAllSize);
	}
	return data.data() + theIndex % ITEMS_PER_BLOCK * mExtraClassAllSize;
}

void ExtraClassManager::Clear(int theIndex)
{
	if (auto data = GetSlot(theIndex, false))
		memset(data, 0, mExtraClassAllSize);
}

size_t ExtraClassManager::getSize(const char* theModId) const
{
	if (theModId == nullptr)
	{
		return 0;
	}
	auto aMod = mModExtraClasses.find(theModId);
	return aMod != mModExtraClasses.end() ? aMod->second.mSize : 0;
}

void* ExtraClassManager::getPointer(int theIndex, const char* theModId)
{
	if (theModId == nullptr)
	{
		return nullptr;
	}
	auto aMod = mModExtraClasses.find(theModId);
	if (aMod == mModExtraClasses.end())
	{
		return nullptr;
	}
	auto data = GetSlot(theIndex, true);
	return data ? data + aMod->second.mOffset : nullptr;
}

void ExtraClassManager::setData(int theIndex, const void* theData, size_t theSize, const char* theModId)
{
	if (theData == nullptr || theSize == 0 || theSize > getSize(theModId))
	{
		return;
	}
	void* aData = getPointer(theIndex, theModId);
	if (aData != nullptr)
	{
		memcpy(aData, theData, theSize);
	}
}

void ExtraClassManager::setSize(const char* theModId, size_t theSize)
{
	if (theModId == nullptr || mOwner != nullptr)
	{
		return;
	}

	//Mod 按初始化顺序分配空间，只有最后一段可以调整大小。
	auto aMod = mModExtraClasses.find(theModId);
	size_t anOffset = mExtraClassAllSize;
	if (aMod != mModExtraClasses.end())
	{
		anOffset = aMod->second.mOffset;
		if (anOffset + aMod->second.mSize != mExtraClassAllSize)
		{
			return;
		}
	}
	if (theSize > SIZE_MAX - anOffset)
	{
		return;
	}
	if (theSize == 0)
	{
		mModExtraClasses.erase(theModId);
	}
	else
	{
		mModExtraClasses[theModId] = { anOffset, theSize };
	}
	mExtraClassAllSize = anOffset + theSize;
}

void ExtraClassManager::Init()
{
	HookBegin((LPVOID)0x00407CD2, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		gModManager->getZombieExtraClass().Alloc(aBoard->mZombies);
		});
	HookBegin((LPVOID)0x00407D45, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		gModManager->getProjectileExtraClass().Alloc(aBoard->mProjectiles);
		});
	HookBegin((LPVOID)0x0044545E, [](Register& reg) {
		ReanimationHolder* aReanimationHolder = (ReanimationHolder*)reg.esi;
		gModManager->getReanimationExtraClass().Alloc(aReanimationHolder->mReanimations);
		});
	HookBegin((LPVOID)0x00407D18, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		gModManager->getPlantExtraClass().Alloc(aBoard->mPlants);
		});
	HookBegin((LPVOID)0x00407DB3, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		gModManager->getGridItemExtraClass().Alloc(aBoard->mGridItems);
		});
	HookBegin((LPVOID)0x00407D8A, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		gModManager->getLawnMowerExtraClass().Alloc(aBoard->mLawnMowers);
		});
	HookBegin((LPVOID)0x00407D59, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		gModManager->getCoinExtraClass().Alloc(aBoard->mCoins);
		});
	HookBegin((LPVOID)0x004087FA, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		NewZombieManager::FreeExtraZombieAllowed(aBoard);
		gModManager->getZombieExtraClass().Free(aBoard->mZombies);
		gModManager->getProjectileExtraClass().Free(aBoard->mProjectiles);
		gModManager->getGridItemExtraClass().Free(aBoard->mGridItems);
		gModManager->getLawnMowerExtraClass().Free(aBoard->mLawnMowers);
		gModManager->getCoinExtraClass().Free(aBoard->mCoins);
		});
	HookBegin((LPVOID)0x00473573, [](Register& reg) {
		gModManager->getReanimationExtraClass().Free(((ReanimationHolder*)reg.ebx)->mReanimations);
		});
	HookBegin((LPVOID)0x0040879C, [](Register& reg) {
		gModManager->getPlantExtraClass().Free(((Board*)reg.ebp)->mPlants);
		});
}
