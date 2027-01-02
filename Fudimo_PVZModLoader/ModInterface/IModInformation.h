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

class IModInformation : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 8;

	// 用当前 DLL 内的地址定位调用方，内联和尾调用都不会改变归属。
	// 不缓存 Mod 索引。纯数据包没有模块句柄，未登记的调用方返回 -1。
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
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//获取Mod数量
	virtual int getModCount() = 0;
	/// <summary>
	/// 使用Mod的索引获取Mod的Id
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的Id</returns>
	virtual const char* getModId(int index) = 0;
	/// <summary>
	/// 获取Mod的名称
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的名称</returns>
	virtual const char* getModName(int index) = 0;
	/// <summary>
	/// 获取Mod的名称
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的名称</returns>
	virtual const char* getModName(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的描述
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的描述</returns>
	virtual const char* getModDescription(int index) = 0;
	/// <summary>
	/// 获取Mod的描述
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的描述</returns>
	virtual const char* getModDescription(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的作者
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的作者</returns>
	virtual const char* getModAuthor(int index) = 0;
	/// <summary>
	/// 获取Mod的作者
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的作者</returns>
	virtual const char* getModAuthor(const char* modId) = 0;
	/// <summary>
	///	获取Mod的版本
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的版本</returns>
	virtual const char* getModVersion(int index) = 0;
	/// <summary>
	/// 获取Mod的版本
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的版本</returns>
	virtual const char* getModVersion(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的模块句柄
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的模块句柄</returns>
	virtual HMODULE getModuleHandle(int index) = 0;
	/// <summary>
	/// 获取Mod的模块句柄
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的模块句柄</returns>
	virtual HMODULE getModuleHandle(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的Dll名称
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的Dll名称</returns>
	virtual const char* getModDllName(int index) = 0;
	/// <summary>
	/// 获取Mod的Dll名称
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns></returns>
	virtual const char* getModDllName(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的Dll目录
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的Dll目录</returns>
	virtual const char* getModDllDirectory(int index) = 0;
	/// <summary>
	/// 获取Mod的Dll目录
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的Dll目录</returns>
	virtual const char* getModDllDirectory(const char* modId) = 0;
	// 不传参数时查询调用方自身。跨 Mod 查询仍可传入索引或 ModId。
	const char* getModId() { return getModId(CallerIndex()); }
	const char* getModName() { return getModName(CallerIndex()); }
	const char* getModDescription() { return getModDescription(CallerIndex()); }
	const char* getModAuthor() { return getModAuthor(CallerIndex()); }
	const char* getModVersion() { return getModVersion(CallerIndex()); }
	HMODULE getModuleHandle() { return getModuleHandle(CallerIndex()); }
	const char* getModDllName() { return getModDllName(CallerIndex()); }
	const char* getModDllDirectory() { return getModDllDirectory(CallerIndex()); }

	//获取IExtraClass
	virtual IExtraClass* getIExtraClass() = 0;
	//获取当前Mod新子弹最开头的类型
	virtual int getNewProjectileStartType() = 0;
	/// <summary>
	/// 获取某mod新子弹最开头的类型
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>新子弹最开头的类型</returns>
	virtual int getNewProjectileStartType(const char* modId) = 0;
	//获取当前Mod新动画最开头的类型
	virtual int getNewReanimationStartType() = 0;
	/// <summary>
	/// 获取某mod新动画最开头的类型
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>新动画最开头的类型</returns>
	virtual int getNewReanimationStartType(const char* modId) = 0;
	//获取当前Mod新植物最开头的类型
	virtual int getNewPlantStartType() = 0;
	/// <summary>
	/// 获取某mod新植物最开头的类型
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>新植物最开头的类型</returns>
	virtual int getNewPlantStartType(const char* modId) = 0;
	/// <summary>
	/// 获取当前Mod新特殊卡牌最开头的类型，由于原版植物和卡牌强耦合，所以采用后续获取的方式
	/// </summary>
	/// <param name="theReturnStartType">返回的最开头的类型</param>
	virtual void getNewSpecialSeedCardStartType(int& theReturnStartType) = 0;
	/// <summary>
	/// 获取某mod新特殊卡牌最开头的类型，由于原版植物和卡牌强耦合，所以采用后续获取的方式
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <param name="theReturnStartType">返回的最开头的类型</param>
	/// <returns>新特殊卡牌最开头的类型</returns>
	virtual void getNewSpecialSeedCardStartType(const char* modId, int& theReturnStartType) = 0;
	/// <summary>
	/// 获取当前 Mod 的第一个僵尸类型，在 ModInit 注册前即可查询
	/// </summary>
	virtual int getNewZombieStartType() = 0;
	/// <summary>
	/// 获取指定 Mod 的第一个僵尸类型，未知 Mod 返回 -1
	/// </summary>
	virtual int getNewZombieStartType(const char* modId) = 0;
	/// <summary>
	/// 获取运行时音效补载接口
	/// </summary>
	virtual IModResource* getIModResource() = 0;
	//获取当前 Mod 或指定 Mod 的新小推车起始类型
	virtual int getNewLawnMowerStartType() = 0;
	virtual int getNewLawnMowerStartType(const char* modId) = 0;
	//获取当前 Mod 或指定 Mod 的新掉落物起始类型
	virtual int getNewCoinStartType() = 0;
	virtual int getNewCoinStartType(const char* modId) = 0;
	//获取当前 Mod 或指定 Mod 的新场地物品起始类型
	virtual int getNewGridItemStartType() = 0;
	virtual int getNewGridItemStartType(const char* modId) = 0;
	// 获取本 Mod 或指定 Mod 的背景起始类型，找不到 Mod 时返回 -1。
	virtual int getNewBackgroundStartType() = 0;
	virtual int getNewBackgroundStartType(const char* modId) = 0;
	// 起始编号在进入 ModInit 前分配，和植物、背景一样可用于顺序注册。找不到 Mod 时返回 -1。
	virtual int getNewCursorStartType() = 0;
	virtual int getNewCursorStartType(const char* modId) = 0;
	// 按工具的稳定标识查找已经注册的光标。不存在时返回 CURSOR_TYPE_INVALID。
	virtual CursorType getNewCursorType(const char* modId, const char* typeId) = 0;

	// 测试版沿用原有虚表版本。只查询原有槽位，即使使用不含扩展的旧加载器也能安全返回 false。
	bool hasModExtensions()
	{
		return getModVersion("pvz:ModAPI") != nullptr && !getModuleHandle("pvz:ModAPI");
	}

	// 只调用原有槽位，可在访问下方新增类型接口前检查加载器能力。
	bool hasObjectExtensions()
	{
		return hasModExtensions() && isModLoaded("pvz:ModAPI>=2");
	}

	// 注册结束后使用。类型和标签可写本 Mod 的短名。跨 Mod 写 ModId:名称，原版写 pvz:SEED_PEASHOOTER。
	virtual int getType(ModType theKind, const char* theName) = 0;
	virtual const char* getTypeName(ModType theKind, int theType) = 0;
	virtual bool isInTag(ModType theKind, const char* theTag, int theType) = 0;
	virtual int getTagCount(ModType theKind, const char* theTag) = 0;
	virtual int getTagType(ModType theKind, const char* theTag, int theIndex) = 0;

	// 接口、能力和按键可写本 Mod 的短名或 ModId:名称。查询失败返回 nullptr，按键返回 -1。
	virtual ModInterface* getModInterface(const char* theName, int theMinVersion = 1) = 0;
	virtual ModInterface* getCapability(CapabilityTarget theTarget, void* theObject, const char* theName, int theMinVersion = 1) = 0;
	virtual int getKeyBinding(const char* theName) = 0;

	// 可选联动时可写 Core>=1.2。纯数据包没有 HMODULE。
	virtual bool isModLoaded(const char* theDependency) = 0;
	virtual bool isDataPack(const char* theModId) = 0;
	bool isModLoaded()
	{
		const char* aModId = getModId();
		return aModId && isModLoaded(aModId);
	}
	bool isDataPack()
	{
		const char* aModId = getModId();
		return aModId && isDataPack(aModId);
	}
	// 遍历已命名的有效类型，不包括别名。返回本次运行的真实编号。
	virtual int getTypeCount(ModType theKind) = 0;
	virtual int getTypeAt(ModType theKind, int theIndex) = 0;

	// 从 AfterDefinitions 起可查。使用加载器已扩展的表，不改编号，不释放返回值。
	virtual PlantDefinition* getPlantDefinition(int theType) = 0;
	virtual ProjectileDefinition* getProjectileDefinition(int theType) = 0;
	virtual ZombieDefinition* getZombieDefinition(int theType) = 0;

	// 组名和条目名分别支持短名，均以调用方为准。按注册顺序枚举，返回的条目名含提供者的 ModId。
	virtual int getModEntryCount(const char* theGroup) = 0;
	virtual const char* getModEntryName(const char* theGroup, int theIndex) = 0;
	virtual ModInterface* getModEntry(const char* theGroup, const char* theName, int theMinVersion = 1) = 0;

	bool hasAlmanacDemos()
	{
		return GetVTableVersion() >= 5 && isModLoaded("pvz:ModAPI>=5");
	}

	// 演示中仍会调用对象的初始化、更新和绘制。可用它跳过自己的全局奖励等逻辑。
	bool isAlmanacDemo()
	{
		return GetVTableVersion() >= 5 && QueryAlmanacDemo();
	}

	bool hasShadowExtensions()
	{
		return hasModExtensions() && isModLoaded("pvz:ModAPI>=4");
	}

	bool hasStateExtensions()
	{
		return GetVTableVersion() >= 4 && isModLoaded("pvz:ModAPI>=3");
	}

	// v4。稳定名称查询可传当前 Mod 内的 TypeId，或明确传入 ModId、TypeId。
	// 类型尚未分配、标识重复或查找失败时返回 -1。旧版虚表前缀保持不变。
private:
	virtual int QueryNewType(ModType kind, const char* modId, const char* typeId, bool start) = 0;
	virtual bool QueryAlmanacDemo() = 0;
	virtual IMiniGameMap* QueryBoardMap(Board* theBoard) = 0;
	virtual bool QuerySeedBankPage(SeedBank* theBank, SeedBankPage& thePage) = 0;
	virtual bool ChangeSeedBankPage(SeedBank* theBank, int thePage) = 0;
	virtual SeedPacket* QuerySeedPacket(SeedBank* theBank, int theIndex) = 0;
	virtual IMemory64Api* QueryMemory64Api() = 0;
public:
	// v7。旧加载器没有此入口。是否启用扩展由 IMemory64Api::GetMemory64 判断。
	IMemory64Api* getIMemory64Api()
	{
		return GetVTableVersion() >= 7 ? QueryMemory64Api() : nullptr;
	}

	// v6。仅在自定义地图已绑定到这块场地时返回地图，切换场地后重新查询。
	bool hasBoardExtensions() { return GetVTableVersion() >= 6; }
	IMiniGameMap* getBoardMap(Board* theBoard)
	{
		return theBoard && hasBoardExtensions() ? QueryBoardMap(theBoard) : nullptr;
	}

	// 适用于选卡和战斗。页号、全局槽号均从 0 开始。查询失败或没有槽位时不返回卡片。
	bool getSeedBankPage(SeedBank* theBank, SeedBankPage& thePage)
	{
		thePage = {};
		return theBank && hasBoardExtensions() && QuerySeedBankPage(theBank, thePage);
	}
	bool setSeedBankPage(SeedBank* theBank, int thePage)
	{
		return theBank && thePage >= 0 && hasBoardExtensions() && ChangeSeedBankPage(theBank, thePage);
	}
	SeedPacket* getSeedPacket(SeedBank* theBank, int theIndex)
	{
		return theBank && theIndex >= 0 && hasBoardExtensions() ? QuerySeedPacket(theBank, theIndex) : nullptr;
	}

	int getNewStartType(ModType kind, const char* modId = nullptr)
	{
		return GetVTableVersion() >= 4 ? QueryNewType(kind, modId, nullptr, true) : -1;
	}
	int getNewType(ModType kind, const char* typeId)
	{
		return typeId && GetVTableVersion() >= 4 ? QueryNewType(kind, nullptr, typeId, false) : -1;
	}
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
	FUDIMO_FOR_EACH_MOD_TYPE(FUDIMO_EXISTING_START, FUDIMO_CURSOR_QUERY, FUDIMO_TYPE_QUERY)
#undef FUDIMO_CURSOR_QUERY
#undef FUDIMO_TYPE_QUERY
#undef FUDIMO_EXISTING_START

public:
	// v8 / pvz:ModAPI >= 9。冻结后类型编号、枚举顺序、条目地址稳定。
	virtual bool IsRegistryFrozen() { return false; }
	template<class T>
	T* getRegistryEntry(const ModRegistry<T>& theTable, const char* theName)
	{
		if (GetVTableVersion() < 8) return nullptr;
		return static_cast<T*>(QueryRegistryEntry(theTable.mName, theTable.mContract, theName, theTable.mMinVersion));
	}

private:
	virtual ModInterface* QueryRegistryEntry(const char*, const char*, const char*, int) { return nullptr; }

public:
	virtual const ModEventContext* getCurrentEvent() { return nullptr; }
	virtual bool getEventStatistics(ModEventToken theToken, ModEventStatistics& theStats, bool theReset = false) { return false; }

	virtual bool DecodeDataValue(const ModDataField& theField, const char* theText, ModDecodedValue& theResult) { return false; }
	virtual bool EncodeDataValue(const ModDataField& theField, const ModDecodedValue& theValue, char* theBuffer, int theCapacity) { return false; }

	// 文件使用 pvz:images/example.png 或 ModId:images/example.png，短名查询调用 Mod。
	// 返回值仅在下一次查询前有效。无显式覆盖时返回 nullptr。
	virtual const char* getResourceProvider(const char* theName) { return nullptr; }
	virtual unsigned int getResourceRevision() { return 0; }
};
