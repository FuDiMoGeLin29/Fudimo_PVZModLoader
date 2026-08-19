#pragma once
#include "ModInformation.h"
#include "../ModInterface/IProjectileSave.h"
#include "../ModInterface/IReanimationSave.h"
#include "../ModInterface/IPlantSave.h"
#include <map>
#include <set>
#include <vector>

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

	ModInformation* mCurrentInitMod;
	//子弹相关
	std::vector<INewProjectile*> mNewProjectiles;
	std::vector<IProjectileEvent*> mProjectileEvents;
	std::map<std::string, std::vector<IProjectileSave*>> mProjectileSaves;
	std::map<std::string, size_t> mModProjectileExtraClassSizes;
	std::map<std::string, size_t> mModProjectileExtraClassOffsets;
	size_t mProjectileExtraClassAllSize;

	bool mIsInitializing;
	bool mInitialized;
	DWORD mMainThreadId;

	std::vector<NewImage> mNewImages;
	//动画相关
	std::vector<INewReanimation*> mNewReanimations;
	std::vector<IReanimationEvent*> mReanimationEvents;
	std::map<std::string, std::vector<IReanimationSave*>> mReanimationSaves;
	std::map<std::string, size_t> mModReanimationExtraClassSizes;
	std::map<std::string, size_t> mModReanimationExtraClassOffsets;
	size_t mReanimationExtraClassAllSize;
	//植物相关
	std::vector<INewPlant*> mNewPlants;
	std::vector<IPlantEvent*> mPlantEvents;
	std::map<std::string, std::vector<IPlantSave*>> mPlantSaves;
	std::map<std::string, size_t> mModPlantExtraClassSizes;
	std::map<std::string, size_t> mModPlantExtraClassOffsets;
	size_t mPlantExtraClassAllSize;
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
	//子弹相关
	INewProjectile* getNewProjectile(int theId);
	std::vector<INewProjectile*>& getINewProjectiles();
	std::vector<IProjectileEvent*>& getIProjectileEvents();
	std::vector<IProjectileSave*>& getProjectileSaves(const char* modId);
	std::map<std::string, size_t>& getModProjectileExtraClassSizes();
	std::map<std::string, size_t>& getModProjectileExtraClassOffsets();
	//size_t getModProjectileExtraClassSize(const char* modId);
	//size_t getModProjectileExtraClassOffset(const char* modId);
	void AddProjectileExtraClassAllSize(size_t theSize);
	size_t getProjectileExtraClassAllSize();

	FudimoIExtraClass* getIExtraClass();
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
	std::vector<IReanimationSave*>& getReanimationSaves(const char* modId);
	std::map<std::string, size_t>& getModReanimationExtraClassSizes();
	std::map<std::string, size_t>& getModReanimationExtraClassOffsets();
	//size_t getModReanimationExtraClassSize(const char* modId);
	//size_t getModReanimationExtraClassOffset(const char* modId);
	void AddReanimationExtraClassAllSize(size_t theSize);
	size_t getReanimationExtraClassAllSize();
	//植物相关
	INewPlant* getNewPlant(int theId);
	std::vector<INewPlant*>& getINewPlants();
	std::vector<IPlantEvent*>& getIPlantEvents();
	std::vector<IPlantSave*>& getPlantSaves(const char* modId);
	std::map<std::string, size_t>& getModPlantExtraClassSizes();
	std::map<std::string, size_t>& getModPlantExtraClassOffsets();
	//size_t getModPlantExtraClassSize(const char* modId);
	//size_t getModPlantExtraClassOffset(const char* modId);
	void AddPlantExtraClassAllSize(size_t theSize);
	size_t getPlantExtraClassAllSize();

	INewSpecialSeedCard* getNewSpecialSeedCard(int theId);
	std::vector<INewSpecialSeedCard*>& getINewSpecialSeedCards();
};

using ModIdFunc = const char* (*)();
using ModNameFunc = const char* (*)();
using ModDescriptionFunc = const char* (*)();
using ModVersionFunc = const char* (*)();
using ModAuthorFunc = const char* (*)();
using DependModIdsFunc = void (*)(const char*** outIds, int* outCount);
using ModInitFunc = bool (*)(IObjectRegistry* registry);

extern ModManager* gModManager;