#pragma once
#include "Internal/ModInterface.h"
#include "Internal/Memory64Stats.h"

/// <summary>
/// 当前 Mod 在本次游戏中的内存块标识。
/// </summary>
/// <remarks>0 表示无效。此值不能作为指针访问，也不能保存到下次游戏。</remarks>
typedef uint64_t Memory64ID;

/// <summary>
/// 在当前 Mod 名下管理 64 位辅助进程中的数据块。
/// </summary>
/// <remarks>通过 GetMemory64 取得。使用块标识和字节偏移访问内容，用完后调用 Release。</remarks>
class IMemory64 : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return 1; }

	/// <summary>
	/// 在辅助进程中预留一块可读写的内存。
	/// </summary>
	/// <param name="theSize">要预留的字节数。</param>
	/// <returns>新分配的内存块标识，失败返回 0。</returns>
	/// <remarks>内存按实际访问范围提交。预留成功后读写仍可能因内存不足而失败。</remarks>
	virtual Memory64ID Allocate(uint64_t theSize) = 0;
	/// <summary>
	/// 查询内存块的逻辑大小。
	/// </summary>
	/// <param name="theID">属于当前 Mod 的有效内存块标识。</param>
	/// <returns>块容量的字节数，标识无效时返回 0。</returns>
	virtual uint64_t GetSize(Memory64ID theID) = 0;
	/// <summary>
	/// 从指定偏移读取内存块内容。
	/// </summary>
	/// <param name="theID">属于当前 Mod 的有效内存块标识。</param>
	/// <param name="theOffset">从块首地址算起的字节偏移，从 0 开始。</param>
	/// <param name="theBuffer">接收数据的本地缓冲区，容量至少为 theSize 字节。</param>
	/// <param name="theSize">本次读取的字节数。</param>
	/// <returns>成功读取指定范围返回 true，读取失败返回 false。</returns>
	virtual bool Read(Memory64ID theID, uint64_t theOffset, void* theBuffer, uint32_t theSize) = 0;
	/// <summary>
	/// 从指定偏移更新可写内存块。
	/// </summary>
	/// <param name="theID">属于当前 Mod 的有效内存块标识。</param>
	/// <param name="theOffset">从块首地址算起的字节偏移，从 0 开始。</param>
	/// <param name="theBuffer">包含待写数据的本地缓冲区。</param>
	/// <param name="theSize">本次写入的字节数。</param>
	/// <returns>写入成功返回 true，块为只读、范围越界或传输失败时返回 false。</returns>
	virtual bool Write(Memory64ID theID, uint64_t theOffset, const void* theBuffer, uint32_t theSize) = 0;
	/// <summary>
	/// 释放当前 Mod 持有的内存块或只读资源块。
	/// </summary>
	/// <param name="theID">属于当前 Mod 的有效内存块标识。</param>
	/// <returns>成功释放返回 true，标识无效或已释放时返回 false。</returns>
	/// <remarks>释放后不得继续使用该标识。</remarks>
	virtual bool Release(Memory64ID theID) = 0;
	/// <summary>
	/// 查询本次游戏使用 64 位扩展的情况。
	/// </summary>
	/// <param name="theStats">接收各类内存块的逻辑容量、数量和辅助进程编号。</param>
	/// <returns>成功取得统计返回 true，服务不可用时返回 false。</returns>
	virtual bool GetStats(Memory64Stats& theStats) = 0;

	/// <summary>
	/// 在资源加载完成后从游戏线程打开一个只读资源块。
	/// </summary>
	/// <param name="theFileName">相对于资源目录的文件路径。</param>
	/// <returns>可用于 Read、GetSize 和 Release 的标识。文件不存在、为空或打开失败时返回 0。</returns>
	/// <remarks>先查 PAK，再查当前 Mod 和原版目录。使用完毕后调用 Release。</remarks>
	virtual Memory64ID OpenResource(const char* theFileName) = 0;
};
