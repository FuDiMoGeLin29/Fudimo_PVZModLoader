#pragma once
#include "ModInterface.h"
#include "ModType.h"

/// <summary>
/// 声明跨 Mod 共享的强类型注册表。
/// </summary>
/// <typeparam name="T">表中条目实现的 ModInterface 派生接口。</typeparam>
/// <remarks>建议在共享头文件中定义，使用相同的表全名和接口标识进行匹配。框架按文本比较，无需共享 RTTI 或字符串地址。</remarks>
template<class T>
struct ModRegistry
{
	/// <summary>当前注册表使用的条目接口类型。</summary>
	typedef T EntryType;
	/// <summary>供各 Mod 查找同一张表的完整名称。</summary>
	const char* mName;
	/// <summary>约定条目类型和调用方式的接口标识。</summary>
	const char* mContract;
	/// <summary>注册表要求的最低条目接口版本。</summary>
	int mMinVersion = 1;
};

/// <summary>
/// 保存框架解析后的类型引用。
/// </summary>
/// <remarks>注册时传入的引用至少保留到 AfterRegistration。音效编号可能随声音设备变化，播放前请重新调用 Get。</remarks>
struct ModTypeReference
{
	/// <summary>已解析的类型编号，-1 表示尚未取得有效编号。</summary>
	int mType = -1;
	/// <summary>可随设备重建而更新的音效编号地址，存在时优先读取。</summary>
	const int* mSoundId = nullptr;

	/// <summary>
	/// 读取当前可用的类型或音效编号。
	/// </summary>
	/// <returns>优先返回 mSoundId 指向的最新编号，否则返回 mType。</returns>
	int Get() const { return mSoundId ? *mSoundId : mType; }
	/// <summary>
	/// 判断引用是否已解析为有效编号。
	/// </summary>
	/// <returns>Get 返回非负编号时为 true。</returns>
	bool IsAvailable() const { return Get() >= 0; }
};

/// <summary>
/// 读取存档时无法按原稳定名称找到的类型。
/// </summary>
/// <remarks>原名称仍有效时不会请求替代映射。新存档按最终类型的稳定名称保存。</remarks>
struct MissingMapping
{
	/// <summary>存档引用的对象类别。</summary>
	ModType mKind;
	/// <summary>已失效的完整稳定名称，格式为 ModId:TypeId。</summary>
	const char* mOldName;
};
