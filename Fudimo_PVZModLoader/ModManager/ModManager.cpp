#include "ModResourcePacks.h"
#include <Windows.h>
#include <tchar.h>
#include <string>
#include <vector>
#include <set>
#include <memory>
#include <type_traits>
#include "ModLoadChecks.h"
#include "ModDependencies.h"
#include "ModTypeManager.h"
#include "ModDataManager.h"
#include "ModConfigManager.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include "ModManager.h"
#include "ExtraClassManager.h"
#include "FudimoObjectRegistry.h"
#include "NewCursorManager.h"
#include "FudimoIModInformation.h"
#include "FudimoIExtraClass.h"
#include "FudimoIModResource.h"
#include "../ModInterface/IProjectileEvent.h"
#include "ModLoaderLogger.h"
#pragma comment(lib, "User32.lib")

ModManager* gModManager = nullptr;

// 先按完整目录名匹配禁用清单，再转为游戏使用的路径。
// 不能对 ANSI 路径用 find_last_of('\\')，双字节汉字的第二个字节也可能是 0x5C。
static bool ListModFolders(const DisabledFolders& theDisabled, std::vector<std::string>& theFolders)
{
	WIN32_FIND_DATAW aFile;
	HANDLE aFind = FindFirstFileW(L"mods\\*", &aFile);
	if (aFind == INVALID_HANDLE_VALUE) return false;

	do
	{
		if (!(aFile.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
			!wcscmp(aFile.cFileName, L".") || !wcscmp(aFile.cFileName, L"..") ||
			theDisabled.count(aFile.cFileName)) continue;
		std::string aFolder;
		if (!ModPathToAnsi(aFile.cFileName, aFolder))
		{
			FindClose(aFind);
			return false;
		}
		theFolders.push_back(std::move(aFolder));
	} while (FindNextFileW(aFind, &aFile));

	bool aComplete = GetLastError() == ERROR_NO_MORE_FILES;
	FindClose(aFind);
	return aComplete;
}

#pragma push_macro("ERROR")
#undef ERROR

ModManager::ModManager()
	: mLogger(ModLoaderLogger::GetInstance()), 
	mCurrentInitMod(nullptr),
	mIModInformation(new FudimoIModInformation()),
	mObjectRegistry(new FudimoObjectRegistry()),
	mIExtraClass(new FudimoIExtraClass()),
	mIModResource(new FudimoIModResource()),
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
	delete mIModResource;
}

// 清单只覆盖显式写出的图片字段。没有对应字段时再询问已启用的 DLL。
static bool ReadModManifest(ModInformation& theMod)
{
	std::vector<ModIni::Entry> aLines;
	if (ModIni::Read(theMod.mDllDirectory + "\\FudimoMod.ini", aLines, 65536, true) == ModIni::Result::Invalid)
		return false;

	auto aRead = [&](const char* theField) -> std::string
	{
		for (const auto& aLine : aLines)
			if (!_stricmp(aLine.mKey.c_str(), theField)) return aLine.mValue;
		using Getter = const char* (*)();
		auto aGet = (Getter)GetProcAddress(theMod.mModuleHandle, theField);
		auto aValue = aGet ? aGet() : nullptr;
		return aValue ? aValue : "";
	};
	theMod.mModIcon = aRead("ModIcon");
	theMod.mModCover = aRead("ModCover");
	// A sidecar may add ordering constraints to a published DLL. It cannot
	// remove dependencies exported by that DLL, including its minimum API.
	int count = 0, expected = -1;
	std::set<std::string> fields;
	std::set<std::string> dependencies(theMod.mDependModIds.begin(), theMod.mDependModIds.end());
	for (const auto& line : aLines)
	{
		auto key = line.mKey;
		for (char& c : key) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
		if (key != "dependmodid" && !fields.insert(key).second) return false;
		if (key == "datapriority" || key == "resourcepriority")
		{
			auto& priority = key == "datapriority" ? theMod.mDataPriority : theMod.mResourcePriority;
			if (!ModIni::ParseInt(line.mValue, priority)) return false;
		}
		else if (key == "dependmodcount")
		{
			if (!ModIni::ParseInt(line.mValue, expected) || expected < 0 || expected > 4096) return false;
		}
		else if (key == "dependmodid")
		{
			if (++count > 4096 || line.mValue.empty() || line.mValue.find_first_of("\r\n") != std::string::npos)
				return false;
			if (!dependencies.insert(line.mValue).second) continue;
			if (theMod.mDependModIds.size() >= 4096) return false;
			theMod.mDependModIds.push_back(line.mValue);
		}
	}
	return expected < 0 || count == expected;
}

void ModManager::LoadMods()
{
	wchar_t aPath[MAX_PATH];
	std::string currentDir;
	DWORD length = GetCurrentDirectoryW(MAX_PATH, aPath);
	if (!length || length >= MAX_PATH || !ModPathToAnsi(aPath, currentDir))
	{
		mLogger.Log(LogLevel::ERROR, "无法获取当前目录，或路径不能用系统代码页表示");
		MessageBoxA(NULL, "无法读取游戏目录，请检查路径长度和系统语言。", "错误", MB_OK | MB_ICONERROR);
		exit(1);
	}
	DisabledFolders disableMods;
	if (!ReadDisabledFolders(L"Fudimo_PVZModLoader_DisableMods.txt", disableMods))
	{
		mLogger.Log(LogLevel::ERROR, "禁用清单读取失败，已停止启动");
		MessageBoxA(NULL, "无法完整读取 Fudimo_PVZModLoader_DisableMods.txt。\n"
			"请检查文件占用、权限、编码和大小（最多 16 MiB），然后重新启动游戏。", "错误", MB_OK | MB_ICONERROR);
		exit(1);
	}
	std::string modsDir = currentDir + "\\mods";
	std::vector<std::string> directories;
	if (!ListModFolders(disableMods, directories))
	{
		mLogger.Log(LogLevel::ERROR, "无法完整枚举 mods 目录或目录名不能用系统代码页表示");
		MessageBoxA(NULL, "请检查 mods 目录及已启用的 Mod 文件夹名是否可用。", "错误", MB_OK | MB_ICONERROR);
		exit(1);
	}
	for (const auto& aModFileName : directories)
	{
		ModInformation modInfo{};
		std::string directory = modsDir + "\\" + aModFileName;
		modInfo.mDllDirectory = directory;
		modInfo.mGameDirectory = currentDir;
		// 纯数据目录即使带有同名 DLL 或清单已损坏，也不走 DLL 分支。
		auto aPack = ModDataManager::ReadManifest(modInfo);
		if (aPack != ModIni::Result::Missing)
		{
			if (aPack != ModIni::Result::Ok || getModInformation(modInfo.mModId.c_str()))
			{
				mLogger.Log(LogLevel::ERROR, "%s 的数据包清单无效或 ModId 重复，已跳过", aModFileName.c_str());
				continue;
			}
			mMods.push_back(std::move(modInfo));
			continue;
		}
		HMODULE hModule = LoadLibraryA((directory + "\\" + aModFileName + mModExtension).c_str());
		if (!hModule)
		{
			mLogger.Log(LogLevel::ERROR, "无法加载 %s%s", aModFileName.c_str(), mModExtension);
			continue;
		}
		// 只有校验通过的模块才由框架持有，跳过的 DLL 要释放本次加载引用。
		std::unique_ptr<std::remove_pointer_t<HMODULE>, decltype(&FreeLibrary)> module(hModule, FreeLibrary);
		modInfo.mDllName = aModFileName + mModExtension;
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
		const char* id = ModId();
		if (!id || !*id || !strcmp(id, FUDIMO_MOD_API_ID) || getModInformation(id))
		{
			mLogger.Log(LogLevel::ERROR, "%s 的 ModId 为空、保留名或重复，已跳过", aModFileName.c_str());
			continue;
		}
		modInfo.mModId = id;
		auto text = [](const char* value) { return value ? value : ""; };
		modInfo.mModName = text(ModName());
		modInfo.mModDescription = text(ModDescription());
		modInfo.mModAuthor = text(ModAuthor());
		modInfo.mModVersion = text(ModVersion());
		const char** aModIds = nullptr;
		int aModIdsCount = 0;
		DependModIds(&aModIds, &aModIdsCount);
		if (!CopyModDependencies(aModIds, aModIdsCount, modInfo.mDependModIds) || !ReadModManifest(modInfo))
		{
			mLogger.Log(LogLevel::ERROR, "%s 的清单或依赖列表无效，已跳过", aModFileName.c_str());
			continue;
		}
		mMods.push_back(std::move(modInfo));
		module.release();
	}
	std::string aDependencyError;
	if (!ModDependencies::Resolve(mMods, mInitOrder, aDependencyError))
	{
		mLogger.Log(LogLevel::ERROR, "%s", aDependencyError.c_str());
		MessageBoxA(nullptr, aDependencyError.c_str(), "Mod 依赖检查失败", MB_OK | MB_ICONERROR);
		exit(1);
	}
	ModResourcePacks::Mount(mInitOrder);
	ModTypeManager::BeginRegistration();
	mIsInitializing = true;
	for (auto aMod : mInitOrder) InitMod(*aMod, mObjectRegistry);
	//Mod后处理
	for (size_t i = 0; i < mMods.size(); i++)
	{
		ModAfterProcessing(mMods[i]);
	}
	mIsInitializing = false;
	mInitialized = true;
	mCurrentInitMod = nullptr;

	// 特殊卡的起始编号也已回填，跨 Mod 引用从这里起不再依赖目录枚举顺序。
	ModTypeManager::FinishRegistration();
	ModConfigManager::Init();
	ModDataManager::Load(mInitOrder);
	if (!ModEventManager::FreezeRegistry() || !ModTypeManager::ResolveBindings())
	{
		mLogger.Log(LogLevel::ERROR, "Registration failed. Check registry contracts and required type references.");
		MessageBoxA(nullptr, "Mod 注册表或类型引用无效，请查看加载器日志。", "Fudimo", MB_OK | MB_ICONERROR);
		exit(1);
	}
	ModEventManager::AfterRegistration(mIModInformation);
}

void ModManager::InitMod(ModInformation& modInfo, IObjectRegistry* registry)
{
	InitModStartTypes(modInfo);
	ModInitFunc ModInit = modInfo.mDataOnly ? nullptr : (ModInitFunc)GetProcAddress(modInfo.mModuleHandle, "ModInit");
	if (!modInfo.mDataOnly && !ModInit)
	{
		mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 ModInit函数", modInfo.mModId.c_str());
		MessageBoxA(NULL, "存在一个Mod不存在ModInit函数，若需得知是哪个Mod请查阅日志", "错误", MB_OK | MB_ICONERROR);
		exit(1);
		return;
	}

	mCurrentInitMod = &modInfo;
	bool isSuccess = modInfo.mDataOnly || ModInit(registry);
	if (isSuccess) isSuccess = ModEventManager::RegisterDeferred(&modInfo, registry);
	if (isSuccess) ModDataManager::ReadObjects(modInfo).Register(registry);
	mCurrentInitMod = nullptr;
	if (!isSuccess) {
		mLogger.Log(LogLevel::ERROR, "Mod %s 初始化失败！", modInfo.mModId.c_str());
		MessageBoxA(NULL, "存在一个Mod初始化失败，若需得知是哪个Mod请查阅日志", "错误", MB_OK | MB_ICONERROR);
		exit(1);
	}

	modInfo.mNewZombieCount = (int)mNewZombies.size() + NUM_ZOMBIE_TYPES - modInfo.mNewZombieStartType;
	modInfo.mNewLawnMowerCount = (int)mNewLawnMowers.size() + NUM_MOWER_TYPES - modInfo.mNewLawnMowerStartType;
	modInfo.mNewCoinCount = (int)mNewCoins.size() + (COIN_PRESENT_SURVIVAL_MODE + 1) - modInfo.mNewCoinStartType;
	modInfo.mNewBackgroundCount = (int)mNewBackgrounds.size() + NUM_BACKGROUND_TYPES - modInfo.mNewBackgroundStartType;
	modInfo.mNewGridItemCount = (int)mNewGridItems.size() + (GRIDITEM_IZOMBIE_BRAIN + 1) - modInfo.mNewGridItemStartType;
	modInfo.mNewSpecialSeedCardCount = (int)mNewSpecialSeedCards.size() - modInfo.mNewSpecialSeedCardStartType;
	modInfo.mNewPlantCount = (int)mNewPlants.size() + (SEED_ZOMBIE_IMP + 1) - modInfo.mNewPlantStartType;
	modInfo.mNewReanimationCount = (int)mNewReanimations.size() + NUM_REANIMS - modInfo.mNewReanimationStartType;
	modInfo.mNewProjectileCount = (int)mNewProjectiles.size() + NUM_PROJECTILES - modInfo.mNewProjectileStartType;
}

void ModManager::InitModStartTypes(ModInformation& modInfo)
{
	modInfo.mNewProjectileStartType = mNewProjectiles.size() + NUM_PROJECTILES;
	//modInfo.mNewImageStartIndex = mNewImages.size();
	modInfo.mNewReanimationStartType = mNewReanimations.size() + NUM_REANIMS;

	modInfo.mNewPlantStartType = mNewPlants.size() + SEED_ZOMBIE_IMP + 1;

	modInfo.mNewZombieStartType = mNewZombies.size() + NUM_ZOMBIE_TYPES;
	modInfo.mNewLawnMowerStartType = mNewLawnMowers.size() + NUM_MOWER_TYPES;
	modInfo.mNewCoinStartType = mNewCoins.size() + (COIN_PRESENT_SURVIVAL_MODE + 1);
	modInfo.mNewBackgroundStartType = (int)mNewBackgrounds.size() + NUM_BACKGROUND_TYPES;
	modInfo.mNewCursorStartType = (int)NewCursorManager::GetRegistrations().size() + NUM_CURSOR_TYPES;
	modInfo.mNewGridItemStartType = mNewGridItems.size() + (GRIDITEM_IZOMBIE_BRAIN + 1);
	modInfo.mNewSpecialSeedCardStartType = mNewSpecialSeedCards.size();
}

void ModManager::ModAfterProcessing(ModInformation& modInfo)
{
	modInfo.mNewSpecialSeedCardStartType += mNewPlants.size() + SEED_ZOMBIE_IMP + 1;
	for (size_t i = 0; i < modInfo.mReturnNewSpecialSeedCardTypes.size(); i++)
	{
		*modInfo.mReturnNewSpecialSeedCardTypes[i] = modInfo.mNewSpecialSeedCardStartType;
	}
	modInfo.mReturnNewSpecialSeedCardTypes.clear();
}

#pragma pop_macro("ERROR")

std::vector<ModInformation>& ModManager::getMods()
{
	return mMods;
}

ModInformation* ModManager::getModInformation(const char* modId)
{
	if (modId == nullptr)
	{
		return nullptr;
	}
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
	return (size_t)theId < mNewProjectiles.size() ? mNewProjectiles[theId] : nullptr;
}

std::vector<INewProjectile*>& ModManager::getINewProjectiles()
{
	return mNewProjectiles;
}

std::vector<IProjectileEvent*>& ModManager::getIProjectileEvents()
{
	return mProjectileEvents;
}

std::map<std::string, std::vector<IProjectileSave*>>& ModManager::getProjectileSaves()
{
	return mProjectileSaves;
}

ModInformation* ModManager::getCurrentMod(LPVOID theReturnAddress)
{
	// A 在 ModInit 中调用 B 的接口时，B 内部使用的短名和资源仍属于 B。
	// 注册入口传 nullptr，仍按当前正在初始化的 Mod 登记。
	if (auto caller = getModByAddress(theReturnAddress)) return caller;
	return IsMainThread() ? mCurrentInitMod : nullptr;
}

ExtraClassManager& ModManager::getProjectileExtraClass()
{
	return mProjectileExtraClass;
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
	return mLogger;
}

void ModManager::AddNewImage(bool isUseFilename,const char* theModId, const char* theImageIdOrFilename, Sexy::Image** theReturnNewImage)
{
	mNewImages.push_back(NewImage(isUseFilename, theModId, theImageIdOrFilename, theReturnNewImage));
}

std::vector<NewImage>& ModManager::getNewImages()
{
	return mNewImages;
}

INewReanimation* ModManager::getNewReanimation(int theId)
{
	return (size_t)theId < mNewReanimations.size() ? mNewReanimations[theId] : nullptr;
}

std::vector<INewReanimation*>& ModManager::getINewReanimations()
{
	return mNewReanimations;
}

std::vector<IReanimationEvent*>& ModManager::getIReanimationEvents()
{
	return mReanimationEvents;
}

std::map<std::string, std::vector<IReanimationSave*>>& ModManager::getReanimationSaves()
{
	return mReanimationSaves;
}

ExtraClassManager& ModManager::getReanimationExtraClass()
{
	return mReanimationExtraClass;
}

INewPlant* ModManager::getNewPlant(int theId)
{
	return (size_t)theId < mNewPlants.size() ? mNewPlants[theId] : nullptr;
}

std::vector<INewPlant*>& ModManager::getINewPlants()
{
	return mNewPlants;
}

std::vector<IPlantEvent*>& ModManager::getIPlantEvents()
{
	return mPlantEvents;
}

std::map<std::string, std::vector<IPlantSave*>>& ModManager::getPlantSaves()
{
	return mPlantSaves;
}

ExtraClassManager& ModManager::getPlantExtraClass()
{
	return mPlantExtraClass;
}

INewSpecialSeedCard* ModManager::getNewSpecialSeedCard(int theId)
{
	return (size_t)theId < mNewSpecialSeedCards.size() ? mNewSpecialSeedCards[theId] : nullptr;
}

std::vector<INewSpecialSeedCard*>& ModManager::getINewSpecialSeedCards()
{
	return mNewSpecialSeedCards;
}

FudimoIModResource* ModManager::getIModResource()
{
	return mIModResource;
}

std::vector<INewBackground*>& ModManager::getINewBackgrounds()
{
	return mNewBackgrounds;
}

INewGridItem* ModManager::getNewGridItem(int theId)
{
	return (size_t)theId < mNewGridItems.size() ? mNewGridItems[theId] : nullptr;
}

std::vector<INewGridItem*>& ModManager::getINewGridItems()
{
	return mNewGridItems;
}

std::vector<IGridItemEvent*>& ModManager::getIGridItemEvents()
{
	return mGridItemEvents;
}

std::map<std::string, std::vector<IGridItemSave*>>& ModManager::getGridItemSaves()
{
	return mGridItemSaves;
}

ExtraClassManager& ModManager::getGridItemExtraClass()
{
	return mGridItemExtraClass;
}

INewLawnMower* ModManager::getNewLawnMower(int theId)
{
	return (size_t)theId < mNewLawnMowers.size() ? mNewLawnMowers[theId] : nullptr;
}

std::vector<INewLawnMower*>& ModManager::getINewLawnMowers()
{
	return mNewLawnMowers;
}

std::vector<ILawnMowerEvent*>& ModManager::getILawnMowerEvents()
{
	return mLawnMowerEvents;
}

std::map<std::string, std::vector<ILawnMowerSave*>>& ModManager::getLawnMowerSaves()
{
	return mLawnMowerSaves;
}

ExtraClassManager& ModManager::getLawnMowerExtraClass()
{
	return mLawnMowerExtraClass;
}

INewCoin* ModManager::getNewCoin(int theId)
{
	return (size_t)theId < mNewCoins.size() ? mNewCoins[theId] : nullptr;
}

std::vector<INewCoin*>& ModManager::getINewCoins()
{
	return mNewCoins;
}

std::vector<ICoinEvent*>& ModManager::getICoinEvents()
{
	return mCoinEvents;
}

std::map<std::string, std::vector<ICoinSave*>>& ModManager::getCoinSaves()
{
	return mCoinSaves;
}

ExtraClassManager& ModManager::getCoinExtraClass()
{
	return mCoinExtraClass;
}

INewZombie* ModManager::getNewZombie(int theId)
{
	return (size_t)theId < mNewZombies.size() ? mNewZombies[theId] : nullptr;
}

std::vector<INewZombie*>& ModManager::getINewZombies()
{
	return mNewZombies;
}

std::vector<IZombieEvent*>& ModManager::getIZombieEvents()
{
	return mZombieEvents;
}

std::map<std::string, std::vector<IZombieSave*>>& ModManager::getZombieSaves()
{
	return mZombieSaves;
}

ExtraClassManager& ModManager::getZombieExtraClass()
{
	return mZombieExtraClass;
}
