#pragma once
#include "ModInformation.h"
#include "../ModInterface/IProjectileSave.h"
#include "../ModInterface/IReanimationSave.h"
#include "../ModInterface/IPlantSave.h"
#include "ExtraClassManager.h"
#include "../ModInterface/IZombieSave.h"
#include "../ModInterface/IGridItemSave.h"
#include "../ModInterface/ILawnMowerSave.h"
#include "../ModInterface/ICoinSave.h"
#include <map>
#include <set>
#include <vector>

class IZombieEvent;
class INewZombie;
class INewLawnMower;
class INewCoin;
class INewGridItem;
class INewBackground;
class FudimoIModResource;
class IGridItemEvent;
class ILawnMowerEvent;
class ICoinEvent;
class FudimoObjectRegistry;
class FudimoIModInformation;
class FudimoIExtraClass;
class INewProjectile;
class IProjectileEvent;
class IObjectRegistry;
class ModLoaderLogger;
class INewReanimation;
class IReanimationEvent;
class INewPlant;
class IPlantEvent;
class INewSpecialSeedCard;
namespace Sexy
{
	class Image;
}

struct NewImage {
	NewImage(bool isUseFilename, const char* theModId, const char* theImageIdOrFilename, Sexy::Image** theReturnNewImage) :
		mIsUseFilename(isUseFilename),
		mImageIdOrFilename(theImageIdOrFilename),
		mModId(theModId),
		mReturnNewImage(theReturnNewImage)
	{}
	NewImage(const NewImage& other):
		mIsUseFilename(other.mIsUseFilename),
		mImageIdOrFilename(other.mImageIdOrFilename),
		mModId(other.mModId),
		mReturnNewImage(other.mReturnNewImage)
	{}
	NewImage() : mIsUseFilename(false), mImageIdOrFilename(""), mModId(""), mReturnNewImage(nullptr) {}
	~NewImage() {}
	bool mIsUseFilename;
	std::string mImageIdOrFilename;
	std::string mModId;
	Sexy::Image** mReturnNewImage;
};

class ModManager
{
private:
	constexpr static const char* mModExtension = ".dll";
	ModLoaderLogger& mLogger;
	std::vector<ModInformation> mMods;
	std::set<std::string> mHasInitModIds;

	FudimoObjectRegistry* mObjectRegistry;
	FudimoIModInformation* mIModInformation;
	FudimoIExtraClass* mIExtraClass;
	FudimoIModResource* mIModResource;

	ModInformation* mCurrentInitMod;
	//子弹相关
	std::vector<INewProjectile*> mNewProjectiles;
	std::vector<IProjectileEvent*> mProjectileEvents;
	std::map<std::string, std::vector<IProjectileSave*>> mProjectileSaves;
	ExtraClassManager mProjectileExtraClass;

	bool mIsInitializing;
	bool mInitialized;
	DWORD mMainThreadId;

	std::vector<NewImage> mNewImages;
	//动画相关
	std::vector<INewReanimation*> mNewReanimations;
	std::vector<IReanimationEvent*> mReanimationEvents;
	std::map<std::string, std::vector<IReanimationSave*>> mReanimationSaves;
	ExtraClassManager mReanimationExtraClass;
	//植物相关
	std::vector<INewPlant*> mNewPlants;
	std::vector<IPlantEvent*> mPlantEvents;
	std::map<std::string, std::vector<IPlantSave*>> mPlantSaves;
	ExtraClassManager mPlantExtraClass;
	//僵尸相关
	std::vector<INewZombie*> mNewZombies;
	std::vector<IZombieEvent*> mZombieEvents;
	std::map<std::string, std::vector<IZombieSave*>> mZombieSaves;
	ExtraClassManager mZombieExtraClass;
	//关卡背景
	std::vector<INewBackground*> mNewBackgrounds;
	//场地物品相关
	std::vector<INewGridItem*> mNewGridItems;
	std::vector<IGridItemEvent*> mGridItemEvents;
	std::map<std::string, std::vector<IGridItemSave*>> mGridItemSaves;
	ExtraClassManager mGridItemExtraClass;
	//小推车相关
	std::vector<INewLawnMower*> mNewLawnMowers;
	std::vector<ILawnMowerEvent*> mLawnMowerEvents;
	std::map<std::string, std::vector<ILawnMowerSave*>> mLawnMowerSaves;
	ExtraClassManager mLawnMowerExtraClass;
	//掉落物相关
	std::vector<INewCoin*> mNewCoins;
	std::vector<ICoinEvent*> mCoinEvents;
	std::map<std::string, std::vector<ICoinSave*>> mCoinSaves;
	ExtraClassManager mCoinExtraClass;
	//卡牌相关
	std::vector<INewSpecialSeedCard*> mNewSpecialSeedCards;

public:
	ModManager();
	~ModManager();
	void ReadDisableMods(std::set<std::string>& OUT theDisableMods);
	void LoadMods();
	void InitModAndDependMod(ModInformation& modInfo, IObjectRegistry* registry, std::set<std::string>& alreadyModIds);
	void InitModStartTypes(ModInformation& modInfo);
	void ModAfterProcessing(ModInformation& modInfo);
	std::vector<ModInformation>& getMods();
	ModInformation* getModInformation(const char* modId);
	FudimoIModInformation* getIModInformation();

	ModInformation* getCurrentMod(LPVOID theReturnAddress);
	// 原版资源函数会重入。即便在 ModInit 中也要区分调用来自 Mod、游戏还是加载器。
	ModInformation* getModByAddress(LPVOID theReturnAddress)
	{
		if (!theReturnAddress) return nullptr;
		HMODULE aModule = nullptr;
		if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			(LPCWSTR)theReturnAddress, &aModule))
		{
			return nullptr;
		}
		for (ModInformation& aMod : mMods)
		{
			if (aMod.mModuleHandle == aModule)
			{
				return &aMod;
			}
		}
		return nullptr;
	}
	//子弹相关
	INewProjectile* getNewProjectile(int theId);
	std::vector<INewProjectile*>& getINewProjectiles();
	std::vector<IProjectileEvent*>& getIProjectileEvents();
	std::map<std::string, std::vector<IProjectileSave*>>& getProjectileSaves();
	ExtraClassManager& getProjectileExtraClass();

	FudimoIExtraClass* getIExtraClass();
	FudimoIModResource* getIModResource();
	bool IsInitializing();
	bool Initialized();
	bool IsMainThread();
	ModLoaderLogger& getLogger();
	void AddNewImage(bool isUseFilename, const char* theModId, const char* theImageIdOrFilename, Sexy::Image** theReturnNewImage);
	std::vector<NewImage>& getNewImages();
	//动画相关
	INewReanimation* getNewReanimation(int theId);
	std::vector<INewReanimation*>& getINewReanimations();
	std::vector<IReanimationEvent*>& getIReanimationEvents();
	std::map<std::string, std::vector<IReanimationSave*>>& getReanimationSaves();
	ExtraClassManager& getReanimationExtraClass();
	//植物相关
	INewPlant* getNewPlant(int theId);
	std::vector<INewPlant*>& getINewPlants();
	std::vector<IPlantEvent*>& getIPlantEvents();
	std::map<std::string, std::vector<IPlantSave*>>& getPlantSaves();
	ExtraClassManager& getPlantExtraClass();

	INewSpecialSeedCard* getNewSpecialSeedCard(int theId);
	std::vector<INewSpecialSeedCard*>& getINewSpecialSeedCards();
	//僵尸相关
	INewZombie* getNewZombie(int theId);
	std::vector<INewZombie*>& getINewZombies();
	std::vector<IZombieEvent*>& getIZombieEvents();
	std::map<std::string, std::vector<IZombieSave*>>& getZombieSaves();
	ExtraClassManager& getZombieExtraClass();
	//关卡背景
	std::vector<INewBackground*>& getINewBackgrounds();
	//场地物品相关
	INewGridItem* getNewGridItem(int theId);
	std::vector<INewGridItem*>& getINewGridItems();
	std::vector<IGridItemEvent*>& getIGridItemEvents();
	std::map<std::string, std::vector<IGridItemSave*>>& getGridItemSaves();
	ExtraClassManager& getGridItemExtraClass();
	//小推车相关
	INewLawnMower* getNewLawnMower(int theId);
	std::vector<INewLawnMower*>& getINewLawnMowers();
	std::vector<ILawnMowerEvent*>& getILawnMowerEvents();
	std::map<std::string, std::vector<ILawnMowerSave*>>& getLawnMowerSaves();
	ExtraClassManager& getLawnMowerExtraClass();
	//掉落物相关
	INewCoin* getNewCoin(int theId);
	std::vector<INewCoin*>& getINewCoins();
	std::vector<ICoinEvent*>& getICoinEvents();
	std::map<std::string, std::vector<ICoinSave*>>& getCoinSaves();
	ExtraClassManager& getCoinExtraClass();
};

using ModIdFunc = const char* (*)();
using ModNameFunc = const char* (*)();
using ModDescriptionFunc = const char* (*)();
using ModVersionFunc = const char* (*)();
using ModAuthorFunc = const char* (*)();
using DependModIdsFunc = void (*)(const char*** outIds, int* outCount);
using ModInitFunc = bool (*)(IObjectRegistry* registry);

extern ModManager* gModManager;