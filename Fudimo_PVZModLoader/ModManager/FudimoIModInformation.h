#pragma once
#include "AlmanacDemo.h"
#include "../ModInterface/IModInformation.h"

class FudimoIModInformation : public IModInformation
{
public:
	int getModCount() override;
	const char* getModId(int index) override;
	const char* getModName(int index) override;
	const char* getModName(const char* modId) override;
	const char* getModDescription(int index) override;
	const char* getModDescription(const char* modId) override;
	const char* getModAuthor(int index) override;
	const char* getModAuthor(const char* modId) override;
	const char* getModVersion(int index) override;
	const char* getModVersion(const char* modId) override;
	HMODULE getModuleHandle(int index) override;
	HMODULE getModuleHandle(const char* modId) override;
	const char* getModDllName(int index) override;
	const char* getModDllName(const char* modId) override;
	virtual const char* getModDllDirectory(int index) override;
	virtual const char* getModDllDirectory(const char* modId) override;
	virtual IExtraClass* getIExtraClass() override;
	virtual int getNewProjectileStartType() override;
	virtual int getNewProjectileStartType(const char* modId) override;
	virtual int getNewReanimationStartType() override;
	virtual int getNewReanimationStartType(const char* modId) override;
	virtual int getNewPlantStartType() override;
	virtual int getNewPlantStartType(const char* modId) override;
	virtual void getNewSpecialSeedCardStartType(int& theReturnStartType) override;
	virtual void getNewSpecialSeedCardStartType(const char* modId, int& theReturnStartType) override;
	virtual int getNewZombieStartType() override;
	virtual int getNewZombieStartType(const char* modId) override;
	virtual IModResource* getIModResource() override;
	virtual int getNewLawnMowerStartType() override;
	virtual int getNewLawnMowerStartType(const char* modId) override;
	virtual int getNewCoinStartType() override;
	virtual int getNewCoinStartType(const char* modId) override;
	virtual int getNewGridItemStartType() override;
	virtual int getNewGridItemStartType(const char* modId) override;
	// 获取本 Mod 或指定 Mod 的背景起始类型，找不到 Mod 时返回 -1。
	virtual int getNewBackgroundStartType() override;
	virtual int getNewBackgroundStartType(const char* modId) override;
	virtual int getNewCursorStartType() override;
	virtual int getNewCursorStartType(const char* modId) override;
	virtual CursorType getNewCursorType(const char* modId, const char* typeId) override;

	// 注册结束后使用。原版例如 pvz:SEED_PEASHOOTER，新增内容使用 ModId:TypeId。
	virtual int getType(ModType theKind, const char* theName) override;
	virtual const char* getTypeName(ModType theKind, int theType) override;
	virtual bool isInTag(ModType theKind, const char* theTag, int theType) override;
	virtual int getTagCount(ModType theKind, const char* theTag) override;
	virtual int getTagType(ModType theKind, const char* theTag, int theIndex) override;

	// 接口名格式为 ModId:名称。未装对应 Mod、目标不适用或版本太低时返回 nullptr。
	virtual ModInterface* getModInterface(const char* theName, int theMinVersion) override;
	virtual ModInterface* getCapability(CapabilityTarget theTarget, void* theObject, const char* theName, int theMinVersion) override;
	virtual int getKeyBinding(const char* theName) override;

	// 可选联动时可写 Core>=1.2。纯数据包没有 HMODULE。
	virtual bool isModLoaded(const char* theDependency) override;
	virtual bool isDataPack(const char* theModId) override;
	// 遍历已命名的有效类型，不包括别名。返回本次运行的真实编号。
	virtual int getTypeCount(ModType theKind) override;
	virtual int getTypeAt(ModType theKind, int theIndex) override;

	// 从 AfterDefinitions 起可查。使用加载器已扩展的表，不改编号，不释放返回值。
	virtual PlantDefinition* getPlantDefinition(int theType) override;
	virtual ProjectileDefinition* getProjectileDefinition(int theType) override;
	virtual ZombieDefinition* getZombieDefinition(int theType) override;

	// 扩展注册表内按注册顺序枚举，条目名含提供者的 ModId。无效索引或版本不符时返回 nullptr。
	virtual int getModEntryCount(const char* theGroup) override;
	virtual const char* getModEntryName(const char* theGroup, int theIndex) override;
	virtual ModInterface* getModEntry(const char* theGroup, const char* theName, int theMinVersion) override;

	using IModInformation::getModId;
	using IModInformation::getModName;
	using IModInformation::getModDescription;
	using IModInformation::getModAuthor;
	using IModInformation::getModVersion;
	using IModInformation::getModuleHandle;
	using IModInformation::getModDllName;
	using IModInformation::getModDllDirectory;
	using IModInformation::isModLoaded;
	using IModInformation::isDataPack;
	using IModInformation::getNewCursorType;
	using IModInformation::getNewSpecialSeedCardStartType;
	int QueryNewType(ModType kind, const char* modId, const char* typeId, bool start) override;
	bool QueryAlmanacDemo() override { return AlmanacDemo::Simulating(); }
	IMiniGameMap* QueryBoardMap(Board* theBoard) override;
	bool QuerySeedBankPage(SeedBank* theBank, SeedBankPage& thePage) override;
	bool ChangeSeedBankPage(SeedBank* theBank, int thePage) override;
	SeedPacket* QuerySeedPacket(SeedBank* theBank, int theIndex) override;
	IMemory64Api* QueryMemory64Api() override;

	bool IsRegistryFrozen() override;
	ModInterface* QueryRegistryEntry(const char* theTable, const char* theContract, const char* theName, int theMinVersion) override;

	const ModEventContext* getCurrentEvent() override;
	bool getEventStatistics(ModEventToken theToken, ModEventStatistics& theStats, bool theReset) override;

	bool DecodeDataValue(const ModDataField& theField, const char* theText, ModDecodedValue& theResult) override;
	bool EncodeDataValue(const ModDataField& theField, const ModDecodedValue& theValue, char* theBuffer, int theCapacity) override;

	const char* getResourceProvider(const char* theName) override;
	unsigned int getResourceRevision() override;
};
