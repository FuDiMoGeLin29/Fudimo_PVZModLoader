#pragma once
#include "Internal/ModInterface.h"
#include "IMemory64Api.h"
#include "Internal/SeedBankPage.h"
#include "Internal/ModType.h"
#include "Internal/ModRegistry.h"
#include "Internal/ModEvent.h"
#include "Internal/ModDataCodec.h"
#include "Internal/ModTypeQueries.inl"
#include <Windows.h>

class Board;
class SeedBank;
class SeedPacket;
class IMiniGameMap;
class IExtraClass;
class PlantDefinition;
class ProjectileDefinition;
class ZombieDefinition;
class IModResource;
enum CursorType : int;

/// <summary>
/// 查询已加载的 Mod、运行时类型、扩展接口和场地状态。
/// </summary>
/// <remarks>
/// 不传 ModId 时按调用方所属的 Mod 查询。短名指本 Mod 的条目，跨 Mod 查询使用 ModId:名称。
/// 通过加载器取得的字符串和接口由提供方管理，使用后无需释放。
/// 按对象类别提供 getNewXxxType(typeId) 和 getNewXxxType(modId, typeId)，例如 getNewPlantType("TestPlant")。
/// 需要起始编号时使用 getNewXxxStartType() 或传入 ModId。编号只在本次运行中有效，未找到返回 -1。
/// </remarks>
class IModInformation : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 8;

	/// <summary>
	/// 按当前 DLL 中的标记地址查找调用方的加载索引。
	/// </summary>
	/// <returns>对应的加载索引。纯数据包没有模块句柄，未登记的调用方返回 -1。</returns>
	/// <remarks>不缓存索引，内联和尾调用不会改变归属。</remarks>
	int CallerIndex()
	{
		static const wchar_t aMarker = 0;
		HMODULE aModule = nullptr;
		if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			&aMarker, &aModule)) return -1;

		int aCount = getModCount();
		for (int i = 0; i < aCount; ++i)
			if (getModuleHandle(i) == aModule) return i;
		return -1;
	}
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 8。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 统计当前加载列表中的 Mod 和数据包。
	/// </summary>
	/// <returns>可供按索引查询的条目总数。</returns>
	virtual int getModCount() = 0;
	/// <summary>
	/// 按加载索引获取 Mod 的唯一标识。
	/// </summary>
	/// <param name="index">加载列表中的索引，范围为 0 到 getModCount() - 1。</param>
	/// <returns>唯一标识，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModId(int index) = 0;
	/// <summary>
	/// 按加载索引获取 Mod 的显示名称。
	/// </summary>
	/// <param name="index">加载列表中的索引，范围为 0 到 getModCount() - 1。</param>
	/// <returns>显示名称，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModName(int index) = 0;
	/// <summary>
	/// 按 ModId 获取指定 Mod 的显示名称。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>显示名称，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModName(const char* modId) = 0;
	/// <summary>
	/// 按加载索引获取 Mod 的介绍文本。
	/// </summary>
	/// <param name="index">加载列表中的索引，范围为 0 到 getModCount() - 1。</param>
	/// <returns>介绍文本，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModDescription(int index) = 0;
	/// <summary>
	/// 按 ModId 获取指定 Mod 的介绍文本。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>介绍文本，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModDescription(const char* modId) = 0;
	/// <summary>
	/// 按加载索引获取 Mod 的作者信息。
	/// </summary>
	/// <param name="index">加载列表中的索引，范围为 0 到 getModCount() - 1。</param>
	/// <returns>作者信息，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModAuthor(int index) = 0;
	/// <summary>
	/// 按 ModId 获取指定 Mod 的作者信息。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>作者信息，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModAuthor(const char* modId) = 0;
	/// <summary>
	/// 按加载索引获取 Mod 的版本字符串。
	/// </summary>
	/// <param name="index">加载列表中的索引，范围为 0 到 getModCount() - 1。</param>
	/// <returns>版本字符串，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModVersion(int index) = 0;
	/// <summary>
	/// 按 ModId 获取指定 Mod 的版本字符串。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>版本字符串，未找到对应 Mod时返回 nullptr。</returns>
	/// <remarks>传入 pvz:ModAPI 可以查询加载器支持的 API 版本。</remarks>
	virtual const char* getModVersion(const char* modId) = 0;
	/// <summary>
	/// 按加载索引获取 Mod 的模块句柄。
	/// </summary>
	/// <param name="index">加载列表中的索引，范围为 0 到 getModCount() - 1。</param>
	/// <returns>模块句柄，纯数据包或未找到对应 Mod时返回 nullptr。</returns>
	virtual HMODULE getModuleHandle(int index) = 0;
	/// <summary>
	/// 按 ModId 获取指定 Mod 的模块句柄。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>模块句柄，纯数据包或未找到对应 Mod时返回 nullptr。</returns>
	virtual HMODULE getModuleHandle(const char* modId) = 0;
	/// <summary>
	/// 按加载索引获取 Mod 的DLL 文件名。
	/// </summary>
	/// <param name="index">加载列表中的索引，范围为 0 到 getModCount() - 1。</param>
	/// <returns>DLL 文件名，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModDllName(int index) = 0;
	/// <summary>
	/// 按 ModId 获取指定 Mod 的DLL 文件名。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>DLL 文件名，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModDllName(const char* modId) = 0;
	/// <summary>
	/// 按加载索引获取 Mod 的DLL 所在目录。
	/// </summary>
	/// <param name="index">加载列表中的索引，范围为 0 到 getModCount() - 1。</param>
	/// <returns>DLL 所在目录，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModDllDirectory(int index) = 0;
	/// <summary>
	/// 按 ModId 获取指定 Mod 的DLL 所在目录。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>DLL 所在目录，未找到对应 Mod时返回 nullptr。</returns>
	virtual const char* getModDllDirectory(const char* modId) = 0;
	/// <summary>
	/// 获取调用方 Mod 的唯一标识。
	/// </summary>
	/// <returns>唯一标识，无法识别调用方时返回 nullptr。</returns>
	const char* getModId() { return getModId(CallerIndex()); }
	/// <summary>
	/// 获取调用方 Mod 的显示名称。
	/// </summary>
	/// <returns>显示名称，无法识别调用方时返回 nullptr。</returns>
	const char* getModName() { return getModName(CallerIndex()); }
	/// <summary>
	/// 获取调用方 Mod 的介绍文本。
	/// </summary>
	/// <returns>介绍文本，无法识别调用方时返回 nullptr。</returns>
	const char* getModDescription() { return getModDescription(CallerIndex()); }
	/// <summary>
	/// 获取调用方 Mod 的作者信息。
	/// </summary>
	/// <returns>作者信息，无法识别调用方时返回 nullptr。</returns>
	const char* getModAuthor() { return getModAuthor(CallerIndex()); }
	/// <summary>
	/// 获取调用方 Mod 的版本字符串。
	/// </summary>
	/// <returns>版本字符串，无法识别调用方时返回 nullptr。</returns>
	const char* getModVersion() { return getModVersion(CallerIndex()); }
	/// <summary>
	/// 获取调用方 Mod 的模块句柄。
	/// </summary>
	/// <returns>模块句柄，纯数据包或无法识别调用方时返回 nullptr。</returns>
	HMODULE getModuleHandle() { return getModuleHandle(CallerIndex()); }
	/// <summary>
	/// 获取调用方 Mod 的DLL 文件名。
	/// </summary>
	/// <returns>DLL 文件名，无法识别调用方时返回 nullptr。</returns>
	const char* getModDllName() { return getModDllName(CallerIndex()); }
	/// <summary>
	/// 获取调用方 Mod 的DLL 所在目录。
	/// </summary>
	/// <returns>DLL 所在目录，无法识别调用方时返回 nullptr。</returns>
	const char* getModDllDirectory() { return getModDllDirectory(CallerIndex()); }

	/// <summary>
	/// 取得附加数据访问接口。
	/// </summary>
	/// <returns>由框架持有的 IExtraClass 实例。</returns>
	virtual IExtraClass* getIExtraClass() = 0;
	/// <summary>
	/// 查询当前 Mod 新增子弹的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个子弹编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewProjectileStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增子弹的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个子弹编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewProjectileStartType(const char* modId) = 0;
	/// <summary>
	/// 查询当前 Mod 新增动画的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个动画编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewReanimationStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增动画的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个动画编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewReanimationStartType(const char* modId) = 0;
	/// <summary>
	/// 查询当前 Mod 新增植物的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个植物编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewPlantStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增植物的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个植物编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewPlantStartType(const char* modId) = 0;
	/// <summary>
	/// 查询当前 Mod 新增特殊卡牌的起始编号。
	/// </summary>
	/// <param name="theReturnStartType">接收首个特殊卡牌编号的变量。注册尚未完成时先写入 -1，稍后回填最终编号。</param>
	/// <remarks>特殊卡牌编号排在植物之后。注册期间传入的变量须一直有效到注册完成。找不到 Mod 时写入 -1。</remarks>
	virtual void getNewSpecialSeedCardStartType(int& theReturnStartType) = 0;
	/// <summary>
	/// 查询指定 Mod 新增特殊卡牌的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <param name="theReturnStartType">接收首个特殊卡牌编号的变量。注册尚未完成时先写入 -1，稍后回填最终编号。</param>
	/// <remarks>特殊卡牌编号排在植物之后。注册期间传入的变量须一直有效到注册完成。找不到 Mod 时写入 -1。</remarks>
	virtual void getNewSpecialSeedCardStartType(const char* modId, int& theReturnStartType) = 0;
	/// <summary>
	/// 查询当前 Mod 新增僵尸的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个僵尸编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewZombieStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增僵尸的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个僵尸编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewZombieStartType(const char* modId) = 0;
	/// <summary>
	/// 取得运行时资源接口。
	/// </summary>
	/// <returns>可在游戏加载后补载普通音效的 IModResource 实例。</returns>
	virtual IModResource* getIModResource() = 0;
	/// <summary>
	/// 查询当前 Mod 新增小推车的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个小推车编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewLawnMowerStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增小推车的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个小推车编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewLawnMowerStartType(const char* modId) = 0;
	/// <summary>
	/// 查询当前 Mod 新增掉落物的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个掉落物编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewCoinStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增掉落物的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个掉落物编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewCoinStartType(const char* modId) = 0;
	/// <summary>
	/// 查询当前 Mod 新增场地物品的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个场地物品编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewGridItemStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增场地物品的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个场地物品编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewGridItemStartType(const char* modId) = 0;
	/// <summary>
	/// 查询当前 Mod 新增背景的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个背景编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewBackgroundStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增背景的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个背景编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewBackgroundStartType(const char* modId) = 0;
	/// <summary>
	/// 查询当前 Mod 新增战场光标的起始编号。
	/// </summary>
	/// <returns>该 Mod 的首个战场光标编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewCursorStartType() = 0;
	/// <summary>
	/// 查询指定 Mod 新增战场光标的起始编号。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <returns>该 Mod 的首个战场光标编号，找不到 Mod 时返回 -1。</returns>
	/// <remarks>在 ModInit 中可先查询起始值，再按同类对象的注册顺序计算编号。</remarks>
	virtual int getNewCursorStartType(const char* modId) = 0;
	/// <summary>
	/// 按提供方和稳定标识查询已注册光标。
	/// </summary>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <param name="typeId">提供方的光标本地标识。</param>
	/// <returns>光标类型，未找到时返回 CURSOR_TYPE_INVALID。</returns>
	virtual CursorType getNewCursorType(const char* modId, const char* typeId) = 0;

	/// <summary>
	/// 通过基础查询接口检测扩展功能。
	/// </summary>
	/// <returns>能识别加载器内置的 pvz:ModAPI 时返回 true。</returns>
	/// <remarks>仅访问早期虚表已有的入口，可在使用扩展功能前调用。</remarks>
	bool hasModExtensions()
	{
		return getModVersion("pvz:ModAPI") != nullptr && !getModuleHandle("pvz:ModAPI");
	}

	/// <summary>
	/// 检查是否支持第 2 版 Mod API 的新增对象功能。
	/// </summary>
	/// <returns>加载器满足版本要求时返回 true。</returns>
	bool hasObjectExtensions()
	{
		return hasModExtensions() && isModLoaded("pvz:ModAPI>=2");
	}

	/// <summary>
	/// 按类别和名称查找类型。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theName">本地短名、ModId:TypeId 或原版名称，例如 pvz:SEED_PEASHOOTER。</param>
	/// <returns>本次运行的类型编号，未找到返回 -1。</returns>
	/// <remarks>需要跨 Mod 查询时请等到 AfterRegistration。</remarks>
	virtual int getType(ModType theKind, const char* theName) = 0;
	/// <summary>
	/// 从类型编号反查完整名称。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theType">当前运行的类型编号。</param>
	/// <returns>带命名空间的类型名，未找到时返回 nullptr。</returns>
	virtual const char* getTypeName(ModType theKind, int theType) = 0;
	/// <summary>
	/// 判断指定类型是否属于某个标签。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theTag">标签短名或完整名称。</param>
	/// <param name="theType">当前运行的类型编号。</param>
	/// <returns>标签中包含此类型时返回 true。</returns>
	virtual bool isInTag(ModType theKind, const char* theTag, int theType) = 0;
	/// <summary>
	/// 统计标签中已解析的类型。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theTag">标签短名或完整名称。</param>
	/// <returns>标签成员数量，标签不存在时返回 0。</returns>
	virtual int getTagCount(ModType theKind, const char* theTag) = 0;
	/// <summary>
	/// 按成员索引取得标签中的类型编号。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theTag">标签短名或完整名称。</param>
	/// <param name="theIndex">成员索引，从 0 开始。</param>
	/// <returns>真实类型编号，标签不存在或索引越界时返回 -1。</returns>
	virtual int getTagType(ModType theKind, const char* theTag, int theIndex) = 0;

	/// <summary>
	/// 查询其他 Mod 公开或本 Mod 登记的接口。
	/// </summary>
	/// <param name="theName">接口短名或 ModId:接口名。</param>
	/// <param name="theMinVersion">要求的最低接口版本号。</param>
	/// <returns>满足最低版本要求的接口，查询失败返回 nullptr。</returns>
	virtual ModInterface* getModInterface(const char* theName, int theMinVersion = 1) = 0;
	/// <summary>
	/// 查询某个对象提供的附加功能。
	/// </summary>
	/// <param name="theTarget">目标对象类别。</param>
	/// <param name="theObject">与类别匹配的有效对象指针。</param>
	/// <param name="theName">功能短名或完整名称。</param>
	/// <param name="theMinVersion">要求的最低接口版本号。</param>
	/// <returns>匹配对象且满足版本要求的接口，失败返回 nullptr。</returns>
	/// <remarks>对象释放或读档后须重新查询。</remarks>
	virtual ModInterface* getCapability(CapabilityTarget theTarget, void* theObject, const char* theName, int theMinVersion = 1) = 0;
	/// <summary>
	/// 查询当前配置实际使用的虚拟键码。
	/// </summary>
	/// <param name="theName">按键短名或 ModId:按键名。</param>
	/// <returns>当前键码，找不到绑定时返回 -1。</returns>
	virtual int getKeyBinding(const char* theName) = 0;

	/// <summary>
	/// 检查指定依赖是否满足。
	/// </summary>
	/// <param name="theDependency">ModId 或带版本要求的依赖表达式，例如 Core&gt;=1.2。</param>
	/// <returns>找到符合要求的已加载项时返回 true。</returns>
	virtual bool isModLoaded(const char* theDependency) = 0;
	/// <summary>
	/// 判断指定 Mod 是否为纯数据包。
	/// </summary>
	/// <param name="theModId">要查询的 Mod 的唯一标识。</param>
	/// <returns>对应项是已加载的纯数据包时返回 true。</returns>
	virtual bool isDataPack(const char* theModId) = 0;
	/// <summary>
	/// 检查调用方是否在加载列表中。
	/// </summary>
	/// <returns>能识别调用方且该 Mod 已加载时返回 true。</returns>
	bool isModLoaded()
	{
		const char* aModId = getModId();
		return aModId && isModLoaded(aModId);
	}
	/// <summary>
	/// 判断调用方 Mod 是否为纯数据包。
	/// </summary>
	/// <returns>对应项是已加载的纯数据包时返回 true。</returns>
	bool isDataPack()
	{
		const char* aModId = getModId();
		return aModId && isDataPack(aModId);
	}
	/// <summary>
	/// 统计指定类别下可按名称枚举的类型。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <returns>已命名的有效类型数，别名不重复计数。</returns>
	virtual int getTypeCount(ModType theKind) = 0;
	/// <summary>
	/// 按枚举顺序取得指定类别中的类型编号。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theIndex">从 0 开始的枚举索引，小于 getTypeCount 返回的数量。</param>
	/// <returns>真实类型编号，索引无效时返回 -1。</returns>
	virtual int getTypeAt(ModType theKind, int theIndex) = 0;

	/// <summary>
	/// 查询原版或新增植物的定义。
	/// </summary>
	/// <param name="theType">本次运行分配的植物类型编号。</param>
	/// <returns>扩展后定义表中的条目，无法取得时返回 nullptr。</returns>
	/// <remarks>从 AfterDefinitions 起可用。不要改变定义中的类型编号或释放返回的指针。</remarks>
	virtual PlantDefinition* getPlantDefinition(int theType) = 0;
	/// <summary>
	/// 查询原版或新增子弹的定义。
	/// </summary>
	/// <param name="theType">本次运行分配的子弹类型编号。</param>
	/// <returns>扩展后定义表中的条目，无法取得时返回 nullptr。</returns>
	/// <remarks>从 AfterDefinitions 起可用。不要改变定义中的类型编号或释放返回的指针。</remarks>
	virtual ProjectileDefinition* getProjectileDefinition(int theType) = 0;
	/// <summary>
	/// 查询原版或新增僵尸的定义。
	/// </summary>
	/// <param name="theType">本次运行分配的僵尸类型编号。</param>
	/// <returns>扩展后定义表中的条目，无法取得时返回 nullptr。</returns>
	/// <remarks>从 AfterDefinitions 起可用。不要改变定义中的类型编号或释放返回的指针。</remarks>
	virtual ZombieDefinition* getZombieDefinition(int theType) = 0;

	/// <summary>
	/// 统计共享注册表内的条目。
	/// </summary>
	/// <param name="theGroup">注册组短名或完整名称。</param>
	/// <returns>组内条目数，找不到组时返回 0。</returns>
	virtual int getModEntryCount(const char* theGroup) = 0;
	/// <summary>
	/// 按注册顺序读取共享表中的条目名称。
	/// </summary>
	/// <param name="theGroup">注册组短名或完整名称。</param>
	/// <param name="theIndex">组内从 0 开始的条目索引。</param>
	/// <returns>包含提供方 ModId 的完整条目名，查询失败返回 nullptr。</returns>
	virtual const char* getModEntryName(const char* theGroup, int theIndex) = 0;
	/// <summary>
	/// 按组名和条目名查询共享接口。
	/// </summary>
	/// <param name="theGroup">注册组的短名或完整名称。</param>
	/// <param name="theName">条目的短名或完整名称。</param>
	/// <param name="theMinVersion">要求的最低接口版本号。</param>
	/// <returns>满足版本要求的条目，查询失败返回 nullptr。</returns>
	/// <remarks>组名和条目名分别解析，短名都属于调用方。</remarks>
	virtual ModInterface* getModEntry(const char* theGroup, const char* theName, int theMinVersion = 1) = 0;

	/// <summary>
	/// 检查能否使用图鉴特性演示接口。
	/// </summary>
	/// <returns>支持演示且 Mod API 版本不低于 5 时返回 true。</returns>
	bool hasAlmanacDemos()
	{
		return GetVTableVersion() >= 5 && isModLoaded("pvz:ModAPI>=5");
	}

	/// <summary>
	/// 判断当前是否正在执行图鉴特性演示。
	/// </summary>
	/// <returns>处于演示期间时返回 true。</returns>
	/// <remarks>演示也会触发对象的初始化、更新和绘制。可据此跳过发放奖励等影响正式关卡的操作。</remarks>
	bool isAlmanacDemo()
	{
		return GetVTableVersion() >= 5 && QueryAlmanacDemo();
	}

	/// <summary>
	/// 检查能否调整对象阴影的位置、缩放和拉伸。
	/// </summary>
	/// <returns>支持第 4 版 Mod API 的阴影功能时返回 true。</returns>
	bool hasShadowExtensions()
	{
		return hasModExtensions() && isModLoaded("pvz:ModAPI>=4");
	}

	/// <summary>
	/// 检查能否使用类型查询和扩展状态功能。
	/// </summary>
	/// <returns>虚表版本不低于 4 且 Mod API 版本不低于 3 时返回 true。</returns>
	bool hasStateExtensions()
	{
		return GetVTableVersion() >= 4 && isModLoaded("pvz:ModAPI>=3");
	}

private:
	/// <summary>
	/// 按注册类别和查询方式解析类型。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="modId">提供方的 ModId，为空时根据调用方或完整名称确定。</param>
	/// <param name="typeId">要解析的本地标识，查询起始编号时可为空。</param>
	/// <param name="start">为 true 时查询此类别的起始编号。</param>
	/// <returns>匹配的运行时编号，未分配、未找到或有冲突时返回 -1。</returns>
	/// <remarks>保持第 4 版虚表的查询入口，公开调用请用 getNewStartType 或 getNewType。</remarks>
	virtual int QueryNewType(ModType kind, const char* modId, const char* typeId, bool start) = 0;
	/// <summary>
	/// 判断当前是否正在执行图鉴特性演示。
	/// </summary>
	/// <returns>处于演示期间时返回 true。</returns>
	/// <remarks>演示也会触发对象的初始化、更新和绘制。可据此跳过发放奖励等影响正式关卡的操作。</remarks>
	virtual bool QueryAlmanacDemo() = 0;
	/// <summary>
	/// 查询绑定到指定场地的自定义地图。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <returns>绑定的地图接口。未绑定地图或查询失败时返回 nullptr。</returns>
	/// <remarks>切换场地或读档后需要重新查询。</remarks>
	virtual IMiniGameMap* QueryBoardMap(Board* theBoard) = 0;
	/// <summary>
	/// 读取卡槽栏的当前页、总页数和可见槽位范围。
	/// </summary>
	/// <param name="theBank">选卡或战斗时的卡槽栏。</param>
	/// <param name="thePage">接收分页信息，页码和槽位序号均从 0 开始。</param>
	/// <returns>成功写入分页状态时返回 true。</returns>
	/// <remarks>选卡和战斗期间均可调用。</remarks>
	virtual bool QuerySeedBankPage(SeedBank* theBank, SeedBankPage& thePage) = 0;
	/// <summary>
	/// 切换选卡或战斗时的卡槽页。
	/// </summary>
	/// <param name="theBank">选卡或战斗时的卡槽栏。</param>
	/// <param name="thePage">目标页码，从 0 开始。</param>
	/// <returns>成功设置目标页时返回 true。</returns>
	virtual bool ChangeSeedBankPage(SeedBank* theBank, int thePage) = 0;
	/// <summary>
	/// 按全局槽位编号获取卡片。
	/// </summary>
	/// <param name="theBank">选卡或战斗时的卡槽栏。</param>
	/// <param name="theIndex">从 0 开始的全局槽位编号，无需扣除当前页的起始位置。</param>
	/// <returns>对应卡片，槽位不存在或查询失败时返回 nullptr。</returns>
	virtual SeedPacket* QuerySeedPacket(SeedBank* theBank, int theIndex) = 0;
	/// <summary>
	/// 取得 64 位内存扩展的查询入口。
	/// </summary>
	/// <returns>加载器提供的 IMemory64Api，接口不受支持时返回 nullptr。</returns>
	/// <remarks>第 7 版虚表起提供此入口。是否已启用扩展还需检查 GetMemory64 的返回值。</remarks>
	virtual IMemory64Api* QueryMemory64Api() = 0;
public:
	/// <summary>
	/// 取得 64 位内存扩展的查询入口。
	/// </summary>
	/// <returns>加载器提供的 IMemory64Api，接口不受支持时返回 nullptr。</returns>
	/// <remarks>第 7 版虚表起提供此入口。是否已启用扩展还需检查 GetMemory64 的返回值。</remarks>
	IMemory64Api* getIMemory64Api()
	{
		return GetVTableVersion() >= 7 ? QueryMemory64Api() : nullptr;
	}

	/// <summary>
	/// 检查是否支持自定义地图和卡槽分页查询。
	/// </summary>
	/// <returns>IModInformation 虚表版本不低于 6 时返回 true。</returns>
	bool hasBoardExtensions() { return GetVTableVersion() >= 6; }
	/// <summary>
	/// 查询绑定到指定场地的自定义地图。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <returns>绑定的地图接口。未绑定地图或查询失败时返回 nullptr。</returns>
	/// <remarks>切换场地或读档后需要重新查询。</remarks>
	IMiniGameMap* getBoardMap(Board* theBoard)
	{
		return theBoard && hasBoardExtensions() ? QueryBoardMap(theBoard) : nullptr;
	}

	/// <summary>
	/// 读取卡槽栏的当前页、总页数和可见槽位范围。
	/// </summary>
	/// <param name="theBank">选卡或战斗时的卡槽栏。</param>
	/// <param name="thePage">接收分页信息，页码和槽位序号均从 0 开始。</param>
	/// <returns>成功写入分页状态时返回 true。</returns>
	/// <remarks>选卡和战斗期间均可调用。</remarks>
	bool getSeedBankPage(SeedBank* theBank, SeedBankPage& thePage)
	{
		thePage = {};
		return theBank && hasBoardExtensions() && QuerySeedBankPage(theBank, thePage);
	}
	/// <summary>
	/// 切换选卡或战斗时的卡槽页。
	/// </summary>
	/// <param name="theBank">选卡或战斗时的卡槽栏。</param>
	/// <param name="thePage">目标页码，从 0 开始。</param>
	/// <returns>成功设置目标页时返回 true。</returns>
	bool setSeedBankPage(SeedBank* theBank, int thePage)
	{
		return theBank && thePage >= 0 && hasBoardExtensions() && ChangeSeedBankPage(theBank, thePage);
	}
	/// <summary>
	/// 按全局槽位编号获取卡片。
	/// </summary>
	/// <param name="theBank">选卡或战斗时的卡槽栏。</param>
	/// <param name="theIndex">从 0 开始的全局槽位编号，无需扣除当前页的起始位置。</param>
	/// <returns>对应卡片，槽位不存在或查询失败时返回 nullptr。</returns>
	SeedPacket* getSeedPacket(SeedBank* theBank, int theIndex)
	{
		return theBank && theIndex >= 0 && hasBoardExtensions() ? QuerySeedPacket(theBank, theIndex) : nullptr;
	}

	/// <summary>
	/// 查询某个 Mod 在指定类型表中的首个编号。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="modId">提供方的 ModId，省略时使用当前 Mod。</param>
	/// <returns>当前可用的起始编号，无法取得时返回 -1。</returns>
	/// <remarks>特殊卡牌须等到注册结束。普通音效取已加载的最小有效编号，后续编号可能不连续。</remarks>
	int getNewStartType(ModType kind, const char* modId = nullptr)
	{
		return GetVTableVersion() >= 4 ? QueryNewType(kind, modId, nullptr, true) : -1;
	}
	/// <summary>
	/// 按本地标识或完整名称查询运行时类型编号。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="typeId">本 Mod 的短名、ModId:TypeId 或 pvz:原版枚举名。</param>
	/// <returns>本次运行的编号。尚未分配、标识冲突、接口过旧或未找到时返回 -1。</returns>
	/// <remarks>要求 IModInformation 虚表版本至少为 4。</remarks>
	int getNewType(ModType kind, const char* typeId)
	{
		return typeId && GetVTableVersion() >= 4 ? QueryNewType(kind, nullptr, typeId, false) : -1;
	}
	/// <summary>
	/// 按提供方和本地标识查询运行时类型编号。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="modId">要查询的 Mod 的唯一标识。</param>
	/// <param name="typeId">指定提供方的本地类型标识。</param>
	/// <returns>本次运行的编号。尚未分配、标识冲突、接口过旧或未找到时返回 -1。</returns>
	/// <remarks>要求 IModInformation 虚表版本至少为 4。</remarks>
	int getNewType(ModType kind, const char* modId, const char* typeId)
	{
		return modId && typeId && GetVTableVersion() >= 4 ? QueryNewType(kind, modId, typeId, false) : -1;
	}

#define FUDIMO_EXISTING_START(Name) \
	int getNew##Name##Type(const char* typeId) { return getNewType(ModType::Name, typeId); } \
	int getNew##Name##Type(const char* modId, const char* typeId) { return getNewType(ModType::Name, modId, typeId); }
#define FUDIMO_TYPE_QUERY(Name) \
	int getNew##Name##StartType() { return getNewStartType(ModType::Name); } \
	int getNew##Name##StartType(const char* modId) { return modId ? getNewStartType(ModType::Name, modId) : -1; } \
	FUDIMO_EXISTING_START(Name)
#define FUDIMO_CURSOR_QUERY(Name) \
	CursorType getNewCursorType(const char* typeId) { return (CursorType)getNewType(ModType::Cursor, typeId); }
	/// <summary>
	/// 按稳定名称取得对应类别的运行时类型编号。
	/// </summary>
	/// <param name="typeId">本 Mod 的短名、ModId:TypeId 或 pvz:原版枚举名。</param>
	/// <returns>本次运行中的编号，查询失败返回 -1。</returns>
	/// <remarks>
	/// getNewXxxType(typeId) 支持调用方短名或完整名称。跨 Mod 时也可分别传入 modId 和 typeId。
	/// getNewXxxStartType 查询该类别的起始编号。存档中请保存稳定名称，读档时重新解析编号。
	/// </remarks>
	FUDIMO_FOR_EACH_MOD_TYPE(FUDIMO_EXISTING_START, FUDIMO_CURSOR_QUERY, FUDIMO_TYPE_QUERY)
#undef FUDIMO_CURSOR_QUERY
#undef FUDIMO_TYPE_QUERY
#undef FUDIMO_EXISTING_START

public:
	/// <summary>
	/// 检查本轮对象和共享条目的注册是否已结束。
	/// </summary>
	/// <returns>注册表已经冻结时返回 true，此后类型和条目按确定的顺序供查询。</returns>
	/// <remarks>第 8 版虚表起支持此查询。</remarks>
	virtual bool IsRegistryFrozen() { return false; }
	/// <summary>
	/// 取得符合共享表声明的指定条目。
	/// </summary>
	/// <typeparam name="T">共享注册表声明的条目接口类型。</typeparam>
	/// <param name="theTable">与提供方约定的表名、接口标识和最低版本。</param>
	/// <param name="theName">条目短名或 ModId:条目名。</param>
	/// <returns>匹配接口标识和最低版本的条目，查询失败返回 nullptr。</returns>
	/// <remarks>第 8 版虚表起支持此查询，条目由提供方持有。</remarks>
	template<class T>
	T* getRegistryEntry(const ModRegistry<T>& theTable, const char* theName)
	{
		if (GetVTableVersion() < 8) return nullptr;
		return static_cast<T*>(QueryRegistryEntry(theTable.mName, theTable.mContract, theName, theTable.mMinVersion));
	}

private:
	/// <summary>
	/// 校验表声明并查找条目。
	/// </summary>
	/// <returns>符合约定的条目接口，查询失败返回 nullptr。</returns>
	/// <remarks>参数依次为表名、接口标识、条目名称和最低版本。通过 getRegistryEntry 调用。</remarks>
	virtual ModInterface* QueryRegistryEntry(const char*, const char*, const char*, int) { return nullptr; }

public:
	/// <summary>
	/// 获取当前线程正在分发的事件。
	/// </summary>
	/// <returns>本次回调期间有效的上下文，没有正在分发的事件时返回 nullptr。</returns>
	virtual const ModEventContext* getCurrentEvent() { return nullptr; }
	/// <summary>
	/// 读取本 Mod 某个订阅的调用次数和耗时。
	/// </summary>
	/// <param name="theToken">启用 mProfile 的订阅令牌。</param>
	/// <param name="theStats">接收调用次数和微秒级耗时。</param>
	/// <param name="theReset">为 true 时在读取后清零累计数据。</param>
	/// <returns>取得统计时返回 true，订阅不存在或未启用统计时返回 false。</returns>
	virtual bool getEventStatistics(ModEventToken theToken, ModEventStatistics& theStats, bool theReset = false) { return false; }

	/// <summary>
	/// 按字段声明校验并解析一个文本值。
	/// </summary>
	/// <param name="theField">字段类型、值域和可选的类型表说明。</param>
	/// <param name="theText">待解析的文本，结果引用该文本时应保持有效。</param>
	/// <param name="theResult">接收解析后的字段值。</param>
	/// <returns>解析成功返回 true，格式或取值范围不符时返回 false。</returns>
	virtual bool DecodeDataValue(const ModDataField& theField, const char* theText, ModDecodedValue& theResult) { return false; }
	/// <summary>
	/// 按字段声明将值写成数据包可用的文本。
	/// </summary>
	/// <param name="theField">用于校验和格式化的字段声明。</param>
	/// <param name="theValue">待编码的字段值。</param>
	/// <param name="theBuffer">接收以空字符结尾的文本。</param>
	/// <param name="theCapacity">缓冲区总容量，单位为字节，包含结尾的空字符。</param>
	/// <returns>写入成功返回 true，字段不匹配或空间不足时返回 false。</returns>
	virtual bool EncodeDataValue(const ModDataField& theField, const ModDecodedValue& theValue, char* theBuffer, int theCapacity) { return false; }

	/// <summary>
	/// 查询资源包中当前生效的显式覆盖来源。
	/// </summary>
	/// <param name="theName">原版路径如 pvz:images/example.png，跨 Mod 路径使用 ModId:相对路径，短路径属于调用方。</param>
	/// <returns>提供覆盖的 ModId，没有显式覆盖时返回 nullptr。指针仅在下次查询前有效。</returns>
	virtual const char* getResourceProvider(const char* theName) { return nullptr; }
	/// <summary>
	/// 查询资源包覆盖关系的当前修订号。
	/// </summary>
	/// <returns>可用于判断资源缓存是否需要更新的修订号。</returns>
	virtual unsigned int getResourceRevision() { return 0; }
};
