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
class ModLoaderLogger;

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
	ModInformation* mCurrentInitMod;
	std::map<std::string, size_t> mModProjectileExtraClassSizes;
	std::map<std::string, size_t> mModProjectileExtraClassOffsets;
	size_t mProjectileExtraClassAllSize;
	bool mIsInitializing;
	DWORD mMainThreadId;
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
};

using ModIdFunc = const char* (*)();
using ModNameFunc = const char* (*)();
using ModDescriptionFunc = const char* (*)();
using ModVersionFunc = const char* (*)();
using ModAuthorFunc = const char* (*)();
using DependModIdsFunc = void (*)(const char*** outIds, int* outCount);
using ModInitFunc = bool (*)(IObjectRegistry* registry);

extern ModManager* gModManager;