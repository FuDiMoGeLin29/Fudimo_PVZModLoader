#include "TodList.h"
#include <cstdint>
#include <cstring>
#include <new>

void TodAllocator::Initialize(int theGrowCount, int theItemSize)
{
	mFreeList = nullptr;
	mBlockList = nullptr;
	mGrowCount = theGrowCount;
	mTotalItems = 0;
	mItemSize = theItemSize;
}

void TodAllocator::Grow()
{
	// 1051 prepends a block link and threads the unused slots through their first word.
	uintptr_t func = 0x4438C0;
	_asm
	{
		mov esi, this;
		call func;
	}
}

void* TodAllocator::Alloc(int theItemSize)
{
	if (theItemSize <= 0 || theItemSize > mItemSize || mItemSize < static_cast<int>(sizeof(void*)) ||
		mGrowCount <= 0 || static_cast<size_t>(mGrowCount) > (SIZE_MAX - sizeof(void*)) / mItemSize)
		return nullptr;

	if (!mFreeList)
		Grow();

	void* anItem = mFreeList;
	mFreeList = *static_cast<void**>(anItem);
	++mTotalItems;
	return anItem;
}

void* TodAllocator::Calloc(int theItemSize)
{
	void* anItem = Alloc(theItemSize);
	if (anItem)
		std::memset(anItem, 0, theItemSize);
	return anItem;
}

void TodAllocator::Free(void* theItem, int theItemSize)
{
	if (!theItem || theItemSize <= 0 || theItemSize > mItemSize || mTotalItems <= 0)
		return;

	TOD_ASSERT(IsPointerFromAllocator(theItem) && !IsPointerOnFreeList(theItem));
	*static_cast<void**>(theItem) = mFreeList;
	mFreeList = theItem;
	--mTotalItems;
}

bool TodAllocator::IsPointerFromAllocator(void* theItem)
{
	if (mItemSize <= 0 || mGrowCount <= 0)
		return false;

	const size_t aBlockSize = static_cast<size_t>(mGrowCount) * mItemSize;
	for (void* aBlock = mBlockList; aBlock; aBlock = *static_cast<void**>(aBlock))
	{
		const uintptr_t aFirst = reinterpret_cast<uintptr_t>(aBlock) + sizeof(void*);
		const uintptr_t anOffset = reinterpret_cast<uintptr_t>(theItem) - aFirst;
		if (anOffset < aBlockSize && anOffset % mItemSize == 0)
			return true;
	}
	return false;
}

bool TodAllocator::IsPointerOnFreeList(void* theItem)
{
	for (void* anItem = mFreeList; anItem; anItem = *static_cast<void**>(anItem))
	{
		if (anItem == theItem)
			return true;
	}
	return false;
}

void TodAllocator::FreeAll()
{
	// Grow uses the game's operator new[] (0x60AE9B). GameNewOperator supplies the matching delete[].
	while (mBlockList)
	{
		void* aBlock = mBlockList;
		mBlockList = *static_cast<void**>(aBlock);
		::operator delete[](aBlock);
	}
	mFreeList = nullptr;
	mTotalItems = 0;
}

void TodAllocator::Dispose()
{
	FreeAll();
}
