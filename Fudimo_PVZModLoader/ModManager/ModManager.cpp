#include <Windows.h>
#include <tchar.h>
#include <string>
#include <vector>
#include <set>
#include <fstream>
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include "ModManager.h"
#include "ExtraClassManager.h"
#include "FudimoObjectRegistry.h"
#include "FudimoIModInformation.h"
#include "FudimoIExtraClass.h"
#include "../ModInterface/IProjectileEvent.h"
#include "ModLoaderLogger.h"
#pragma comment(lib, "User32.lib")

ModManager* gModManager = nullptr;

// 遍历指定目录，将子目录路径存入 vector（不递归）
bool ListDirectories(const std::string& path, std::vector<std::string>& directories) {
	std::string searchPath = path + "\\*";
	WIN32_FIND_DATAA findData;
	HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);
	if (hFind == INVALID_HANDLE_VALUE) {
		return false; // 无法打开目录
	}

	do {
		// 跳过当前目录和父目录
		if (strcmp(findData.cFileName, ".") == 0 || strcmp(findData.cFileName, "..") == 0)
			continue;

		// 检查是否为目录
		if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
			directories.push_back(path + "\\" + findData.cFileName);
		}
	} while (FindNextFileA(hFind, &findData) != 0);

	FindClose(hFind);
	return true;
}

std::string GetModFileNameFromFolder(const std::string& modPath) {
	std::string modName = modPath.substr(modPath.find_last_of("\\") + 1);
	//modName = modName.substr(0, modName.find_last_of("."));
	return modName;
}
//
//std::string GetModNameFromDll(const std::string& modPath) {
//    std::string modName = modPath.substr(modPath.find_last_of("\\") + 1);
//    modName = modName.substr(0, modName.find_last_of("."));
//    return modName;
//}
#pragma push_macro("ERROR")
#undef ERROR

ModManager::ModManager()
	: mLogger(ModLoaderLogger::GetInstance()), 
	mCurrentInitMod(nullptr),
	mIModInformation(new FudimoIModInformation()),
	mObjectRegistry(new FudimoObjectRegistry()),
	mIExtraClass(new FudimoIExtraClass()),
	mProjectileExtraClassAllSize(0),
	mIsInitializing(false),
	mInitialized(false)
{
	mMainThreadId = GetCurrentThreadId();
	// 配置日志器
	mLogger.SetLevel(LogLevel::DEBUG);
	mLogger.EnableConsoleOutput(true);
	mLogger.EnableFileOutput(true);
	mLogger.SetOutputFile("Fudimo_PVZModLoader_latest.log");
}

ModManager::~ModManager()
{
	delete mObjectRegistry;
	delete mIModInformation;
	delete mIExtraClass;
}

void ModManager::ReadDisableMods(std::set<std::string>& OUT theDisableMods)
{
	std::string filename = "Fudimo_PVZModLoader_DisableMods.txt";
	std::ifstream file(filename);

	if (!file.is_open()) {
		mLogger.Log(LogLevel::ERROR, "无法获取已禁用的Mods");
		return; // 返回空
	}

	std::string line;
	while (std::getline(file, line)) {
		theDisableMods.insert(line);
	}

	file.close();
}

void ModManager::LoadMods()
{
	char currentDir[MAX_PATH];
	if (!GetCurrentDirectoryA(MAX_PATH, currentDir))
	{
		mLogger.Log(LogLevel::ERROR, "无法获取当前目录");
		MessageBoxA(NULL, "无法获取当前目录", "错误", MB_OK | MB_ICONERROR);
		exit(1);
		return;
	}
	std::set<std::string> disableMods;
	ReadDisableMods(disableMods);
	std::string modsDir = std::string(currentDir) + "\\mods\\";
	std::vector<std::string> directories;
	if (!ListDirectories(modsDir, directories))
	{
		mLogger.Log(LogLevel::ERROR, "无法打开目录");
		MessageBoxA(NULL, "无法打开目录", "错误", MB_OK | MB_ICONERROR);
		exit(1);
		return;
	}
	for (const auto& directory : directories) {
		ModInformation modInfo;
		std::string aModFileName = GetModFileNameFromFolder(directory);
		if (disableMods.find(aModFileName) != disableMods.end())
		{
			continue;
		}
		HMODULE hModule = LoadLibraryA((directory + "\\" + aModFileName + mModExtension).c_str());
		if (!hModule)
		{
			mLogger.Log(LogLevel::ERROR, "无法加载 %s%s", aModFileName.c_str(), mModExtension);
			continue;
		}
		modInfo.mDllName = aModFileName + mModExtension;
		modInfo.mDllDirectory = directory;
		modInfo.mModuleHandle = hModule;
		ModIdFunc ModId = (ModIdFunc)GetProcAddress(hModule, "ModId");
		if (!ModId)
		{
			mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 ModId函数，已跳过该Mod的加载！", aModFileName.c_str());
			continue;
		}
		ModNameFunc ModName = (ModNameFunc)GetProcAddress(hModule, "ModName");
		if (!ModName)
		{
			mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 ModName函数，已跳过该Mod的加载！", aModFileName.c_str());
			continue;
		}
		ModDescriptionFunc ModDescription = (ModDescriptionFunc)GetProcAddress(hModule, "ModDescription");
		if (!ModDescription)
		{
			mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 ModDescription函数，已跳过该Mod的加载！", aModFileName.c_str());
			continue;
		}
		ModAuthorFunc ModAuthor = (ModAuthorFunc)GetProcAddress(hModule, "ModAuthor");
		if (!ModAuthor)
		{
			mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 ModAuthor函数，已跳过该Mod的加载！", aModFileName.c_str());
			continue;
		}
		ModVersionFunc ModVersion = (ModVersionFunc)GetProcAddress(hModule, "ModVersion");
		if (!ModVersion)
		{
			mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 ModVersion函数，已跳过该Mod的加载！", aModFileName.c_str());
			continue;
		}
		DependModIdsFunc DependModIds = (DependModIdsFunc)GetProcAddress(hModule, "DependModIds");
		if (!DependModIds)
		{
			mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 DependModIds函数，已跳过该Mod的加载！", aModFileName.c_str());
			continue;
		}
		modInfo.mModId = ModId();
		modInfo.mModName = ModName();
		modInfo.mModDescription = ModDescription();
		modInfo.mModAuthor = ModAuthor();
		modInfo.mModVersion = ModVersion();
		const char** aModIds;
		int aModIdsCount;
		DependModIds(&aModIds, &aModIdsCount);
		for (int i = 0; i < aModIdsCount; i++)
		{
			modInfo.mDependModIds.push_back(aModIds[i]);
		}
		mMods.push_back(modInfo);
	}
	mIsInitializing = true;
	for (size_t i = 0; i < mMods.size(); i++)
	{
		std::set<std::string> aAlreadyModIds;
		InitModAndDependMod(mMods[i], mObjectRegistry, aAlreadyModIds);
	}
	//Mod后处理
	for (size_t i = 0; i < mMods.size(); i++)
	{
		ModAfterProcessing(mMods[i]);
	}
	mIsInitializing = false;
	mInitialized = true;
	mCurrentInitMod = nullptr;
}



void ModManager::InitModAndDependMod(ModInformation& modInfo, IObjectRegistry* registry,
	std::set<std::string>& alreadyModIds)
{
	// 1. 防重复初始化
	if (mHasInitModIds.find(modInfo.mModId) != mHasInitModIds.end()) {
		return;
	}

	// 2. 循环检测
	if (alreadyModIds.find(modInfo.mModId) != alreadyModIds.end()) {
		mLogger.Log(LogLevel::ERROR, "找到循环引用的Mod：%s", modInfo.mModId.c_str());
		MessageBoxA(NULL, "找到循环引用的Mod，若需得知是哪个Mod请查阅日志", "错误", MB_OK | MB_ICONERROR);
		exit(1);
	}
	alreadyModIds.insert(modInfo.mModId);

	// 3. 递归初始化依赖
	for (size_t i = 0; i < modInfo.mDependModIds.size(); i++) {
		// 建议添加依赖存在性检查
		ModInformation* aCurrentDependMod = getModInformation(modInfo.mDependModIds[i].c_str());
		if (aCurrentDependMod == nullptr) {
			mLogger.Log(LogLevel::ERROR, "依赖Mod不存在：%s", modInfo.mDependModIds[i].c_str());
			MessageBoxA(NULL, "依赖Mod不存在，若需得知是什么Mod请查阅日志", "错误", MB_OK | MB_ICONERROR);
			exit(1);
		}
		InitModAndDependMod(*aCurrentDependMod, registry, alreadyModIds);
	}

	ModInitFunc ModInit = (ModInitFunc)GetProcAddress(modInfo.mModuleHandle, "ModInit");
	if (!ModInit)
	{
		mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 ModInit函数", modInfo.mModId.c_str());
		MessageBoxA(NULL, "存在一个Mod不存在ModInit函数，若需得知是哪个Mod请查阅日志", "错误", MB_OK | MB_ICONERROR);
		exit(1);
		return;
	}

	// 4.初始化当前Mod的信息
	InitModStartTypes(modInfo);

	// 5. 初始化自身
	mCurrentInitMod = &modInfo;
	bool isSuccess = ModInit(registry);
	if (!isSuccess) {
		mLogger.Log(LogLevel::ERROR, "Mod %s 初始化失败！", modInfo.mModId.c_str());
		MessageBoxA(NULL, "存在一个Mod初始化失败，若需得知是哪个Mod请查阅日志", "错误", MB_OK | MB_ICONERROR);
		exit(1);
	}

	mHasInitModIds.insert(modInfo.mModId);
	alreadyModIds.erase(modInfo.mModId);   //保持严格栈语义
}

void ModManager::InitModStartTypes(ModInformation& modInfo)
{
	modInfo.mNewProjectileStartType = mNewProjectiles.size() + NUM_PROJECTILES;
	mModProjectileExtraClassOffsets[modInfo.mModId] = mProjectileExtraClassAllSize;
	//modInfo.mNewImageStartIndex = mNewImages.size();
	modInfo.mNewReanimationStartType = mNewReanimations.size() + NUM_REANIMS;
	mModReanimationExtraClassOffsets[modInfo.mModId] = mReanimationExtraClassAllSize;

	modInfo.mNewPlantStartType = mNewPlants.size() + SEED_ZOMBIE_IMP + 1;
	mModPlantExtraClassOffsets[modInfo.mModId] = mPlantExtraClassAllSize;

	modInfo.mNewSpecialSeedCardStartType = mNewSpecialSeedCards.size();
}

void ModManager::ModAfterProcessing(ModInformation& modInfo)
{
	modInfo.mNewSpecialSeedCardStartType += mNewPlants.size() + SEED_ZOMBIE_IMP + 1;
	for (size_t i = 0; i < modInfo.mReturnNewSpecialSeedCardTypes.size(); i++)
	{
		*modInfo.mReturnNewSpecialSeedCardTypes[i] = modInfo.mNewSpecialSeedCardStartType;
	}
}

#pragma pop_macro("ERROR")

std::vector<ModInformation>& ModManager::getMods()
{
	// TODO: 在此处插入 return 语句
	return mMods;
}

ModInformation* ModManager::getModInformation(const char* modId)
{
	for (size_t i = 0; i < mMods.size(); i++)
	{
		if (mMods[i].mModId == modId)
		{
			return &mMods[i];
		}
	}
	return nullptr;
}

FudimoIModInformation* ModManager::getIModInformation()
{
	return mIModInformation;
}

INewProjectile* ModManager::getNewProjectile(int theId)
{
	return mNewProjectiles[theId];
}

std::vector<INewProjectile*>& ModManager::getINewProjectiles()
{
	// TODO: 在此处插入 return 语句
	return mNewProjectiles;
}

std::vector<IProjectileEvent*>& ModManager::getIProjectileEvents()
{
	// TODO: 在此处插入 return 语句
	return mProjectileEvents;
}

std::vector<IProjectileSave*>& ModManager::getProjectileSaves(const char* modId)
{
	// TODO: 在此处插入 return 语句
	return mProjectileSaves[modId];
}

ModInformation* ModManager::getCurrentMod(LPVOID theReturnAddress)
{
	if (mCurrentInitMod != nullptr)
	{
		return mCurrentInitMod;
	}
	else
	{
		HMODULE hModule = NULL;
		if (GetModuleHandleEx(
			GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
			(LPCTSTR)theReturnAddress,
			&hModule))
		{
			for (size_t i = 0; i < gModManager->mMods.size(); i++)
			{
				if (gModManager->getMods()[i].mModuleHandle == hModule)
				{
					return &gModManager->getMods()[i];
				}
			}
		}
		else
		{
			return nullptr;
		}
	}
}

std::map<std::string, size_t>& ModManager::getModProjectileExtraClassSizes()
{
	// TODO: 在此处插入 return 语句
	return gModManager->mModProjectileExtraClassSizes;
}

std::map<std::string, size_t>& ModManager::getModProjectileExtraClassOffsets()
{
	// TODO: 在此处插入 return 语句
	return gModManager->mModProjectileExtraClassOffsets;
}
//
//size_t ModManager::getModProjectileExtraClassSize(const char* modId)
//{
//	return gModManager->getModProjectileExtraClassSizes()[modId];
//}
//
//size_t ModManager::getModProjectileExtraClassOffset(const char* modId)
//{
//	return gModManager->getModProjectileExtraClassOffsets()[modId];
//}

void ModManager::AddProjectileExtraClassAllSize(size_t theSize)
{
	mProjectileExtraClassAllSize += theSize;
}

size_t ModManager::getProjectileExtraClassAllSize()
{
	return mProjectileExtraClassAllSize;
}

FudimoIExtraClass* ModManager::getIExtraClass()
{
	return mIExtraClass;
}

bool ModManager::IsInitializing()
{
	return mIsInitializing;
}

bool ModManager::Initialized()
{
	return mInitialized;
}

bool ModManager::IsMainThread()
{
	return GetCurrentThreadId() == mMainThreadId;
}

ModLoaderLogger& ModManager::getLogger()
{
	// TODO: 在此处插入 return 语句
	return mLogger;
}

void ModManager::AddNewImage(bool isUseFilename,const char* theModId, const char* theImageIdOrFilename, Sexy::Image** theReturnNewImage)
{
	mNewImages.push_back(NewImage(isUseFilename, theModId, theImageIdOrFilename, theReturnNewImage));
}

std::vector<NewImage>& ModManager::getNewImages()
{
	// TODO: 在此处插入 return 语句
	return mNewImages;
}

INewReanimation* ModManager::getNewReanimation(int theId)
{
	return mNewReanimations[theId];
}

std::vector<INewReanimation*>& ModManager::getINewReanimations()
{
	// TODO: 在此处插入 return 语句
	return mNewReanimations;
}

std::vector<IReanimationEvent*>& ModManager::getIReanimationEvents()
{
	// TODO: 在此处插入 return 语句
	return mReanimationEvents;
}

std::vector<IReanimationSave*>& ModManager::getReanimationSaves(const char* modId)
{
	// TODO: 在此处插入 return 语句
	return mReanimationSaves[modId];
}

std::map<std::string, size_t>& ModManager::getModReanimationExtraClassSizes()
{
	// TODO: 在此处插入 return 语句
    return gModManager->mModReanimationExtraClassSizes;
}

std::map<std::string, size_t>& ModManager::getModReanimationExtraClassOffsets()
{
	// TODO: 在此处插入 return 语句
    return gModManager->mModReanimationExtraClassOffsets;
}

void ModManager::AddReanimationExtraClassAllSize(size_t theSize)
{
	mReanimationExtraClassAllSize += theSize;
}

size_t ModManager::getReanimationExtraClassAllSize()
{
    return mReanimationExtraClassAllSize;
}

INewPlant* ModManager::getNewPlant(int theId)
{
	return mNewPlants[theId];
}

std::vector<INewPlant*>& ModManager::getINewPlants()
{
	// TODO: 在此处插入 return 语句
	return mNewPlants;
}

std::vector<IPlantEvent*>& ModManager::getIPlantEvents()
{
	// TODO: 在此处插入 return 语句
	return mPlantEvents;
}

std::vector<IPlantSave*>& ModManager::getPlantSaves(const char* modId)
{
	// TODO: 在此处插入 return 语句
	return mPlantSaves[modId];
}

std::map<std::string, size_t>& ModManager::getModPlantExtraClassSizes()
{
	// TODO: 在此处插入 return 语句
	return gModManager->mModPlantExtraClassSizes;
}

std::map<std::string, size_t>& ModManager::getModPlantExtraClassOffsets()
{
	// TODO: 在此处插入 return 语句
	return gModManager->mModPlantExtraClassOffsets;
}

void ModManager::AddPlantExtraClassAllSize(size_t theSize)
{
	mPlantExtraClassAllSize += theSize;
}

size_t ModManager::getPlantExtraClassAllSize()
{
	return mPlantExtraClassAllSize;
}

INewSpecialSeedCard* ModManager::getNewSpecialSeedCard(int theId)
{
	return mNewSpecialSeedCards[theId];
}

std::vector<INewSpecialSeedCard*>& ModManager::getINewSpecialSeedCards()
{
	// TODO: 在此处插入 return 语句
	return mNewSpecialSeedCards;
}
