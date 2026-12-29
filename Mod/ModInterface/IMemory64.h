#pragma once
#include "Internal/ModInterface.h"
#include "Internal/Memory64Stats.h"

// 只在本次游戏中有效。ID 不是指针，也不能作为存档数据。0 表示分配失败。
using Memory64ID = uint64_t;

class IMemory64 : public ModInterface
{
public:
	virtual int GetVTableVersion() override { return 1; }

	// 先预留，再按访问范围提交。即使 Allocate 成功，读写仍可能因内存不足而失败。
	virtual Memory64ID Allocate(uint64_t theSize) = 0;
	virtual uint64_t GetSize(Memory64ID theID) = 0;
	virtual bool Read(Memory64ID theID, uint64_t theOffset, void* theBuffer, uint32_t theSize) = 0;
	virtual bool Write(Memory64ID theID, uint64_t theOffset, const void* theBuffer, uint32_t theSize) = 0;
	virtual bool Release(Memory64ID theID) = 0;
	virtual bool GetStats(Memory64Stats& theStats) = 0;

	// 资源加载完成后，在游戏线程调用。相对路径先查 PAK，再查本 Mod 和原版目录。
	// 返回只读块，使用 Read / GetSize / Release。不存在、空文件或打开失败返回 0。
	virtual Memory64ID OpenResource(const char* theFileName) = 0;
};
