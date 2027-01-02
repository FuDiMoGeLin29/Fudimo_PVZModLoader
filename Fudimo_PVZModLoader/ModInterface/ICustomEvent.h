#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModType.h"

/// <summary>
/// 同步接收发布方和监听方约定的自定义事件数据。
/// </summary>
class ICustomEvent : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
	/// <summary>
	/// 接收一条具名自定义事件。
	/// </summary>
	/// <param name="theName">包含发布方命名空间的事件全名。</param>
	/// <param name="theData">由发布方持有的事件数据，仅在本次回调中有效。</param>
	/// <returns>返回 true 请求取消操作并停止常规分发，返回 false 继续传递。</returns>
	virtual bool OnEvent(const char* theName, ModInterface* theData) = 0;
};
