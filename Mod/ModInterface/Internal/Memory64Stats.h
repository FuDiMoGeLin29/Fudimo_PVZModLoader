#pragma once
#include <stdint.h>

// 当前游戏实例的逻辑容量（字节），不是物理内存占用量。已离开共享区的数据不计入。
struct Memory64Stats
{
	uint64_t mModBytes = 0;
	uint64_t mArchiveBytes = 0;
	uint64_t mMapBytes = 0;
	uint64_t mFrameBytes = 0; // 闲置预览帧、普通贴图和动画图集的共享像素
	uint64_t mFileBytes = 0;
	uint32_t mBlockCount = 0;
	uint32_t mProcessId = 0;
};
