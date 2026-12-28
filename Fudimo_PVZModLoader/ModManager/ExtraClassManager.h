#pragma once
#include <stdint.h>
#include <map>
#include <string>
#include <vector>

template<typename T> class DataArray;

enum class ObjectSaveFormat
{
	Original,
	OBJ1
};

class ExtraClassManager
{
private:
	struct ModExtraClass
	{
		size_t mOffset;
		size_t mSize;
	};
	std::map<std::string, ModExtraClass> mModExtraClasses;
	size_t mExtraClassAllSize = 0;
	// 仅按访问到的槽位分块分配。外层 vector 扩容时，已返回的块内指针保持有效。
	static constexpr size_t ITEMS_PER_BLOCK = 64;
	std::vector<std::vector<uint8_t>> mBlocks;
	const unsigned int* mCapacity = nullptr;
	uint8_t* GetSlot(int theIndex, bool theCreate);
	// 旧 Board 可能延迟到新关卡创建之后才析构。用数组本身标识所属关卡，
	// 因为析构回调执行时 mBlock 可能已经被清空。
	const void* mOwner = nullptr;
	void Alloc(const unsigned int& theMaxSize, const void* theOwner);
	void Free(const void* theOwner);
public:
	// Keep the registered offsets and sizes, swap only this world's allocations.
	void SwapStorage(ExtraClassManager& other) noexcept
	{
		mBlocks.swap(other.mBlocks);
		std::swap(mCapacity, other.mCapacity);
		std::swap(mOwner, other.mOwner);
	}
	static void Init();
	void RegisterExtraClass(const std::string& theModId, size_t theSize);
	template<typename T>
	void Alloc(const DataArray<T>& theObjects)
	{
		Alloc(theObjects.mMaxSize, &theObjects);
	}

	template<typename T>
	void Free(const DataArray<T>& theObjects)
	{
		Free(&theObjects);
	}

	template<typename T>
	void Clear(const DataArray<T>& theObjects, T* theObject)
	{
		Clear(GetObjectIndex(theObjects, theObject));
	}

	void Clear(int theIndex);
	size_t getSize(const char* theModId) const;
	void* getPointer(int theIndex, const char* theModId);
	void setData(int theIndex, const void* theData, size_t theSize, const char* theModId);
	void setSize(const char* theModId, size_t theSize);

	//图鉴、选卡等临时对象不在关卡数组中，其末尾也没有 DataArray 的 ID。
	template<typename T>
	int GetObjectIndex(const DataArray<T>& theObjects, T* theObject) const
	{
		if (mOwner != &theObjects || theObject == nullptr || theObjects.mBlock == nullptr || theObjects.mMaxUsedCount > theObjects.mMaxSize)
		{
			return -1;
		}
		uintptr_t aOffset = (uintptr_t)theObject - (uintptr_t)theObjects.mBlock;
		size_t aSize = sizeof(*theObjects.mBlock);
		size_t anIndex = aOffset / aSize;
		if (aOffset % aSize != 0 || anIndex >= theObjects.mMaxUsedCount ||
			(theObjects.mBlock[anIndex].mID >> 16) == 0)
		{
			return -1;
		}
		return (int)anIndex;
	}
};
