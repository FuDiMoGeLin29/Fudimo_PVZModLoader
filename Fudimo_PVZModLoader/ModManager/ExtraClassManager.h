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
	std::vector<uint8_t> mData;
public:
	static void Init();
	void RegisterExtraClass(const std::string& theModId, size_t theSize);
	void Alloc(unsigned int theMaxSize);
	void Free();
	void Clear(int theIndex);
	size_t getSize(const char* theModId) const;
	void* getPointer(int theIndex, const char* theModId);
	void setData(int theIndex, const void* theData, size_t theSize, const char* theModId);
	void setSize(const char* theModId, size_t theSize);

	//图鉴、选卡等临时对象不在关卡数组中，其末尾也没有 DataArray 的 ID。
	template<typename T>
	static int GetObjectIndex(const DataArray<T>& theObjects, T* theObject)
	{
		if (theObjects.mBlock == nullptr || theObjects.mMaxUsedCount > theObjects.mMaxSize)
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
