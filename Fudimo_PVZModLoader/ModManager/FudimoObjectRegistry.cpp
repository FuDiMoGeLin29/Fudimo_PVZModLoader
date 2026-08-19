#include "FudimoObjectRegistry.h"
#include "ModManager.h"
#include "ModInformation.h"
#include "../HookAsm/HookAsm.h"
#include "FudimoIModInformation.h"
#include "FudimoIExtraClass.h"
#include "ModLoaderLogger.h"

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
	if (gModManager->IsMainThread() && gModManager->IsInitializing())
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
	gModManager->getIProjectileEvents().push_back(theProjectileEvent);
}

void FudimoObjectRegistry::RegisterProjectileExtraClass(size_t theExtraClassSize)
{
	std::string aModId = gModManager->getCurrentMod(_ReturnAddress())->mModId;
	if (gModManager->getModProjectileExtraClassSizes().count(aModId))
	{
		gModManager->getModProjectileExtraClassSizes()[aModId] += theExtraClassSize;
	}
	else
	{
		gModManager->getModProjectileExtraClassSizes()[aModId] = theExtraClassSize;
	}
	gModManager->AddProjectileExtraClassAllSize(theExtraClassSize);
}

void FudimoObjectRegistry::RegisterNewImage(const char* theImageId, Sexy::Image*& theReturnNewImage)
{
	gModManager->AddNewImage(false, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str(), theImageId, &theReturnNewImage);
}

void FudimoObjectRegistry::RegisterNewImageFromFilename(const char* theImageFilename, Sexy::Image*& theReturnNewImage)
{
	gModManager->AddNewImage(true, gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str(), theImageFilename, &theReturnNewImage);
}

void FudimoObjectRegistry::RegisterProjectileSave(IProjectileSave* theProjectileSave)
{
	gModManager->getProjectileSaves(gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str()).push_back(theProjectileSave);
}

void FudimoObjectRegistry::RegisterReanimation(INewReanimation* theNewReanimation)
{
	if (gModManager->IsMainThread() && gModManager->IsInitializing())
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
	gModManager->getIReanimationEvents().push_back(theReanimationEvent);
}

void FudimoObjectRegistry::RegisterReanimationExtraClass(size_t theExtraClassSize)
{
	std::string aModId = gModManager->getCurrentMod(_ReturnAddress())->mModId;
	if (gModManager->getModReanimationExtraClassSizes().count(aModId))
	{
		gModManager->getModReanimationExtraClassSizes()[aModId] += theExtraClassSize;
	}
	else
	{
		gModManager->getModReanimationExtraClassSizes()[aModId] = theExtraClassSize;
	}
	gModManager->AddReanimationExtraClassAllSize(theExtraClassSize);
}

void FudimoObjectRegistry::RegisterReanimationSave(IReanimationSave* theReanimationSave)
{
	gModManager->getReanimationSaves(gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str()).push_back(theReanimationSave);
}

void FudimoObjectRegistry::RegisterPlant(INewPlant* theNewPlant)
{
	if (gModManager->IsMainThread() && gModManager->IsInitializing())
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
	gModManager->getIPlantEvents().push_back(thePlantEvent);
}

void FudimoObjectRegistry::RegisterPlantExtraClass(size_t theExtraClassSize)
{
	std::string aModId = gModManager->getCurrentMod(_ReturnAddress())->mModId;
	if (gModManager->getModPlantExtraClassSizes().count(aModId))
	{
		gModManager->getModPlantExtraClassSizes()[aModId] += theExtraClassSize;
	}
	else
	{
		gModManager->getModPlantExtraClassSizes()[aModId] = theExtraClassSize;
	}
	gModManager->AddPlantExtraClassAllSize(theExtraClassSize);
}

void FudimoObjectRegistry::RegisterPlantSave(IPlantSave* thePlantSave)
{
	gModManager->getPlantSaves(gModManager->getCurrentMod(_ReturnAddress())->mModId.c_str()).push_back(thePlantSave);
}

void FudimoObjectRegistry::RegisterSpecialSeedCard(INewSpecialSeedCard* theNewSpecialSeedCard)
{
	if (gModManager->IsMainThread() && gModManager->IsInitializing())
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
