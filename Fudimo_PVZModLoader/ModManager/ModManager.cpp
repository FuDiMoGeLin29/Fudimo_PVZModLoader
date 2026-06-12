#include "ModManager.h"
#include <Windows.h>
#include <tchar.h>
#include <string>
#include <vector>
#include <set>
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"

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
{
	mIModInformation = new FudimoIModInformation();
	mObjectRegistry = new FudimoObjectRegistry();
	// 配置日志器
	mLogger.SetLevel(LogLevel::DEBUG);
	mLogger.EnableConsoleOutput(true);
	mLogger.EnableFileOutput(true);
	mLogger.SetOutputFile("latest.log");
}

ModManager::~ModManager()
{
	delete mObjectRegistry;
	delete mIModInformation;
}

void ModManager::LoadMods()
{
	char currentDir[MAX_PATH];
	if (!GetCurrentDirectoryA(MAX_PATH, currentDir))
	{
		mLogger.Log(LogLevel::ERROR, "无法获取当前目录");
		MessageBoxA(NULL, "无法获取当前目录", "错误", MB_OK);
		exit(1);
		return;
	}
	std::string modsDir = std::string(currentDir) + "\\mods\\";
	std::vector<std::string> directories;
	if (!ListDirectories(modsDir, directories))
	{
		mLogger.Log(LogLevel::ERROR, "无法打开目录");
		MessageBoxA(NULL, "无法打开目录", "错误", MB_OK);
		exit(1);
		return;
	}
	for (const auto& directory : directories) {
		ModInformation modInfo;
		std::string aModFileName = GetModFileNameFromFolder(directory);
		HMODULE hModule = LoadLibraryA((directory + "\\" + aModFileName + ModExtension).c_str());
		if (!hModule)
		{
			mLogger.Log(LogLevel::ERROR, "无法加载 %s%s", aModFileName.c_str(), ModExtension);
			continue;
		}
		modInfo.mDllName = aModFileName + ModExtension;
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
	for (size_t i = 0; i < mMods.size(); i++)
	{
		std::set<std::string> aAlreadyModIds;
		InitModAndDependMod(mMods[i], mObjectRegistry, aAlreadyModIds);
	}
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
		exit(1);
	}
	alreadyModIds.insert(modInfo.mModId);

	// 3. 递归初始化依赖
	for (size_t i = 0; i < modInfo.mDependModIds.size(); i++) {
		// 建议添加依赖存在性检查
		ModInformation aCurrentDependMod = getModInformation(modInfo.mDependModIds[i].c_str());
		if (aCurrentDependMod.mModuleHandle == nullptr) {
			mLogger.Log(LogLevel::ERROR, "依赖Mod不存在：%s", modInfo.mDependModIds[i].c_str());
			exit(1);
		}
		InitModAndDependMod(aCurrentDependMod, registry, alreadyModIds);
	}

	ModInitFunc ModInit = (ModInitFunc)GetProcAddress(modInfo.mModuleHandle, "ModInit");
	if (!ModInit)
	{
		mLogger.Log(LogLevel::ERROR, "无法获取 %s 的 ModInit函数", modInfo.mModId.c_str());
		exit(1);
		return;
	}

	// 4. 初始化自身
	modInfo.mNewProjectileStartId = mNewProjectiles.size() + NUM_PROJECTILES;
	mCurrentInitMod = &modInfo;
	bool isSuccess = ModInit(registry);
	if (!isSuccess) {
		mLogger.Log(LogLevel::ERROR, "Mod %s 初始化失败！", modInfo.mModId.c_str());
		exit(1);
	}

	mHasInitModIds.insert(modInfo.mModId);
	alreadyModIds.erase(modInfo.mModId);   //保持严格栈语义
}

#pragma pop_macro("ERROR")

std::vector<ModInformation>& ModManager::getMods()
{
	// TODO: 在此处插入 return 语句
	return mMods;
}

ModInformation ModManager::getModInformation(const char* modId)
{
	for (size_t i = 0; i < mMods.size(); i++)
	{
		if (mMods[i].mModId == modId)
		{
			return mMods[i];
		}
	}
	return ModInformation();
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

ModInformation* ModManager::getCurrentInitMod()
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
			(LPCTSTR)_ReturnAddress(),
			&hModule))
		{
			for (size_t i = 0; i < gModManager->mMods.size(); i++)
			{
				if (gModManager->mMods[i].mModuleHandle == hModule)
				{
					return &gModManager->mMods[i];
				}
			}
		}
		else
		{
			return nullptr;
		}
	}
}

int FudimoIModInformation::getModCount()
{
	return gModManager->getMods().size();
}

const char* FudimoIModInformation::getModId(int index)
{
	return gModManager->getMods()[index].mModId.c_str();
}

const char* FudimoIModInformation::getModName(int index)
{
	return gModManager->getMods()[index].mModName.c_str();
}

const char* FudimoIModInformation::getModName(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mModName.c_str();
		}
	}
	return nullptr;
}

const char* FudimoIModInformation::getModDescription(int index)
{
	return gModManager->getMods()[index].mModDescription.c_str();
}

const char* FudimoIModInformation::getModDescription(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mModDescription.c_str();
		}
	}
	return nullptr;
}

const char* FudimoIModInformation::getModAuthor(int index)
{
	return gModManager->getMods()[index].mModAuthor.c_str();
}

const char* FudimoIModInformation::getModAuthor(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mModAuthor.c_str();
		}
	}
	return nullptr;
}

const char* FudimoIModInformation::getModVersion(int index)
{
	return gModManager->getMods()[index].mModVersion.c_str();
}

const char* FudimoIModInformation::getModVersion(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mModVersion.c_str();
		}
	}
	return nullptr;
}

HMODULE FudimoIModInformation::getModuleHandle(int index)
{
	return gModManager->getMods()[index].mModuleHandle;
}

HMODULE FudimoIModInformation::getModuleHandle(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mModuleHandle;
		}
	}
	return nullptr;
}

const char* FudimoIModInformation::getModDllName(int index)
{
	return gModManager->getMods()[index].mDllName.c_str();
}

const char* FudimoIModInformation::getModDllName(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mDllName.c_str();
		}
	}
	return nullptr;
}

IHookError FudimoObjectRegistry::RegistryHookBegin(LPVOID hookAddress, IHookCallBack callBack, IOriginalCodeLocation originalCodeLocation, LPCVOID jmpBackAddress)
{
	return (IHookError)::HookBegin(hookAddress, (HookCallBack)callBack, (OriginalCodeLocation)originalCodeLocation, jmpBackAddress);
}

bool FudimoObjectRegistry::RegistryHookStop(LPVOID hookAddress)
{
	return ::HookStop(hookAddress);
}

IHookError FudimoObjectRegistry::RegistryHookFunctionBegin(LPVOID newFunc, LPVOID* oldFunc)
{
	return (IHookError)::HookFunctionBegin(newFunc, oldFunc);
}

bool FudimoObjectRegistry::RegistryHookFunctionStop(LPVOID* oldFunc)
{
	return ::HookFunctionStop(oldFunc);
}

IModInformation* FudimoObjectRegistry::getIModInformation()
{
	return gModManager->getIModInformation();
}

void FudimoObjectRegistry::RegisterProjectile(INewProjectile* theProjectile)
{
	gModManager->getINewProjectiles().push_back(theProjectile);
}

int FudimoObjectRegistry::getNewProjectileStartId()
{
	return gModManager->getCurrentInitMod()->mNewProjectileStartId;
}

int FudimoObjectRegistry::getNewProjectileStartId(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mNewProjectileStartId;
		}
	}
	return -1;
}