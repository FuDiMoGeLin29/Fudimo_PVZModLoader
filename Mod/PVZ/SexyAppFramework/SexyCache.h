#pragma once
#include "CritSect.h"
#include "../PVZForward.h"

namespace Sexy
{
class SexyCacheData
{
public:
	int mVersion;	// +0x0
	HWND__* mHWnd;	// +0x4
	int mCachedItemCount;	// +0x8
	int mCacheSize;	// +0xC

};
}

namespace Sexy
{
class SexyCache
{
public:
	Sexy::CritSect mCritSect;	// +0x0
	Sexy::SexyCacheData mSexyCacheData;	// +0x18
	unsigned int mSexyCacheMessage;	// +0x28
	UnknownClass<0xC> mAllocDataMap;	// +0x2C

	SexyCache();  // 0x5BA850
	static void Connected();  // 0x5BA920
	static void Disconnect();  // 0x5BA930
	static bool GetData(const std_string_PVZ& theFilePath, const std_string_PVZ& theCacheName, void** theData, int* theDataSize);  // 0x5BA940
	static void FreeGetData(void* theData);  // 0x5BAB50
	static void SetFileDeps(const std_string_PVZ& theFilePath, const std_string_PVZ& theCacheName, const std_string_PVZ& theDependFileName);  // 0x5BAC30
	static void* AllocSetData(const std_string_PVZ& theFilePath, const std_string_PVZ& theCacheName, int theDataSize);  // 0x5BACA0
	static void FreeSetData(void* theData);  // 0x5BAE00
	static bool SetData(void* theData);  // 0x5BAEF0
};
}

namespace Sexy
{
class SexyCacheReq
{
public:
	char mFilePath[256];	// +0x0
	char mCacheName[256];	// +0x100
	char mUnknown[256];	// +0x200
	int mDataSize;	// +0x300

};
}
