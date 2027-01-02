#pragma once
#include "IMemory64.h"

/// <summary>
/// 按调用方取得 64 位内存扩展接口。
/// </summary>
/// <remarks>可以缓存此查询入口。不同 Mod 获得的块访问接口相互独立。</remarks>
class IMemory64Api : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }

	/// <summary>
	/// 取得调用方专用的内存块访问接口。
	/// </summary>
	/// <returns>当前 Mod 的 IMemory64。扩展未启用、辅助进程不可用或调用方未登记时返回 nullptr。</returns>
	IMemory64* GetMemory64()
	{
		// 标记位于调用方 DLL 中，避免内联或尾调用改变归属。
		static char aMarker;
		return QueryMemory64(&aMarker);
	}

private:
	/// <summary>
	/// 按调用模块定位内存访问权限。
	/// </summary>
	/// <param name="theCaller">位于调用方 DLL 内的标记地址。</param>
	/// <returns>所属 Mod 的访问接口，无法定位或服务不可用时为 nullptr。</returns>
	virtual IMemory64* QueryMemory64(void* theCaller) = 0;
};
