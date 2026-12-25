// Win32 offline test. Seed one game-shaped block so Alloc does not call the 1051 executable.
#include "PVZ/TodLib/TodList.h"
#include <cassert>
#include <cstdio>
#include <utility>

static TodAllocator gAllocator;

TodAllocator* FindGlobalAllocator(int theSize)
{
	assert(theSize == gAllocator.mItemSize);
	return &gAllocator;
}

static void AddBlock(TodAllocator& theAllocator)
{
	const size_t aBytes = sizeof(void*) + theAllocator.mGrowCount * theAllocator.mItemSize;
	void* aBlock = ::operator new[](aBytes);
	*static_cast<void**>(aBlock) = theAllocator.mBlockList;
	theAllocator.mBlockList = aBlock;
	auto aSlot = static_cast<char*>(aBlock) + sizeof(void*);
	for (int i = 0; i < theAllocator.mGrowCount; ++i)
	{
		*reinterpret_cast<void**>(aSlot) = theAllocator.mFreeList;
		theAllocator.mFreeList = aSlot;
		aSlot += theAllocator.mItemSize;
	}
}

static void CheckOrder(TodList<int>& theList, const int* theValues, int theSize)
{
	assert(theList.GetSize() == theSize);
	auto aForward = theList.GetHeadIter();
	auto aBackward = theList.GetTailIter();
	for (int i = 0; i < theSize; ++i)
	{
		assert(aForward && aBackward);
		assert(theList.GetNextIter(aForward) == theValues[i]);
		assert(theList.GetPrevIter(aBackward) == theValues[theSize - 1 - i]);
	}
	assert(!aForward && !aBackward);
}

struct TestValue
{
	static inline int sCount = 0;
	static inline bool sThrow = false;
	int mValue;

	TestValue(int theValue) : mValue(theValue) { ++sCount; }
	TestValue(const TestValue& theValue) : mValue(theValue.mValue)
	{
		if (sThrow)
			throw 1;
		++sCount;
	}
	~TestValue() { --sCount; }
};

int main()
{
	static_assert(sizeof(TodList<int>) == 0x10 && sizeof(TodListNode<int>) == 0xC);
	static_assert(sizeof(TodAllocator) == 0x14);
	gAllocator.Initialize(16, sizeof(TodListNode<int>));
	AddBlock(gAllocator);
	AddBlock(gAllocator);
	assert(!gAllocator.Alloc(gAllocator.mItemSize + 1));
	void* aSlot = gAllocator.Calloc(gAllocator.mItemSize);
	assert(aSlot && gAllocator.IsPointerFromAllocator(aSlot));
	assert(!gAllocator.IsPointerFromAllocator(static_cast<char*>(aSlot) + 1));
	assert(!gAllocator.IsPointerOnFreeList(aSlot) && !*static_cast<int*>(aSlot));
	gAllocator.Free(aSlot, gAllocator.mItemSize);
	assert(gAllocator.IsPointerOnFreeList(aSlot));
	{
		TodList<int> aList;
		aList.AddHead(2);
		assert(aList.mHead == aSlot);
		aList.AddHead(1);
		aList.AddTail(4);
		aList.InsertBefore(aList.Find(4), 3);
		const int aValues[] = { 1, 2, 3, 4 };
		CheckOrder(aList, aValues, 4);
		TodList<int> aCopy(aList);
		CheckOrder(aCopy, aValues, 4);
		assert(aCopy.mHead != aList.mHead);
		assert(aCopy.RemoveAt(aCopy.Find(3)) == aCopy.mTail);
		assert(aCopy.RemoveHead() == 1 && aCopy.RemoveTail() == 4);
		assert(aCopy.GetHead() == 2 && aCopy.GetTail() == 2);
		aCopy = aList;
		aList.RemoveAll();
		assert(aList.IsEmpty());
		TodList<int> aMoved(std::move(aCopy));
		assert(aCopy.IsEmpty());
		CheckOrder(aMoved, aValues, 4);
		aMoved.InsertList(aMoved.Find(3), aMoved);
		const int aTwice[] = { 1, 2, 1, 2, 3, 4, 3, 4 };
		CheckOrder(aMoved, aTwice, 8);
		assert(gAllocator.mTotalItems == 8);
	}
	assert(gAllocator.mTotalItems == 0);
	{
		TodList<TestValue> aList(&gAllocator);
		aList.AddHead(1);
		TestValue::sThrow = true;
		try
		{
			aList.AddTail(2);
			assert(false);
		}
		catch (int)
		{
			assert(aList.GetSize() == 1 && TestValue::sCount == 1 && gAllocator.mTotalItems == 1);
		}
	}
	assert(TestValue::sCount == 0 && gAllocator.mTotalItems == 0);
	gAllocator.Dispose();
	assert(!gAllocator.mFreeList && !gAllocator.mBlockList);
	std::puts("TodAllocator and TodList passed.");
}
