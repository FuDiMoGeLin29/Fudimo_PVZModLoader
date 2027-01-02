#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModResourcePack.h"

/// <summary>
/// 在资源包重载时更新自定义资源及缓存。
/// </summary>
/// <remarks>先在 Prepare 中准备候选资源，只有整轮成功才在 Commit 中切换。</remarks>
class IResourceReloadListener : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 按候选资源映射试读新文件并准备缓存。
	/// </summary>
	/// <param name="theReload">本次资源重载的变更信息，仅在回调内有效。</param>
	/// <returns>准备成功返回 true，返回 false 使本轮重载失败。</returns>
	/// <remarks>可以沿用原路径读取候选文件，在 Commit 中再替换现用资源。</remarks>
	virtual bool Prepare(const ResourceReload& theReload) = 0;
	/// <summary>
	/// 启用准备完毕的资源和缓存。
	/// </summary>
	virtual void Commit() = 0;
	/// <summary>
	/// 释放本次准备的候选资源，继续使用原有缓存。
	/// </summary>
	virtual void Rollback() = 0;
};
