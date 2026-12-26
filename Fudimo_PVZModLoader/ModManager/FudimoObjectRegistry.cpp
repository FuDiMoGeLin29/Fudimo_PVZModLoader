#include "FudimoObjectRegistry.h"
#include "ModManager.h"
#include "ModInformation.h"
#include "../HookAsm/HookAsm.h"
#include "FudimoIModInformation.h"
#include "FudimoIModResource.h"
#include "ModUIManager.h"
#include "ModTypeManager.h"
#include "ModConfigManager.h"
#include "BoardSave.h"
#include "PlayerSave.h"
#include "ModDataManager.h"
#include "../ModInterface/ModInterfaceIncludes.h"
#include "NewCursorManager.h"
#include "FudimoIExtraClass.h"
#include "ModLoaderLogger.h"
#include "ModResourceManager.h"
#include "MiniGameManager.h"
#include "../ModInterface/INewMiniGame.h"
#include "../PVZ/PVZ.h"

static_assert(sizeof(DataArray<Zombie>::DataArrayItem) == 0x15C);
static_assert(sizeof(DataArray<Plant>::DataArrayItem) == 0x14C);
static_assert(sizeof(DataArray<Projectile>::DataArrayItem) == 0x94);
static_assert(sizeof(DataArray<Coin>::DataArrayItem) == 0xD8);
static_assert(sizeof(DataArray<LawnMower>::DataArrayItem) == 0x48);
static_assert(sizeof(DataArray<GridItem>::DataArrayItem) == 0xEC);
static_assert(sizeof(DataArray<Reanimation>::DataArrayItem) == 0xA0);
IHookError FudimoObjectRegistry::RegistryHookBegin(LPVOID hookAddress, IHookCallBack callBack, IOriginalCodeLocation originalCodeLocation, LPCVOID jmpBackAddress)
{
	if (gModManager->IsMainThread())
	{
		return (IHookError)::HookBegin(hookAddress, (HookCallBack)callBack, (OriginalCodeLocation)originalCodeLocation, jmpBackAddress);
	}
	else
	{
		return IHookError::ErrorBadParameter;
	}
}

bool FudimoObjectRegistry::RegistryHookStop(LPVOID hookAddress)
{
	if (gModManager->IsMainThread())
	{
		return ::HookStop(hookAddress);
	}
	else
	{
		return false;
	}
}

IHookError FudimoObjectRegistry::RegistryHookFunctionBegin(LPVOID newFunc, LPVOID* oldFunc)
{
	if (gModManager->IsMainThread())
	{
		return (IHookError)::HookFunctionBegin(newFunc, oldFunc);
	}
	else
	{
		return IHookError::ErrorBadParameter;
	}
}

bool FudimoObjectRegistry::RegistryHookFunctionStop(LPVOID* oldFunc)
{
	if (gModManager->IsMainThread())
	{
		return ::HookFunctionStop(oldFunc);
	}
	else
	{
		return false;
	}
}

IModInformation* FudimoObjectRegistry::getIModInformation()
{
	return gModManager->getIModInformation();
}

void FudimoObjectRegistry::RegisterProjectile(INewProjectile* theNewProjectile)
{
	if (theNewProjectile != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getINewProjectiles().push_back(theNewProjectile);
	}
	else
	{
#pragma push_macro("ERROR")
#undef ERROR
		gModManager->getLogger().Log(LogLevel::ERROR, "注册新子弹失败！请在主线程并且在初始化函数内注册！");
		MessageBoxA(NULL, "注册新子弹失败！请在主线程并且在初始化函数内注册！", "错误", MB_ICONERROR | MB_OK);
		exit(1);
#pragma pop_macro("ERROR")
	}
}

void FudimoObjectRegistry::RegisterProjectileEvent(IProjectileEvent* theProjectileEvent)
{
	if (theProjectileEvent == nullptr)
	{
		return;
	}
	ModEventManager::Track(gModManager->getCurrentMod(nullptr), theProjectileEvent);
	gModManager->getIProjectileEvents().push_back(theProjectileEvent);
}

void FudimoObjectRegistry::RegisterProjectileExtraClass(size_t theExtraClassSize)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getProjectileExtraClass().RegisterExtraClass(aMod->mModId, theExtraClassSize);
	}
}

void FudimoObjectRegistry::RegisterNewImage(const char* theImageId, Sexy::Image*& theReturnNewImage)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && theImageId != nullptr)
	{
		gModManager->AddNewImage(false, aMod->mModId.c_str(), theImageId, &theReturnNewImage);
	}
}

void FudimoObjectRegistry::RegisterNewImageFromFilename(const char* theImageFilename, Sexy::Image*& theReturnNewImage)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && theImageFilename != nullptr)
	{
		gModManager->AddNewImage(true, aMod->mModId.c_str(), theImageFilename, &theReturnNewImage);
	}
}

void FudimoObjectRegistry::RegisterProjectileSave(IProjectileSave* theProjectileSave)
{
	if (theProjectileSave == nullptr)
	{
		return;
	}
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && theProjectileSave != nullptr)
	{
		gModManager->getProjectileSaves()[aMod->mModId].push_back(theProjectileSave);
	}
}

void FudimoObjectRegistry::RegisterReanimation(INewReanimation* theNewReanimation)
{
	if (theNewReanimation != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getINewReanimations().push_back(theNewReanimation);
	}
	else
	{
#pragma push_macro("ERROR")
#undef ERROR
		gModManager->getLogger().Log(LogLevel::ERROR, "注册新动画失败！请在主线程并且在初始化函数内注册！");
		MessageBoxA(NULL, "注册新动画失败！请在主线程并且在初始化函数内注册！", "错误", MB_ICONERROR | MB_OK);
		exit(1);
#pragma pop_macro("ERROR")
	}
}

void FudimoObjectRegistry::RegisterReanimationEvent(IReanimationEvent* theReanimationEvent)
{
	if (theReanimationEvent == nullptr)
	{
		return;
	}
	ModEventManager::Track(gModManager->getCurrentMod(nullptr), theReanimationEvent);
	gModManager->getIReanimationEvents().push_back(theReanimationEvent);
}

void FudimoObjectRegistry::RegisterReanimationExtraClass(size_t theExtraClassSize)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getReanimationExtraClass().RegisterExtraClass(aMod->mModId, theExtraClassSize);
	}
}

void FudimoObjectRegistry::RegisterReanimationSave(IReanimationSave* theReanimationSave)
{
	if (theReanimationSave == nullptr)
	{
		return;
	}
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && theReanimationSave != nullptr)
	{
		gModManager->getReanimationSaves()[aMod->mModId].push_back(theReanimationSave);
	}
}

void FudimoObjectRegistry::RegisterPlant(INewPlant* theNewPlant)
{
	if (theNewPlant != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getINewPlants().push_back(theNewPlant);
	}
	else
	{
#pragma push_macro("ERROR")
#undef ERROR
		gModManager->getLogger().Log(LogLevel::ERROR, "注册新植物失败！请在主线程并且在初始化函数内注册！");
		MessageBoxA(NULL, "注册新植物失败！请在主线程并且在初始化函数内注册！", "错误", MB_ICONERROR | MB_OK);
		exit(1);
#pragma pop_macro("ERROR")
	}
}

void FudimoObjectRegistry::RegisterPlantEvent(IPlantEvent* thePlantEvent)
{
	if (thePlantEvent == nullptr)
	{
		return;
	}
	ModEventManager::Track(gModManager->getCurrentMod(nullptr), thePlantEvent);
	gModManager->getIPlantEvents().push_back(thePlantEvent);
}

void FudimoObjectRegistry::RegisterPlantExtraClass(size_t theExtraClassSize)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getPlantExtraClass().RegisterExtraClass(aMod->mModId, theExtraClassSize);
	}
}

void FudimoObjectRegistry::RegisterPlantSave(IPlantSave* thePlantSave)
{
	if (thePlantSave == nullptr)
	{
		return;
	}
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && thePlantSave != nullptr)
	{
		gModManager->getPlantSaves()[aMod->mModId].push_back(thePlantSave);
	}
}

void FudimoObjectRegistry::RegisterSpecialSeedCard(INewSpecialSeedCard* theNewSpecialSeedCard)
{
	if (theNewSpecialSeedCard != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getINewSpecialSeedCards().push_back(theNewSpecialSeedCard);
	}
	else
	{
#pragma push_macro("ERROR")
#undef ERROR
		gModManager->getLogger().Log(LogLevel::ERROR, "注册新卡牌失败！请在主线程并且在初始化函数内注册！");
		MessageBoxA(NULL, "注册新卡牌失败！请在主线程并且在初始化函数内注册！", "错误", MB_ICONERROR | MB_OK);
		exit(1);
#pragma pop_macro("ERROR")
	}
}

void FudimoObjectRegistry::RegisterGridItemEvent(IGridItemEvent* theGridItemEvent)
{
	if (theGridItemEvent != nullptr)
	{
		ModEventManager::Track(gModManager->getCurrentMod(nullptr), theGridItemEvent);
		gModManager->getIGridItemEvents().push_back(theGridItemEvent);
	}
}

void FudimoObjectRegistry::RegisterGridItemExtraClass(size_t theExtraClassSize)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		ExtraClassManager& anExtraClass = gModManager->getGridItemExtraClass();
		if (anExtraClass.getSize(aMod->mModId.c_str()) == 0)
		{
			anExtraClass.RegisterExtraClass(aMod->mModId, theExtraClassSize);
		}
	}
}

void FudimoObjectRegistry::RegisterGridItemSave(IGridItemSave* theGridItemSave)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && theGridItemSave != nullptr)
	{
		gModManager->getGridItemSaves()[aMod->mModId].push_back(theGridItemSave);
	}
}

void FudimoObjectRegistry::RegisterLawnMowerEvent(ILawnMowerEvent* theLawnMowerEvent)
{
	if (theLawnMowerEvent != nullptr)
	{
		ModEventManager::Track(gModManager->getCurrentMod(nullptr), theLawnMowerEvent);
		gModManager->getILawnMowerEvents().push_back(theLawnMowerEvent);
	}
}

void FudimoObjectRegistry::RegisterLawnMowerExtraClass(size_t theExtraClassSize)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		ExtraClassManager& anExtraClass = gModManager->getLawnMowerExtraClass();
		if (anExtraClass.getSize(aMod->mModId.c_str()) == 0)
		{
			anExtraClass.RegisterExtraClass(aMod->mModId, theExtraClassSize);
		}
	}
}

void FudimoObjectRegistry::RegisterLawnMowerSave(ILawnMowerSave* theLawnMowerSave)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && theLawnMowerSave != nullptr)
	{
		gModManager->getLawnMowerSaves()[aMod->mModId].push_back(theLawnMowerSave);
	}
}

void FudimoObjectRegistry::RegisterCoinEvent(ICoinEvent* theCoinEvent)
{
	if (theCoinEvent != nullptr)
	{
		ModEventManager::Track(gModManager->getCurrentMod(nullptr), theCoinEvent);
		gModManager->getICoinEvents().push_back(theCoinEvent);
	}
}

void FudimoObjectRegistry::RegisterCoinExtraClass(size_t theExtraClassSize)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		ExtraClassManager& anExtraClass = gModManager->getCoinExtraClass();
		if (anExtraClass.getSize(aMod->mModId.c_str()) == 0)
		{
			anExtraClass.RegisterExtraClass(aMod->mModId, theExtraClassSize);
		}
	}
}

void FudimoObjectRegistry::RegisterCoinSave(ICoinSave* theCoinSave)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && theCoinSave != nullptr)
	{
		gModManager->getCoinSaves()[aMod->mModId].push_back(theCoinSave);
	}
}

int FudimoObjectRegistry::RegisterNewBackground(Sexy::Image* theImage, int theOffsetX)
{
	if (!gModManager->IsMainThread()) return -1;
	return ModResourceManager::RegisterNewBackground(theImage, theOffsetX, gModManager->getCurrentMod(_ReturnAddress()));
}

int FudimoObjectRegistry::RegisterBackground(INewBackground* theNewBackground)
{
	if (!gModManager->IsMainThread() || !gModManager->IsInitializing()) return -1;
	return ModResourceManager::RegisterBackground(theNewBackground, gModManager->getCurrentMod(_ReturnAddress()));
}

void FudimoObjectRegistry::RegisterZombieEvent(IZombieEvent* theZombieEvent)
{
	if (theZombieEvent != nullptr)
	{
		ModEventManager::Track(gModManager->getCurrentMod(nullptr), theZombieEvent);
		gModManager->getIZombieEvents().push_back(theZombieEvent);
	}
}

void FudimoObjectRegistry::RegisterZombieExtraClass(size_t theExtraClassSize)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		ExtraClassManager& anExtraClass = gModManager->getZombieExtraClass();
		if (anExtraClass.getSize(aMod->mModId.c_str()) == 0)
		{
			anExtraClass.RegisterExtraClass(aMod->mModId, theExtraClassSize);
		}
	}
}

void FudimoObjectRegistry::RegisterZombieSave(IZombieSave* theZombieSave)
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod != nullptr && theZombieSave != nullptr)
	{
		gModManager->getZombieSaves()[aMod->mModId].push_back(theZombieSave);
	}
}


void FudimoObjectRegistry::RegisterZombie(INewZombie* theNewZombie)
{
	if (theNewZombie != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getINewZombies().push_back(theNewZombie);
	}
	else
	{
		MessageBoxA(nullptr, "注册新僵尸失败！请在主线程的 ModInit 中传入有效对象。", "错误", MB_ICONERROR | MB_OK);
		exit(1);
	}
}

void FudimoObjectRegistry::RegisterLawnMower(INewLawnMower* theNewLawnMower)
{
	if (theNewLawnMower != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getINewLawnMowers().push_back(theNewLawnMower);
	}
	else
	{
		MessageBoxA(nullptr, "注册新小推车失败！请在主线程的 ModInit 中传入有效对象。", "错误", MB_ICONERROR | MB_OK);
		exit(1);
	}
}

void FudimoObjectRegistry::RegisterCoin(INewCoin* theNewCoin)
{
	if (theNewCoin != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getINewCoins().push_back(theNewCoin);
	}
	else
	{
		MessageBoxA(nullptr, "注册新掉落物失败！请在主线程的 ModInit 中传入有效对象。", "错误", MB_ICONERROR | MB_OK);
		exit(1);
	}
}

void FudimoObjectRegistry::RegisterGridItem(INewGridItem* theNewGridItem)
{
	if (theNewGridItem != nullptr && gModManager->IsMainThread() && gModManager->IsInitializing())
	{
		gModManager->getINewGridItems().push_back(theNewGridItem);
	}
	else
	{
		MessageBoxA(nullptr, "注册新场地物品失败！请在主线程的 ModInit 中传入有效对象。", "错误", MB_ICONERROR | MB_OK);
		exit(1);
	}
}

int FudimoObjectRegistry::RegisterNewMiniGame(INewMiniGame* theMiniGame)
{
	return ModResourceManager::RegisterNewMiniGame(theMiniGame, gModManager->getCurrentMod(_ReturnAddress()));
}

int FudimoObjectRegistry::GetCurrentMiniGame(Board* theBoard)
{
	return MiniGameManager::GetCurrentMiniGame(theBoard);
}

bool FudimoObjectRegistry::RegisterUI(UIScreen theScreen, IUIExtension* theExtension)
{
	return ModUIManager::Register(theScreen, theExtension, gModManager->getCurrentMod(nullptr));
}

MusicTune FudimoObjectRegistry::RegisterNewMusic(const char* theFilename, bool theLoop, int theOffset)
{
	auto aMod = gModManager->getCurrentMod(nullptr);
	auto& aCatalog = gModManager->getIModResource()->GetCatalog();
	auto aSong = aCatalog.AddMusic(aMod, theFilename, theLoop, theOffset, false);
	return aSong ? aSong->mTune : MUSIC_TUNE_NONE;
}

bool FudimoObjectRegistry::RegisterNewSound(const char* theFilename, int& theSoundId)
{
	auto aMod = gModManager->getCurrentMod(nullptr);
	auto& aCatalog = gModManager->getIModResource()->GetCatalog();
	return aCatalog.AddSound(aMod, theFilename, &theSoundId) != nullptr;
}

FoleyType FudimoObjectRegistry::RegisterNewFoley(const FoleyParams& theParams)
{
	if (!gModManager->getCurrentMod(nullptr)) return FOLEY_NONE;
	return gModManager->getIModResource()->GetCatalog().AddFoley(theParams);
}

CursorType FudimoObjectRegistry::RegisterNewCursor(INewCursor* theCursor)
{
	return NewCursorManager::Register(theCursor, gModManager->getCurrentMod(nullptr));
}

bool FudimoObjectRegistry::SetCursorType(Board* theBoard, CursorType theType)
{
	return NewCursorManager::SetCursorType(theBoard, theType);
}

bool FudimoObjectRegistry::RegisterNewFont(const char* theFontId, Sexy::Font*& theFont)
{
	return gModManager->getIModResource()->GetFonts().Add(gModManager->getCurrentMod(nullptr),
		ModFont::Source::Resource, theFontId, theFont);
}

bool FudimoObjectRegistry::RegisterNewFontFromFilename(const char* theFilename, Sexy::Font*& theFont)
{
	return gModManager->getIModResource()->GetFonts().Add(gModManager->getCurrentMod(nullptr),
		ModFont::Source::File, theFilename, theFont);
}

bool FudimoObjectRegistry::RegisterNewSysFont(const char* theFace, Sexy::Font*& theFont, const SysFontSettings& theSettings)
{
	return gModManager->getIModResource()->GetFonts().Add(gModManager->getCurrentMod(nullptr),
		ModFont::Source::System, theFace, theFont, theSettings);
}

bool FudimoObjectRegistry::RegisterCustomFont(INewFont* theFactory, Sexy::Font*& theFont)
{
	return gModManager->getIModResource()->GetFonts().Add(gModManager->getCurrentMod(nullptr),
		ModFont::Source::Custom, nullptr, theFont, {}, theFactory);
}

bool FudimoObjectRegistry::RegisterModEvent(IModEvent* theEvent)
{
	return ModEventManager::Register(ModEventManager::gModEvents, gModManager->getCurrentMod(nullptr), theEvent);
}

bool FudimoObjectRegistry::RegisterBoardEvent(IBoardEvent* theEvent, EventPriority thePriority)
{
	return ModEventManager::Register(ModEventManager::gBoardEvents, gModManager->getCurrentMod(nullptr), theEvent, thePriority);
}

bool FudimoObjectRegistry::RegisterLootModifier(ILootModifier* theModifier, EventPriority thePriority)
{
	return ModEventManager::Register(ModEventManager::gLootModifiers, gModManager->getCurrentMod(nullptr), theModifier, thePriority);
}

bool FudimoObjectRegistry::SetEventPriority(ModInterface* theEvent, EventPriority thePriority)
{
	return ModEventManager::SetPriority(gModManager->getCurrentMod(nullptr), theEvent, thePriority);
}

bool FudimoObjectRegistry::RegisterBoardSave(const char* theName, int theVersion, IBoardSave* theSave)
{
	return BoardSave::Register(gModManager->getCurrentMod(nullptr), theName, theVersion, theSave);
}

bool FudimoObjectRegistry::RegisterTypeAlias(ModType theKind, const char* theOldId, const char* theNewId)
{
	return ModTypeManager::RegisterAlias(gModManager->getCurrentMod(nullptr), theKind, theOldId, theNewId);
}

bool FudimoObjectRegistry::RegisterTag(ModType theKind, const char* theTag, const char* theEntry)
{
	return gModManager->getCurrentMod(nullptr) && ModTypeManager::RegisterTag(theKind, theTag, theEntry);
}

bool FudimoObjectRegistry::RegisterModInterface(const char* theName, ModInterface* theInterface)
{
	return ModEventManager::RegisterInterface(gModManager->getCurrentMod(nullptr), theName, theInterface);
}

bool FudimoObjectRegistry::RegisterCapability(CapabilityTarget theTarget, const char* theName, ICapabilityProvider* theProvider)
{
	return ModEventManager::RegisterCapability(gModManager->getCurrentMod(nullptr), theTarget, theName, theProvider);
}

bool FudimoObjectRegistry::SendModMessage(const char* theModId, const char* theKey, const void* theData, int theSize)
{
	return ModEventManager::Send(gModManager->getCurrentMod(nullptr), theModId, theKey, theData, theSize);
}

bool FudimoObjectRegistry::RegisterConfigBool(const char* theName, bool& theValue, const char* theDescription)
{
	return ModConfigManager::RegisterBool(gModManager->getCurrentMod(nullptr), theName, theValue, theDescription);
}

bool FudimoObjectRegistry::RegisterConfigInt(const char* theName, int& theValue, int theMin, int theMax, const char* theDescription)
{
	return ModConfigManager::RegisterInt(gModManager->getCurrentMod(nullptr), theName, theValue, theMin, theMax, theDescription);
}

bool FudimoObjectRegistry::RegisterConfigFloat(const char* theName, float& theValue, float theMin, float theMax, const char* theDescription)
{
	return ModConfigManager::RegisterFloat(gModManager->getCurrentMod(nullptr), theName, theValue, theMin, theMax, theDescription);
}

bool FudimoObjectRegistry::RegisterConfigString(const char* theName, char* theBuffer, int theCapacity, const char* theDescription)
{
	return ModConfigManager::RegisterString(gModManager->getCurrentMod(nullptr), theName, theBuffer, theCapacity, theDescription);
}

bool FudimoObjectRegistry::RegisterKeyBinding(const char* theName, int theDefaultKey, IKeyBinding* theBinding, EventPriority thePriority, const char* theDescription)
{
	return ModConfigManager::RegisterKey(gModManager->getCurrentMod(nullptr), theName, theDefaultKey, theBinding, thePriority, theDescription);
}

bool FudimoObjectRegistry::ReloadModConfig()
{
	return ModConfigManager::Reload();
}

bool FudimoObjectRegistry::RegisterPlayerSave(const char* theName, int theVersion, IPlayerSave* theSave)
{
	return PlayerSave::Register(gModManager->getCurrentMod(nullptr), theName, theVersion, theSave);
}

bool FudimoObjectRegistry::RegisterModEntry(const char* theGroup, const char* theName, ModInterface* theEntry)
{
	return ModEventManager::RegisterEntry(gModManager->getCurrentMod(nullptr), theGroup, theName, theEntry);
}

bool FudimoObjectRegistry::RegisterCustomEvent(const char* theName, ICustomEvent* theEvent, int theMinVersion, EventPriority thePriority)
{
	return ModEventManager::RegisterCustom(gModManager->getCurrentMod(nullptr), theName, theEvent, theMinVersion, thePriority);
}

ModEventResult FudimoObjectRegistry::PostCustomEvent(const char* theName, ModInterface* theData)
{
	return ModEventManager::Post(theName, theData);
}

bool FudimoObjectRegistry::RegisterDataSection(const char* theName, IModDataReader* theReader)
{
	return ModDataManager::RegisterReader(gModManager->getCurrentMod(nullptr), theName, theReader);
}

bool FudimoObjectRegistry::ReloadModData()
{
	return ModDataManager::Reload();
}

bool FudimoObjectRegistry::RegisterSeedPacketEvent(ISeedPacketEvent* theEvent, EventPriority thePriority)
{
	return ModEventManager::Register(ModEventManager::gSeedPacketEvents, gModManager->getCurrentMod(nullptr), theEvent, thePriority);
}
