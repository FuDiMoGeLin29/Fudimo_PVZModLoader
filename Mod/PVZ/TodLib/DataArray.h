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

private:
	bool HasValidRange() const
	{
		return mBlock && mMaxUsedCount <= mMaxSize && mMaxUsedCount <= DATA_ARRAY_SLOT_LIMIT;
	}

	// 只计算本池的槽号，不解引用外来指针。遍历允许刚释放当前对象后继续。
	int IndexOf(const T* theItem) const
	{
		if (!theItem || !HasValidRange())
			return -1;
		uintptr_t offset = (uintptr_t)theItem - (uintptr_t)mBlock;
		if (offset >= mMaxUsedCount * sizeof(DataArrayItem) || offset % sizeof(DataArrayItem))
			return -1;
		return (int)(offset / sizeof(DataArrayItem));
	}

public:
	void DataArrayFree(T* theItem)
	{
		unsigned int id = DataArrayGetID(theItem);
		if (!id || !mSize) return;
		unsigned int index = id & DATA_ARRAY_INDEX_MASK;
		theItem->~T();
		mBlock[index].mID = mFreeListHead;
		mFreeListHead = index;
		--mSize;
	}

	// 对跨帧保存的对象请传完整 ID，旧对象的槽位可能已经被复用。
	bool DataArrayFreeByID(unsigned int theId)
	{
		auto item = DataArrayTryToGet(theId);
		if (!item || !mSize) return false;
		DataArrayFree(item);
		return true;
	}

	void DataArrayFreeAll()
	{
		T* aItem = nullptr;
		while (IterateNext(aItem))
			DataArrayFree(aItem);

		mFreeListHead = 0U;
		mMaxUsedCount = 0U;
	}

	// 空指针、跨池指针和未占用的槽位都返回空 ID。
	inline unsigned int DataArrayGetID(T* theItem)
	{
		int index = IndexOf(theItem);
		if (index < 0) return 0;
		unsigned int id = mBlock[index].mID;
		return (id & DATA_ARRAY_KEY_MASK) && (id & DATA_ARRAY_INDEX_MASK) == (unsigned int)index ? id : 0;
	}

	bool IterateNext(T*& theItem)
	{
		int index = theItem ? IndexOf(theItem) : -1;
		if ((!theItem || index >= 0) && HasValidRange())
		{
			for (unsigned int i = index + 1; i < mMaxUsedCount; ++i)
			{
				auto id = mBlock[i].mID;
				if ((id & DATA_ARRAY_KEY_MASK) && (id & DATA_ARRAY_INDEX_MASK) == i)
				{
					theItem = &mBlock[i].mItem;
					return true;
				}
			}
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
		if (!HasValidRange() || mSize > mMaxUsedCount || !mNextKey || mNextKey >= DATA_ARRAY_MAX_SIZE ||
			mFreeListHead > mMaxUsedCount || mSize >= DATA_ARRAY_SLOT_LIMIT)
			return false;
		if (mFreeListHead < mMaxUsedCount)
			return mSize < mMaxUsedCount && mBlock[mFreeListHead].mID <= mMaxUsedCount &&
				mBlock[mFreeListHead].mID != mFreeListHead;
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
		if (!HasValidRange() || !(theId & DATA_ARRAY_KEY_MASK) ||
			(theId & DATA_ARRAY_INDEX_MASK) >= mMaxUsedCount)
			return nullptr;

		DataArrayItem* aBlock = &mBlock[theId & DATA_ARRAY_INDEX_MASK];
		return aBlock->mID == theId ? &aBlock->mItem : nullptr;
	}

	T* DataArrayGet(unsigned int theId)
	{
		TOD_ASSERT(DataArrayTryToGet(theId) != nullptr, "Failed: DataArrayGet(0x%x) for %s", theId, mName);
		return DataArrayTryToGet(theId);
	}
};

#endif