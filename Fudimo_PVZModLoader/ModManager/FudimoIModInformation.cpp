#include "ModResourcePacks.h"
#include "ModDataManager.h"
#include "FudimoIModInformation.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "FudimoIModResource.h"
#include "Memory64.h"
#include "ModTypeManager.h"
#include "ModDependencies.h"
#include "../PVZ/PVZ.h"
#include "ModConfigManager.h"
#include "MiniGameManager.h"
#include "MiniGameMap.h"
#include "SeedBankPages.h"
#include <intrin.h>

int FudimoIModInformation::getModCount()
{
	return gModManager->getMods().size();
}

const char* FudimoIModInformation::getModId(int index)
{
	if ((size_t)index >= gModManager->getMods().size()) return nullptr;
	return gModManager->getMods()[index].mModId.c_str();
}

const char* FudimoIModInformation::getModName(int index)
{
	if ((size_t)index >= gModManager->getMods().size()) return nullptr;
	return gModManager->getMods()[index].mModName.c_str();
}

const char* FudimoIModInformation::getModName(const char* modId)
{
	auto aMod = gModManager->getModInformation(modId);
	return aMod ? aMod->mModName.c_str() : nullptr;
}

const char* FudimoIModInformation::getModDescription(int index)
{
	if ((size_t)index >= gModManager->getMods().size()) return nullptr;
	return gModManager->getMods()[index].mModDescription.c_str();
}

const char* FudimoIModInformation::getModDescription(const char* modId)
{
	auto aMod = gModManager->getModInformation(modId);
	return aMod ? aMod->mModDescription.c_str() : nullptr;
}

const char* FudimoIModInformation::getModAuthor(int index)
{
	if ((size_t)index >= gModManager->getMods().size()) return nullptr;
	return gModManager->getMods()[index].mModAuthor.c_str();
}

const char* FudimoIModInformation::getModAuthor(const char* modId)
{
	auto aMod = gModManager->getModInformation(modId);
	return aMod ? aMod->mModAuthor.c_str() : nullptr;
}

const char* FudimoIModInformation::getModVersion(int index)
{
	if ((size_t)index >= gModManager->getMods().size()) return nullptr;
	return gModManager->getMods()[index].mModVersion.c_str();
}

const char* FudimoIModInformation::getModVersion(const char* modId)
{
	if (modId && !strcmp(modId, FUDIMO_MOD_API_ID)) return FUDIMO_MOD_API_LEVEL;
	auto aMod = gModManager->getModInformation(modId);
	return aMod ? aMod->mModVersion.c_str() : nullptr;
}

HMODULE FudimoIModInformation::getModuleHandle(int index)
{
	if ((size_t)index >= gModManager->getMods().size()) return nullptr;
	return gModManager->getMods()[index].mModuleHandle;
}

HMODULE FudimoIModInformation::getModuleHandle(const char* modId)
{
	auto aMod = gModManager->getModInformation(modId);
	return aMod ? aMod->mModuleHandle : nullptr;
}

const char* FudimoIModInformation::getModDllName(int index)
{
	if ((size_t)index >= gModManager->getMods().size()) return nullptr;
	return gModManager->getMods()[index].mDllName.c_str();
}

const char* FudimoIModInformation::getModDllName(const char* modId)
{
	auto aMod = gModManager->getModInformation(modId);
	return aMod ? aMod->mDllName.c_str() : nullptr;
}

const char* FudimoIModInformation::getModDllDirectory(int index)
{
	if ((size_t)index >= gModManager->getMods().size()) return nullptr;
	return gModManager->getMods()[index].mDllDirectory.c_str();
}

const char* FudimoIModInformation::getModDllDirectory(const char* modId)
{
	auto aMod = gModManager->getModInformation(modId);
	return aMod ? aMod->mDllDirectory.c_str() : nullptr;
}

IExtraClass* FudimoIModInformation::getIExtraClass()
{
	return gModManager->getIExtraClass();
}

int FudimoIModInformation::getNewProjectileStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewProjectileStartType : -1;
}

int FudimoIModInformation::getNewProjectileStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewProjectileStartType : -1;
}

int FudimoIModInformation::getNewReanimationStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewReanimationStartType : -1;
}

int FudimoIModInformation::getNewReanimationStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewReanimationStartType : -1;
}

int FudimoIModInformation::getNewPlantStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewPlantStartType : -1;
}

int FudimoIModInformation::getNewPlantStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewPlantStartType : -1;
}

static void GetSpecialSeedCardStartType(ModInformation* theMod, int& theReturnStartType)
{
	if (!theMod)
	{
		theReturnStartType = -1;
		return;
	}
	if (gModManager->Initialized())
	{
		theReturnStartType = theMod->mNewSpecialSeedCardStartType;
		return;
	}
	//保留初始化结束时回填最终编号的约定，未完成注册时不能把 0 当作有效卡牌。
	theReturnStartType = -1;
	theMod->mReturnNewSpecialSeedCardTypes.push_back(&theReturnStartType);
}

void FudimoIModInformation::getNewSpecialSeedCardStartType(int& theReturnStartType)
{
	GetSpecialSeedCardStartType(gModManager->getCurrentMod(_ReturnAddress()), theReturnStartType);
}

void FudimoIModInformation::getNewSpecialSeedCardStartType(const char* modId, int& theReturnStartType)
{
	GetSpecialSeedCardStartType(gModManager->getModInformation(modId), theReturnStartType);
}

int FudimoIModInformation::getNewZombieStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewZombieStartType : -1;
}

int FudimoIModInformation::getNewZombieStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewZombieStartType : -1;
}

IModResource* FudimoIModInformation::getIModResource()
{
	return gModManager->getIModResource();
}

IMemory64Api* FudimoIModInformation::QueryMemory64Api()
{
	class FudimoIMemory64Api final : public IMemory64Api
	{
		IMemory64* QueryMemory64(void* theCaller) override
		{
			auto aHost = Memory64::gHost.load();
			if (!aHost || !gModManager) return nullptr;
			auto aMod = gModManager->getModByAddress(theCaller);
			return aMod ? aHost->GetAccess(aMod) : nullptr;
		}
	};
	static FudimoIMemory64Api aMemory64Api;
	return &aMemory64Api;
}

int FudimoIModInformation::getNewLawnMowerStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewLawnMowerStartType : -1;
}

int FudimoIModInformation::getNewLawnMowerStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewLawnMowerStartType : -1;
}

int FudimoIModInformation::getNewCoinStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewCoinStartType : -1;
}

int FudimoIModInformation::getNewCoinStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewCoinStartType : -1;
}

int FudimoIModInformation::getNewGridItemStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewGridItemStartType : -1;
}

int FudimoIModInformation::getNewGridItemStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewGridItemStartType : -1;
}

int FudimoIModInformation::getNewBackgroundStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewBackgroundStartType : -1;
}

int FudimoIModInformation::getNewBackgroundStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewBackgroundStartType : -1;
}

int FudimoIModInformation::getNewCursorStartType()
{
	auto aMod = ModTypeManager::Caller(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewCursorStartType : -1;
}

int FudimoIModInformation::getNewCursorStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewCursorStartType : -1;
}

CursorType FudimoIModInformation::getNewCursorType(const char* modId, const char* typeId)
{
	if (!modId || !typeId) return CURSOR_TYPE_INVALID;
	return (CursorType)QueryNewType(ModType::Cursor, modId, typeId, false);
}

int FudimoIModInformation::getType(ModType theKind, const char* theName)
{
	ModTypeManager::ScopedName name(theName, _ReturnAddress());
	return ModTypeManager::Find(theKind, name.Get());
}

const char* FudimoIModInformation::getTypeName(ModType theKind, int theType)
{
	return ModTypeManager::GetName(theKind, theType);
}

bool FudimoIModInformation::isInTag(ModType theKind, const char* theTag, int theType)
{
	ModTypeManager::ScopedName name(theTag, _ReturnAddress());
	auto aTag = ModTypeManager::GetTag(theKind, name.Get());
	return aTag && std::find(aTag->begin(), aTag->end(), theType) != aTag->end();
}

int FudimoIModInformation::getTagCount(ModType theKind, const char* theTag)
{
	ModTypeManager::ScopedName name(theTag, _ReturnAddress());
	auto aTag = ModTypeManager::GetTag(theKind, name.Get());
	return aTag ? (int)aTag->size() : 0;
}

int FudimoIModInformation::getTagType(ModType theKind, const char* theTag, int theIndex)
{
	ModTypeManager::ScopedName name(theTag, _ReturnAddress());
	auto aTag = ModTypeManager::GetTag(theKind, name.Get());
	return aTag && (size_t)theIndex < aTag->size() ? (*aTag)[theIndex] : -1;
}

ModInterface* FudimoIModInformation::getModInterface(const char* theName, int theMinVersion)
{
	ModTypeManager::ScopedName name(theName, _ReturnAddress());
	return ModEventManager::FindInterface(name.Get(), theMinVersion);
}

ModInterface* FudimoIModInformation::getCapability(CapabilityTarget theTarget, void* theObject, const char* theName, int theMinVersion)
{
	ModTypeManager::ScopedName name(theName, _ReturnAddress());
	return ModEventManager::GetCapability(theTarget, theObject, name.Get(), theMinVersion);
}

int FudimoIModInformation::getKeyBinding(const char* theName)
{
	ModTypeManager::ScopedName name(theName, _ReturnAddress());
	return ModConfigManager::GetKey(name.Get());
}

bool FudimoIModInformation::isModLoaded(const char* theDependency)
{
	return ModDependencies::Find(gModManager->getMods(), theDependency) != nullptr;
}

bool FudimoIModInformation::isDataPack(const char* theModId)
{
	auto aMod = gModManager->getModInformation(theModId);
	return aMod && aMod->mDataOnly;
}

int FudimoIModInformation::getTypeCount(ModType theKind)
{
	return (int)ModTypeManager::GetTypes(theKind).size();
}

int FudimoIModInformation::getTypeAt(ModType theKind, int theIndex)
{
	const auto& aTypes = ModTypeManager::GetTypes(theKind);
	return (size_t)theIndex < aTypes.size() ? aTypes[theIndex] : -1;
}

PlantDefinition* FudimoIModInformation::getPlantDefinition(int theType)
{
	if (!ModTypeManager::gDefinitionsReady || theType < 0 ||
		(theType >= NUM_SEED_TYPES && theType <= SEED_ZOMBIE_IMP) ||
		theType > SEED_ZOMBIE_IMP + (int)gModManager->getINewPlants().size()) return nullptr;
	return &gPlantDefs[theType];
}

ProjectileDefinition* FudimoIModInformation::getProjectileDefinition(int theType)
{
	if (!ModTypeManager::gDefinitionsReady || theType < 0 ||
		theType >= NUM_PROJECTILES + (int)gModManager->getINewProjectiles().size()) return nullptr;
	return &gProjectileDefinition[theType];
}

ZombieDefinition* FudimoIModInformation::getZombieDefinition(int theType)
{
	if (!ModTypeManager::gDefinitionsReady || theType < 0 ||
		theType >= NUM_ZOMBIE_TYPES + (int)gModManager->getINewZombies().size()) return nullptr;
	return &GetZombieDefinition((ZombieType)theType);
}

int FudimoIModInformation::getModEntryCount(const char* theGroup)
{
	ModTypeManager::ScopedName name(theGroup, _ReturnAddress());
	return ModEventManager::EntryCount(name.Get());
}

const char* FudimoIModInformation::getModEntryName(const char* theGroup, int theIndex)
{
	ModTypeManager::ScopedName name(theGroup, _ReturnAddress());
	return ModEventManager::EntryName(name.Get(), theIndex);
}

ModInterface* FudimoIModInformation::getModEntry(const char* theGroup, const char* theName, int theMinVersion)
{
	ModTypeManager::ScopedName group(theGroup, _ReturnAddress());
	ModTypeManager::ScopedName name(theName, _ReturnAddress());
	return ModEventManager::FindEntry(group.Get(), name.Get(), theMinVersion);
}

int FudimoIModInformation::QueryNewType(ModType kind, const char* modId, const char* typeId, bool start)
{
	// Both forms can refer to named native entries. There is no "pvz" DLL.
	if (!start && modId && !strcmp(modId, "pvz"))
		return ModTypeManager::LocalName(typeId) ?
			ModTypeManager::Find(kind, (std::string("pvz:") + typeId).c_str()) : -1;
	// Only the one-argument form also accepts a fully qualified name.
	if (!start && !modId && typeId && strchr(typeId, ':'))
	{
		if (!ModTypeManager::ValidName(typeId)) return -1;
		if (!strncmp(typeId, "pvz:", 4)) return ModTypeManager::Find(kind, typeId);
		std::string full(typeId);
		size_t pos = full.find(':');
		return ModTypeManager::Query(kind, gModManager->getModInformation(full.substr(0, pos).c_str()),
			full.c_str() + pos + 1, false);
	}
	auto mod = modId ? gModManager->getModInformation(modId) : ModTypeManager::Caller(_ReturnAddress());
	return ModTypeManager::Query(kind, mod, typeId, start);
}

IMiniGameMap* FudimoIModInformation::QueryBoardMap(Board* theBoard)
{
	return MiniGameManager::GetBoardMap(theBoard);
}

bool FudimoIModInformation::QuerySeedBankPage(SeedBank* theBank, SeedBankPage& thePage)
{
	return SeedBankPages::GetPage(theBank, thePage);
}

bool FudimoIModInformation::ChangeSeedBankPage(SeedBank* theBank, int thePage)
{
	return SeedBankPages::SetPage(theBank, thePage);
}

SeedPacket* FudimoIModInformation::QuerySeedPacket(SeedBank* theBank, int theIndex)
{
	// Packet 还供原版初始化前十个内嵌槽位，公开查询只允许当前实际使用的槽位。
	if (!theBank || !SeedBankPages::Valid(theBank) || theIndex < 0 || theIndex >= theBank->mNumPackets)
		return nullptr;
	return SeedBankPages::Packet(theBank, theIndex);
}
bool FudimoIModInformation::IsRegistryFrozen()
{
	return ModEventManager::RegistryFrozen();
}

ModInterface* FudimoIModInformation::QueryRegistryEntry(const char* theTable, const char* theContract, const char* theName, int theMinVersion)
{
	ModTypeManager::ScopedName table(theTable, _ReturnAddress());
	ModTypeManager::ScopedName name(theName, _ReturnAddress());
	if (!theContract) return nullptr;
	return ModEventManager::FindEntry(table.Get(), name.Get(), theMinVersion, theContract);
}
const ModEventContext* FudimoIModInformation::getCurrentEvent()
{
	return ModEventManager::CurrentEvent();
}

bool FudimoIModInformation::getEventStatistics(ModEventToken theToken, ModEventStatistics& theStats, bool theReset)
{
	return ModEventManager::Statistics(gModManager->getCurrentMod(_ReturnAddress()), theToken, theStats, theReset);
}
bool FudimoIModInformation::DecodeDataValue(const ModDataField& field, const char* text, ModDecodedValue& result)
{
	return ModDataManager::Decode(field, text, result);
}

bool FudimoIModInformation::EncodeDataValue(const ModDataField& field, const ModDecodedValue& value, char* buffer, int capacity)
{
	return ModDataManager::Encode(field, value, buffer, capacity);
}
const char* FudimoIModInformation::getResourceProvider(const char* theName)
{
	return ModResourcePacks::Provider(ModTypeManager::Caller(_ReturnAddress()), theName);
}

unsigned int FudimoIModInformation::getResourceRevision()
{
	return ModResourcePacks::Revision();
}
