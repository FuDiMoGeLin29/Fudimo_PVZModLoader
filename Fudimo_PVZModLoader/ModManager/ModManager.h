#pragma once
#include "ModInformation.h"
#include "ModLoaderLogger.h"
#include <map>
#include <set>
#include <vector>
#include "../ModInterface/IObjectRegistry.h"
#include "../ModInterface/IModInformation.h"

class FudimoObjectRegistry : public IObjectRegistry
{
public:
    /// <summary>
    /// 开始Hook(Hook Asm版本)
    /// </summary>
    /// <param name="hookAddress">要Hook的地址</param>
    /// <param name="callBack">Hook回调函数</param>
    /// <param name="originalCodeLocation">被Hook的原代码位置</param>
    /// <param name="jmpBackAddress">Hook回跳地址</param>
    /// <returns>Hook结果</returns>
    virtual IHookError RegistryHookBegin(LPVOID hookAddress, IHookCallBack callBack, IOriginalCodeLocation originalCodeLocation = IOriginalCodeLocation::OriginalCodeLocation_Behind, LPCVOID jmpBackAddress = (LPCVOID)-1) override;
    /// <summary>
    /// 停止Hook(Asm版本)
    /// </summary>
    /// <param name="hookAddress">被Hook的地址</param>
    /// <returns>是否成功</returns>
    virtual bool RegistryHookStop(LPVOID hookAddress) override;
    /// <summary>
    /// 开始Hook(Hook函数版本)
    /// </summary>
    /// <param name="newFunc">新函数</param>
    /// <param name="oldFunc">[in,out]存储要Hook的旧函数，并返回调用后不会产生递归的函数指针</param>
    /// <returns>Hook结果</returns>
    IHookError RegistryHookFunctionBegin(LPVOID newFunc, LPVOID* oldFunc) override;
    /// <summary>
    /// 停止Hook(Hook函数版本)
    /// </summary>
    /// <param name="oldFunc">[in,out]存储调用后不会产生递归的被Hook的函数指针，并返回原函数指针</param>
    /// <returns>是否成功</returns>
    bool RegistryHookFunctionStop(LPVOID* oldFunc) override;
	IModInformation* getIModInformation() override;
	void RegisterProjectile(INewProjectile* theProjectile) override;
	int getNewProjectileStartId() override;
	int getNewProjectileStartId(const char* modId) override;
};

class FudimoIModInformation : public IModInformation
{
public:
    int getModCount() override;
	const char* getModId(int index) override;
	const char* getModName(int index) override;
	const char* getModName(const char* modId) override;
	const char* getModDescription(int index) override;
	const char* getModDescription(const char* modId) override;
	const char* getModAuthor(int index) override;
	const char* getModAuthor(const char* modId) override;
	const char* getModVersion(int index) override;
	const char* getModVersion(const char* modId) override;
	HMODULE getModuleHandle(int index) override;
	HMODULE getModuleHandle(const char* modId) override;
	const char* getModDllName(int index) override;
	const char* getModDllName(const char* modId) override;
};

class ModManager
{
private:
    constexpr static const char* ModExtension = ".dll";
    ModLoaderLogger& mLogger = ModLoaderLogger::GetInstance();
    std::vector<ModInformation> mMods;
    std::set<std::string> mHasInitModIds;
    FudimoObjectRegistry* mObjectRegistry;
    FudimoIModInformation* mIModInformation;
	std::vector<INewProjectile*> mNewProjectiles;
	ModInformation* mCurrentInitMod;
public:
    ModManager();
    ~ModManager();
    void LoadMods();
    void InitModAndDependMod(ModInformation& modInfo, IObjectRegistry* registry, std::set<std::string>& alreadyModIds);
    std::vector<ModInformation>& getMods();
    ModInformation getModInformation(const char* modId);
	FudimoIModInformation* getIModInformation();
	INewProjectile* getNewProjectile(int theId);
	std::vector<INewProjectile*>& getINewProjectiles();
	ModInformation* getCurrentInitMod();
};

using ModIdFunc = const char* (*)();
using ModNameFunc = const char* (*)();
using ModDescriptionFunc = const char* (*)();
using ModVersionFunc = const char* (*)();
using ModAuthorFunc = const char* (*)();
using DependModIdsFunc = void (*)(const char*** outIds, int* outCount);
using ModInitFunc = bool (*)(IObjectRegistry* registry);

extern ModManager* gModManager;