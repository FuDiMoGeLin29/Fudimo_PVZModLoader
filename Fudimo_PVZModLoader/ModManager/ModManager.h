#pragma once
#include "ModInformation.h"
#include <map>
#include <set>
#include <vector>

class FudimoObjectRegistry;
class FudimoIModInformation;
class FudimoIExtraClass;
class INewProjectile;
class IProjectileEvent;
class IObjectRegistry;
class IProjectileSave;
class ModLoaderLogger;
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

	std::vector<INewProjectile*> mNewProjectiles;
	std::vector<IProjectileEvent*> mProjectileEvents;
	std::map<std::string, std::vector<IProjectileSave*>> mProjectileSaves;
	ModInformation* mCurrentInitMod;
	std::map<std::string, size_t> mModProjectileExtraClassSizes;
	std::map<std::string, size_t> mModProjectileExtraClassOffsets;
	size_t mProjectileExtraClassAllSize;

	bool mIsInitializing;
	DWORD mMainThreadId;

	std::vector<NewImage> mNewImages;


public:
	ModManager();
	~ModManager();
	void ReadDisableMods(std::set<std::string>& OUT theDisableMods);
	void LoadMods();
	void InitModAndDependMod(ModInformation& modInfo, IObjectRegistry* registry, std::set<std::string>& alreadyModIds);
	std::vector<ModInformation>& getMods();
	ModInformation* getModInformation(const char* modId);
	FudimoIModInformation* getIModInformation();
	INewProjectile* getNewProjectile(int theId);
	std::vector<INewProjectile*>& getINewProjectiles();
	std::vector<IProjectileEvent*>& getIProjectileEvents();
	std::vector<IProjectileSave*>& getProjectileSaves(const char* modId);
	ModInformation* getCurrentMod(LPVOID theReturnAddress);
	std::map<std::string, size_t>& getModProjectileExtraClassSizes();
	std::map<std::string, size_t>& getModProjectileExtraClassOffsets();
	//size_t getModProjectileExtraClassSize(const char* modId);
	//size_t getModProjectileExtraClassOffset(const char* modId);
	void AddProjectileExtraClassAllSize(size_t size);
	size_t getProjectileExtraClassAllSize();
	FudimoIExtraClass* getIExtraClass();
	bool IsInitializing();
	bool IsMainThread();
	ModLoaderLogger& getLogger();
	void AddNewImage(bool isUseFilename, const char* theModId, const char* theImageIdOrFilename, Sexy::Image** theReturnNewImage);
	std::vector<NewImage>& getNewImages();
};

using ModIdFunc = const char* (*)();
using ModNameFunc = const char* (*)();
using ModDescriptionFunc = const char* (*)();
using ModVersionFunc = const char* (*)();
using ModAuthorFunc = const char* (*)();
using DependModIdsFunc = void (*)(const char*** outIds, int* outCount);
using ModInitFunc = bool (*)(IObjectRegistry* registry);

extern ModManager* gModManager;