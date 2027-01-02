#pragma once

/// <summary>
/// 资源覆盖项的种类，File 对应文件，Text 对应文字键。
/// </summary>
enum class ResourceChangeKind
{
	/// <summary>以资源相对路径定位的文件。</summary>
	File,
	/// <summary>以字符串键定位的文字。</summary>
	Text
};

/// <summary>
/// 本轮资源重载中发生变化的一项覆盖。
/// </summary>
struct ResourceChange
{
	/// <summary>发生变化的资源类别。</summary>
	ResourceChangeKind mKind;
	/// <summary>资源的原归属，原版填 pvz，Mod 资源填目标 ModId。</summary>
	const char* mTarget;
	/// <summary>文件的相对路径或文本的字符串键。</summary>
	const char* mName;
	/// <summary>当前提供覆盖的资源包标识。为空表示覆盖已移除，恢复正常读取。</summary>
	const char* mProvider;
};

/// <summary>
/// 一次资源重载的版本和变更列表。
/// </summary>
struct ResourceReload
{
	/// <summary>本次重载后的资源版本号。</summary>
	unsigned int mRevision;
	/// <summary>本轮发生变化的覆盖项，只在回调期间使用。</summary>
	const ResourceChange* mChanges;
	/// <summary>mChanges 中的有效项数。</summary>
	int mCount;
};
