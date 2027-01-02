#pragma once
#include "ModInterface.h"
#include "ModType.h"

// 共享头文件中声明。表名和接口标识在不同 DLL 间使用同一个全名，不比较 RTTI 或字符串地址。
template<class T>
struct ModRegistry
{
	using EntryType = T;
	const char* mName;
	const char* mContract;
	int mMinVersion = 1;
};

// 注册时传入的引用应至少保留到 AfterRegistration。音效编号随声音设备变化，使用前再取一次。
struct ModTypeReference
{
	int mType = -1;
	const int* mSoundId = nullptr;

	int Get() const { return mSoundId ? *mSoundId : mType; }
	bool IsAvailable() const { return Get() >= 0; }
};

// 只有存档使用的名字确实已经失效时才询问。原名、回调返回的名字均不保存到新存档。
struct MissingMapping
{
	ModType mKind;
	const char* mOldName; // ModId:TypeId
};
