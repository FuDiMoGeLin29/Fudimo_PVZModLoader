#pragma once
#include <stdint.h>

/// <summary>
/// 当前游戏实例在 64 位辅助进程中的共享数据统计。
/// </summary>
/// <remarks>各容量字段表示逻辑字节数，不代表物理内存占用。已离开共享区的数据不计入。</remarks>
struct Memory64Stats
{
	/// <summary>Mod 直接申请的共享数据字节数。</summary>
	uint64_t mModBytes = 0;
	/// <summary>共享资源包归档所占的字节数。</summary>
	uint64_t mArchiveBytes = 0;
	/// <summary>共享地图格子数据所占的字节数。</summary>
	uint64_t mMapBytes = 0;
	/// <summary>闲置预览帧、普通贴图及动画图集共享的像素字节数。</summary>
	uint64_t mFrameBytes = 0;
	/// <summary>共享文件数据所占的字节数。</summary>
	uint64_t mFileBytes = 0;
	/// <summary>当前共享数据块的数量。</summary>
	uint32_t mBlockCount = 0;
	/// <summary>为本次游戏提供共享内存的辅助进程 ID。</summary>
	uint32_t mProcessId = 0;
};
