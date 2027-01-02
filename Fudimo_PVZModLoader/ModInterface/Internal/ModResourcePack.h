#pragma once

enum class ResourceChangeKind { File, Text };

struct ResourceChange
{
	ResourceChangeKind mKind;
	const char* mTarget;     // pvz 或目标 ModId
	const char* mName;       // 相对路径或文字键
	const char* mProvider;   // 新提供方。为空表示移除覆盖，恢复正常读取
};

struct ResourceReload
{
	unsigned int mRevision;
	const ResourceChange* mChanges;
	int mCount;
};
