#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModResourcePack.h"

// 供使用自定义格式和缓存的 Mod 使用。资源信息仅在此次调用内有效。
// Prepare 可以按原路径试读新文件，准备失败返回 false。只在 Commit 切换正在使用的资源。
class IResourceReloadListener : public ModInterface
{
public:
	virtual int GetVTableVersion() override { return 1; }
	virtual bool Prepare(const ResourceReload& theReload) = 0;
	virtual void Commit() = 0;
	virtual void Rollback() = 0;
};
