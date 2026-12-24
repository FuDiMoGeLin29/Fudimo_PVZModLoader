#ifndef __DATAARRAY_H__
#define __DATAARRAY_H__

#include <new>
#include <stdint.h>
#include <string.h>
#include "TodDebug.h"
#include "TodCommon.h"

enum 
{
	DATA_ARRAY_INDEX_MASK = 65535,
	DATA_ARRAY_KEY_MASK = -65536,
	DATA_ARRAY_KEY_SHIFT = 16,
	DATA_ARRAY_MAX_SIZE = 65536,
	DATA_ARRAY_KEY_FIRST = 1,
	// 空闲链尾等于 mMaxUsedCount。65536 会占用 ID 的高 16 位，被原版误认成存活对象。
	DATA_ARRAY_SLOT_LIMIT = DATA_ARRAY_INDEX_MASK
};

// Loader 和 Mod 可能分别创建、扩容和释放同一个池。管理信息放在块前，
// 不改变原版 DataArray 的大小、对象步长或 ID，也不依赖某个 DLL 的全局表。
namespace DataArrayStorage
{
	struct alignas(16) Header
	{
		unsigned int mMagic;
		unsigned int mLimit;
		size_t mStride;
	};

	inline Header* Find(void* theBlock)
	{
		MEMORY_BASIC_INFORMATION info{};
		if (!theBlock || !VirtualQuery(theBlock, &info, sizeof(info)) ||
			info.Type != MEM_PRIVATE || info.State != MEM_COMMIT ||
			info.BaseAddress != info.AllocationBase || info.Protect != PAGE_READWRITE)
			return nullptr;

		auto header = static_cast<Header*>(info.AllocationBase);
		return header + 1 == theBlock && header->mMagic == 0x31414446 ? header : nullptr;
	}

	inline void* Allocate(size_t theStride, unsigned int theCount)
	{
		if (!theStride || theCount > DATA_ARRAY_SLOT_LIMIT ||
			theCount > (SIZE_MAX - sizeof(Header)) / theStride)
			throw std::bad_alloc();

		// 32 位进程的地址空间可能有碎片。优先预留完整范围，失败时减半重试。
		unsigned int limit = DATA_ARRAY_SLOT_LIMIT;
		for (;;)
		{
			if (limit <= (SIZE_MAX - sizeof(Header)) / theStride)
			{
				auto base = VirtualAlloc(nullptr, sizeof(Header) + limit * theStride, MEM_RESERVE, PAGE_NOACCESS);
				if (base)
				{
					if (VirtualAlloc(base, sizeof(Header) + theCount * theStride, MEM_COMMIT, PAGE_READWRITE))
						return new (base) Header{ 0x31414446, limit, theStride } + 1;
					VirtualFree(base, 0, MEM_RELEASE);
					throw std::bad_alloc();
				}
			}
			if (limit == theCount) throw std::bad_alloc();
			limit = limit / 2 > theCount ? limit / 2 : theCount;
		}
	}

	inline bool Reserve(void* theBlock, unsigned int& theCapacity, unsigned int theCount)
	{
		if (!theBlock || theCount > DATA_ARRAY_SLOT_LIMIT) return false;
		if (theCount <= theCapacity) return true;
		auto header = Find(theBlock);
		if (!header || theCount > header->mLimit) return false;

		unsigned int target = theCapacity * 2;
		if (target < theCount) target = theCount;
		if (target > header->mLimit) target = header->mLimit;
		auto commit = [header](unsigned int count) {
			return VirtualAlloc(header, sizeof(Header) + count * header->mStride, MEM_COMMIT, PAGE_READWRITE);
		};
		if (!commit(target))
		{
			if (target == theCount || !commit(theCount)) return false;
			target = theCount;
		}
		theCapacity = target;
		return true;
	}

	inline void Release(void* theBlock)
	{
		if (auto header = Find(theBlock))
			VirtualFree(header, 0, MEM_RELEASE);
		else
			::operator delete[](theBlock);
	}
}

template <typename T> class DataArray
{
public:
	class DataArrayItem
	{
	public:
		T					mItem;
		unsigned int		mID;
	};
	
public:
	DataArrayItem*			mBlock;
	unsigned int			mMaxUsedCount;
	unsigned int			mMaxSize;
	unsigned int			mFreeListHead;
	unsigned int			mSize;
	unsigned int			mNextKey;
	const char*				mName;

public:
	DataArray<T>()
	{
		mBlock = nullptr;
		mMaxUsedCount = 0U;
		mMaxSize = 0U;
		mFreeListHead = 0U;
		mSize = 0U;
		mNextKey = 1U;
		mName = nullptr;
	}

	~DataArray<T>()
	{
		DataArrayDispose();
	}

	void DataArrayInitialize(unsigned int theMaxSize, const char* theName)
	{
		TOD_ASSERT(mBlock == nullptr);
		if (mBlock) return;
		static_assert(alignof(DataArrayItem) <= alignof(DataArrayStorage::Header));
		mBlock = static_cast<DataArrayItem*>(DataArrayStorage::Allocate(sizeof(DataArrayItem), theMaxSize));
		mMaxSize = theMaxSize;
		mNextKey = theName && theName[0] && theName[1] ?
			(((theName[1] & 0xF) << 8) | (unsigned char)theName[2]) + 0xD000 : DATA_ARRAY_KEY_FIRST;
		mName = theName;
	}

	void DataArrayDispose()
	{
		if (mBlock != nullptr)
		{
			DataArrayFreeAll();
			DataArrayStorage::Release(mBlock);
			mBlock = nullptr;
			mMaxUsedCount = 0U;
			mMaxSize = 0U;
			mFreeListHead = 0U;
			mSize = 0U;
			mName = nullptr;
		}
	}

	void DataArrayFree(T* theItem)
	{
		DataArrayItem* aItem = (DataArrayItem*)theItem;
		TOD_ASSERT(DataArrayGet(aItem->mID) == theItem, "Failed: DataArrayFree(0x%x) in %s", theItem, mName);
		theItem->~T();
		unsigned int anId = aItem->mID & DATA_ARRAY_INDEX_MASK;
		aItem->mID = mFreeListHead;
		mFreeListHead = anId;
		mSize--;
	}

	void DataArrayFreeAll()
	{
		T* aItem = nullptr;
		while (IterateNext(aItem))
			DataArrayFree(aItem);

		mFreeListHead = 0U;
		mMaxUsedCount = 0U;
	}

	inline unsigned int DataArrayGetID(T* theItem)
	{
		DataArrayItem* aItem = (DataArrayItem*)theItem;
		TOD_ASSERT(DataArrayGet(aItem->mID) == theItem, "Failed: DataArrayGetID(0x%x) for %s", theItem, mName);
		return aItem->mID;
	}

	bool IterateNext(T*& theItem)
	{
		DataArray<T>::DataArrayItem* aItem = (DataArray<T>::DataArrayItem*)theItem;
		if (aItem == nullptr)
			aItem = &mBlock[0];
		else
			aItem++;

		DataArray<T>::DataArrayItem* aLast = &mBlock[mMaxUsedCount];
		while ((unsigned int)aItem < (unsigned int)aLast)
		{
			if (aItem->mID & DATA_ARRAY_KEY_MASK)
			{
				theItem = (T*)aItem;
				return true;
			}
			aItem++;
		}

		theItem = (T*)-1;
		return false;
	}

	// theMaxSize 是初始容量。预留空间不足或传入外部固定数组时，扩容失败且不移动对象。
	bool Reserve(unsigned int theCount)
	{
		return DataArrayStorage::Reserve(mBlock, mMaxSize, theCount);
	}

	bool CanAlloc() const
	{
		if (!mBlock || mSize > mMaxUsedCount || mMaxUsedCount > mMaxSize ||
			mFreeListHead > mMaxUsedCount || mSize >= DATA_ARRAY_SLOT_LIMIT)
			return false;
		if (mFreeListHead < mMaxUsedCount)
			return mSize < mMaxUsedCount && mBlock[mFreeListHead].mID <= mMaxUsedCount;
		if (mSize != mMaxUsedCount) return false;
		if (mSize < mMaxSize) return true;
		auto header = DataArrayStorage::Find(mBlock);
		return header && mSize < header->mLimit;
	}

	// 优先复用空闲槽位。无法提交更多内存时返回 nullptr，已有对象和 ID 不变。
	T* DataArrayAlloc()
	{
		if (!CanAlloc() || !Reserve(mSize + 1)) return nullptr;
		unsigned int aNext = mMaxUsedCount;
		if (mFreeListHead == mMaxUsedCount)
			mFreeListHead = ++mMaxUsedCount;
		else
		{
			aNext = mFreeListHead;
			mFreeListHead = mBlock[mFreeListHead].mID;
		}

		DataArray<T>::DataArrayItem* aNewItem = &mBlock[aNext];
		memset(aNewItem, 0, sizeof(DataArrayItem));
		aNewItem->mID = (mNextKey++ << DATA_ARRAY_KEY_SHIFT) | aNext;
		if (mNextKey == DATA_ARRAY_MAX_SIZE) mNextKey = 1;
		mSize++;

		try
		{
			::new (aNewItem) T();
		}
		catch (...)
		{
			aNewItem->mID = mFreeListHead;
			mFreeListHead = aNext;
			--mSize;
			throw;
		}
		return (T*)aNewItem;
	}

	T* DataArrayTryToGet(unsigned int theId)
	{
		if (!mBlock || !(theId & DATA_ARRAY_KEY_MASK) || (theId & DATA_ARRAY_INDEX_MASK) >= mMaxUsedCount)
			return nullptr;

		DataArrayItem* aBlock = &mBlock[theId & DATA_ARRAY_INDEX_MASK];
		return aBlock->mID == theId ? &aBlock->mItem : nullptr;
	}

	T* DataArrayGet(unsigned int theId)
	{
		TOD_ASSERT(DataArrayTryToGet(theId) != nullptr, "Failed: DataArrayGet(0x%x) for %s", theId, mName);
		return &mBlock[theId & DATA_ARRAY_INDEX_MASK].mItem;
	}
};

#endif