#pragma once
#include "../PVZForward.h"
#ifndef __TODLIST_H__
#define __TODLIST_H__

#define MAX_GLOBAL_ALLOCATORS 128

#include "TodCommon.h"
#include "TodDebug.h"
#include <new>
#include <utility>

struct TodAllocator
{
    void*				mFreeList;
    void*				mBlockList;
    int					mGrowCount;
    int					mTotalItems;
    int					mItemSize;

	void Initialize(int theGrowCount, int theItemSize);
	void Dispose();
	void FreeAll();
	void* Alloc(int theItemSize);
	void* Calloc(int theItemSize);
	void Free(void* theItem, int theItemSize);
	void Grow();  // 0x4438C0
	bool IsPointerFromAllocator(void* theItem);
	bool IsPointerOnFreeList(void* theItem);
};

template <typename T> class TodListNode
{
public:
	T					mValue;
	TodListNode<T>*		mNext;
	TodListNode<T>*		mPrev;
};

template <typename T> class TodList
{
public:
    using value_type        = T;
    using size_type         = int;
    using node_type         = TodListNode<value_type>;
    using node_pointer      = node_type*;
    using iterator          = void*;
    using reference         = value_type&;
    using const_reference   = const value_type&;

public:
    node_pointer		    mHead;
    node_pointer		    mTail;
    size_type			    mSize;
	TodAllocator*		    mpAllocator;

public:
	TodList(TodAllocator* theAllocator = nullptr) :
		mHead(nullptr), mTail(nullptr), mSize(0), mpAllocator(theAllocator)
	{
	}

	TodList(const TodList& theList) : TodList(theList.mpAllocator)
	{
		InsertList(nullptr, theList);
	}

	TodList(TodList&& theList) noexcept : TodList()
	{
		*this = std::move(theList);
	}

	~TodList()
	{
		RemoveAll();
	}

	void SetAllocator(TodAllocator* theAllocator)
	{
		if (IsEmpty())
			mpAllocator = theAllocator;
	}

	TodList& operator=(const TodList& theList)
	{
		if (this != &theList)
			*this = TodList(theList);
		return *this;
	}

	TodList& operator=(TodList&& theList) noexcept
	{
		if (this != &theList)
		{
			RemoveAll();
			mHead = std::exchange(theList.mHead, nullptr);
			mTail = std::exchange(theList.mTail, nullptr);
			mSize = std::exchange(theList.mSize, 0);
			mpAllocator = theList.mpAllocator;
		}
		return *this;
	}

	size_type GetSize() const { return mSize; }
	bool IsEmpty() const { return mSize == 0; }
	reference GetHead() { return mHead->mValue; }
	reference GetTail() { return mTail->mValue; }
	const_reference GetHead() const { return mHead->mValue; }
	const_reference GetTail() const { return mTail->mValue; }

	void AddHead(const_reference theHead)
	{
		InsertBefore(mHead, theHead);
	}

	void AddTail(const_reference theTail)
	{
		InsertBefore(nullptr, theTail);
	}

	value_type RemoveHead()
	{
		value_type aValue = GetHead();
		RemoveAt(mHead);
		return aValue;
	}

	value_type RemoveTail()
	{
		value_type aValue = GetTail();
		RemoveAt(mTail);
		return aValue;
	}

	iterator InsertBefore(iterator theWhere, const_reference theItem)
	{
		if (!mpAllocator)
			mpAllocator = FindGlobalAllocator(sizeof(node_type));

		void* aSlot = mpAllocator->Alloc(sizeof(node_type));
		if (!aSlot)
			throw std::bad_alloc();

		node_pointer aNext = static_cast<node_pointer>(theWhere);
		node_pointer aPrev = aNext ? aNext->mPrev : mTail;
		node_pointer aNode;
		try
		{
			aNode = ::new (aSlot) node_type{ theItem, aNext, aPrev };
		}
		catch (...)
		{
			mpAllocator->Free(aSlot, sizeof(node_type));
			throw;
		}

		if (aPrev)
			aPrev->mNext = aNode;
		else
			mHead = aNode;
		if (aNext)
			aNext->mPrev = aNode;
		else
			mTail = aNode;
		++mSize;
		return aNode;
	}

	void InsertList(iterator theWhere, const TodList& theList)
	{
		if (this == &theList)
		{
			InsertList(theWhere, TodList(theList));
			return;
		}

		for (node_pointer aNode = theList.mHead; aNode; aNode = aNode->mNext)
			InsertBefore(theWhere, aNode->mValue);
	}

	iterator RemoveAt(iterator theWhere)
	{
		node_pointer aNode = static_cast<node_pointer>(theWhere);
		if (!aNode)
			return nullptr;

		node_pointer aNext = aNode->mNext;
		node_pointer aPrev = aNode->mPrev;
		if (aPrev)
			aPrev->mNext = aNext;
		else
			mHead = aNext;
		if (aNext)
			aNext->mPrev = aPrev;
		else
			mTail = aPrev;

		--mSize;
		aNode->~node_type();
		mpAllocator->Free(aNode, sizeof(node_type));
		return aNext;
	}

	iterator Find(const_reference theItem) const
	{
		for (node_pointer aNode = mHead; aNode; aNode = aNode->mNext)
		{
			if (aNode->mValue == theItem)
				return aNode;
		}
		return nullptr;
	}

	iterator GetHeadIter() const { return mHead; }
	iterator GetTailIter() const { return mTail; }

	reference GetNextIter(iterator& theIter)
	{
		node_pointer aNode = static_cast<node_pointer>(theIter);
		theIter = aNode->mNext;
		return aNode->mValue;
	}

	reference GetPrevIter(iterator& theIter)
	{
		node_pointer aNode = static_cast<node_pointer>(theIter);
		theIter = aNode->mPrev;
		return aNode->mValue;
	}

	void RemoveAll()
	{
		while (mHead)
			RemoveAt(mHead);
	}
};

#endif
