#pragma once
#include "Internal/ModInterface.h"
#include "Internal/IHookAsm.h"
#include <Windows.h>

class IModInformation;
class INewProjectile;
class IProjectileEvent;
class IExtraClass;

class IObjectRegistry : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 开始Hook(Hook Asm版本)
	/// </summary>
	/// <param name="hookAddress">要Hook的地址</param>
	/// <param name="callBack">Hook回调函数</param>
	/// <param name="originalCodeLocation">被Hook的原代码位置</param>
	/// <param name="jmpBackAddress">Hook回跳地址</param>
	/// <returns>Hook结果</returns>
	virtual IHookError RegistryHookBegin(LPVOID hookAddress, IHookCallBack callBack, IOriginalCodeLocation originalCodeLocation = IOriginalCodeLocation::OriginalCodeLocation_Behind, LPCVOID jmpBackAddress = (LPCVOID)-1) = 0;
	/// <summary>
	/// 停止Hook(Asm版本)
	/// </summary>
	/// <param name="hookAddress">被Hook的地址</param>
	/// <returns>是否成功</returns>
	virtual bool RegistryHookStop(LPVOID hookAddress) = 0;
	/// <summary>
	/// 开始Hook(Hook函数版本)
	/// </summary>
	/// <param name="newFunc">新函数</param>
	/// <param name="oldFunc">[in,out]存储要Hook的旧函数，并返回调用后不会产生递归的函数指针</param>
	/// <returns>Hook结果</returns>
	virtual IHookError RegistryHookFunctionBegin(LPVOID newFunc, LPVOID* oldFunc) = 0;
	/// <summary>
	/// 停止Hook(Hook函数版本)
	/// </summary>
	/// <param name="oldFunc">[in,out]存储调用后不会产生递归的被Hook的函数指针，并返回原函数指针</param>
	/// <returns>是否成功</returns>
	virtual bool RegistryHookFunctionStop(LPVOID* oldFunc) = 0;
	virtual IModInformation* getIModInformation() = 0;
	virtual void RegisterProjectile(INewProjectile* theProjectile) = 0;
	virtual int getNewProjectileStartType() = 0;
	virtual int getNewProjectileStartType(const char* modId) = 0;
	virtual void RegisterProjectileEvent(IProjectileEvent* theProjectileEvent) = 0;
	virtual void RegisterProjectileExtraClass(size_t theExtraClassSize) = 0;
	virtual IExtraClass* getIExtraClass() = 0;
};
