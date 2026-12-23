#include "FudimoObjectRegistry.h"
#include "ModManager.h"
#include "ModInformation.h"
#include "../HookAsm/HookAsm.h"
#include "FudimoIModInformation.h"
#include "FudimoIExtraClass.h"
#include "ModLoaderLogger.h"
#include "ModResourceManager.h"
#include "MiniGameManager.h"
#include "../ModInterface/INewMiniGame.h"
#include "../PVZ/PVZ.h"
#include "LawnMowerHook.h"
#include "GridItemHook.h"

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
	return ModResourceManager::RegisterNewBackground(theImage, theOffsetX);
}

int FudimoObjectRegistry::RegisterMiniGame(const char* theName, int theIconIndex)
{
	MiniGameDefinition aDefinition = {};
	aDefinition.mName = theName;
	aDefinition.mIconIndex = theIconIndex;
	aDefinition.mBackground = -1;
	aDefinition.mStartingSun = -1;
	aDefinition.mConveyorBelt = -1;
	return ModResourceManager::RegisterMiniGame(aDefinition, gModManager->getCurrentMod(_ReturnAddress()));
}

int FudimoObjectRegistry::RegisterMiniGame(const MiniGameDefinition& theDefinition)
{
	return ModResourceManager::RegisterMiniGame(theDefinition, gModManager->getCurrentMod(_ReturnAddress()));
}

void FudimoObjectRegistry::RegisterZombieEvent(IZombieEvent* theZombieEvent)
{
	if (theZombieEvent != nullptr)
	{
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

//原版构造函数从 LawnApp 取当前场地，不能把对象分配到另一个 Board。
static bool IsCurrentBoard(Board* theBoard)
{
	if (!gModManager->IsMainThread() || theBoard == nullptr)
	{
		return false;
	}
	LawnApp* aApp = *(LawnApp**)0x6A9F38;
	return aApp != nullptr && aApp->mBoard == theBoard;
}

template<typename T>
static bool CanAddObject(const DataArray<T>& theObjects)
{
	return theObjects.mBlock != nullptr && theObjects.mSize < theObjects.mMaxSize &&
		theObjects.mMaxUsedCount <= theObjects.mMaxSize && theObjects.mFreeListHead <= theObjects.mMaxUsedCount &&
		theObjects.mFreeListHead < theObjects.mMaxSize;
}

LawnMower* FudimoObjectRegistry::AddLawnMower(Board* theBoard, int theRow, LawnMowerType theType)
{
	if (!IsCurrentBoard(theBoard) || theRow < 0 || theRow >= MAX_GRID_SIZE_Y ||
		theType < NUM_MOWER_TYPES || !gModManager->getNewLawnMower(theType - NUM_MOWER_TYPES) ||
		!CanAddObject(theBoard->mLawnMowers))
	{
		return nullptr;
	}
	LawnMower* aLawnMower = theBoard->mLawnMowers.DataArrayAlloc();
	aLawnMower->LawnMowerInitialize(theRow);
	aLawnMower->mMowerType = theType;
	LawnMowerHook::Initialize(aLawnMower);
	return aLawnMower;
}

Coin* FudimoObjectRegistry::AddCoin(Board* theBoard, int theX, int theY, CoinType theType, CoinMotion theMotion)
{
	if (!IsCurrentBoard(theBoard) || theMotion < COIN_MOTION_FROM_SKY ||
		theMotion > COIN_MOTION_FROM_BOSS || theType <= COIN_PRESENT_SURVIVAL_MODE ||
		!gModManager->getNewCoin(theType - COIN_PRESENT_SURVIVAL_MODE - 1) || !CanAddObject(theBoard->mCoins))
	{
		return nullptr;
	}
	return theBoard->AddCoin(theX, theY, theType, theMotion);
}

GridItem* FudimoObjectRegistry::AddGridItem(Board* theBoard, int theGridX, int theGridY, GridItemType theType)
{
	if (!IsCurrentBoard(theBoard) || theGridX < 0 || theGridX >= MAX_GRID_SIZE_X ||
		theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y || theType <= GRIDITEM_IZOMBIE_BRAIN ||
		!gModManager->getNewGridItem(theType - GRIDITEM_IZOMBIE_BRAIN - 1) || !CanAddObject(theBoard->mGridItems))
	{
		return nullptr;
	}
	GridItem* aGridItem = theBoard->mGridItems.DataArrayAlloc();
	aGridItem->mGridItemType = theType;
	aGridItem->mGridX = theGridX;
	aGridItem->mGridY = theGridY;
	aGridItem->mPosX = (float)theBoard->GridToPixelX(theGridX, theGridY);
	aGridItem->mPosY = (float)theBoard->GridToPixelY(theGridX, theGridY);
	aGridItem->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PLANT, theGridY, 800);
	GridItemHook::Initialize(aGridItem);
	return aGridItem;
}

Zombie* FudimoObjectRegistry::AddZombieInRow(Board* theBoard, ZombieType theType, int theRow, int theFromWave)
{
	if (!IsCurrentBoard(theBoard) || theRow < 0 || theRow >= MAX_GRID_SIZE_Y ||
		theType < NUM_ZOMBIE_TYPES || !gModManager->getNewZombie(theType - NUM_ZOMBIE_TYPES) ||
		!CanAddObject(theBoard->mZombies))
	{
		return nullptr;
	}
	return theBoard->AddZombieInRow(theType, theRow, theFromWave);
}

int FudimoObjectRegistry::RegisterNewMiniGame(INewMiniGame* theMiniGame)
{
	if (theMiniGame == nullptr || theMiniGame->GetVTableVersion() < 1 || theMiniGame->GetVTableVersion() > 2)
	{
		return -1;
	}
	return ModResourceManager::RegisterMiniGame(theMiniGame->GetMiniGameDefinition(),
		gModManager->getCurrentMod(_ReturnAddress()), theMiniGame);
}

int FudimoObjectRegistry::GetCurrentMiniGame(Board* theBoard)
{
	return MiniGameManager::GetCurrentMiniGame(theBoard);
}
