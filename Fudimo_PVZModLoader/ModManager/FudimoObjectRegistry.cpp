#include "FudimoObjectRegistry.h"
#include "ModManager.h"
#include "ModInformation.h"
#include "../HookAsm/HookAsm.h"
#include "FudimoIModInformation.h"
#include "FudimoIExtraClass.h"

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

int FudimoObjectRegistry::getNewProjectileStartType()
{
	return gModManager->getCurrentMod(_ReturnAddress())->mNewProjectileStartType;
}

int FudimoObjectRegistry::getNewProjectileStartType(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mNewProjectileStartType;
		}
	}
	return -1;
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

IExtraClass* FudimoObjectRegistry::getIExtraClass()
{
	return gModManager->getIExtraClass();
}