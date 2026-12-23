#include "FudimoIModInformation.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "FudimoIModResource.h"
#include <intrin.h>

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

const char* FudimoIModInformation::getModDllDirectory(int index)
{
	return gModManager->getMods()[index].mDllDirectory.c_str();
}

const char* FudimoIModInformation::getModDllDirectory(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
        if (gModManager->getMods()[i].mModId == modId)
        {
            return gModManager->getMods()[i].mDllDirectory.c_str();
        }
	}
    return nullptr;
}

IExtraClass* FudimoIModInformation::getIExtraClass()
{
	return gModManager->getIExtraClass();
}

int FudimoIModInformation::getNewProjectileStartType()
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewProjectileStartType : -1;
}

int FudimoIModInformation::getNewProjectileStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewProjectileStartType : -1;
}

int FudimoIModInformation::getNewReanimationStartType()
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewReanimationStartType : -1;
}

int FudimoIModInformation::getNewReanimationStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewReanimationStartType : -1;
}

int FudimoIModInformation::getNewPlantStartType()
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewPlantStartType : -1;
}

int FudimoIModInformation::getNewPlantStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewPlantStartType : -1;
}

static void GetSpecialSeedCardStartType(ModInformation* theMod, int& theReturnStartType)
{
	if (!theMod)
	{
		theReturnStartType = -1;
		return;
	}
	if (gModManager->Initialized())
	{
		theReturnStartType = theMod->mNewSpecialSeedCardStartType;
		return;
	}
	//保留初始化结束时回填最终编号的约定，未完成注册时不能把 0 当作有效卡牌。
	theReturnStartType = -1;
	theMod->mReturnNewSpecialSeedCardTypes.push_back(&theReturnStartType);
}

void FudimoIModInformation::getNewSpecialSeedCardStartType(int& theReturnStartType)
{
	GetSpecialSeedCardStartType(gModManager->getCurrentMod(_ReturnAddress()), theReturnStartType);
}

void FudimoIModInformation::getNewSpecialSeedCardStartType(const char* modId, int& theReturnStartType)
{
	GetSpecialSeedCardStartType(gModManager->getModInformation(modId), theReturnStartType);
}

int FudimoIModInformation::getNewZombieStartType()
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewZombieStartType : -1;
}

int FudimoIModInformation::getNewZombieStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewZombieStartType : -1;
}

IModResource* FudimoIModInformation::getIModResource()
{
	return gModManager->getIModResource();
}

int FudimoIModInformation::getNewLawnMowerStartType()
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewLawnMowerStartType : -1;
}

int FudimoIModInformation::getNewLawnMowerStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewLawnMowerStartType : -1;
}

int FudimoIModInformation::getNewCoinStartType()
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewCoinStartType : -1;
}

int FudimoIModInformation::getNewCoinStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewCoinStartType : -1;
}

int FudimoIModInformation::getNewGridItemStartType()
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewGridItemStartType : -1;
}

int FudimoIModInformation::getNewGridItemStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewGridItemStartType : -1;
}

int FudimoIModInformation::getNewBackgroundStartType()
{
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	return aMod != nullptr ? aMod->mNewBackgroundStartType : -1;
}

int FudimoIModInformation::getNewBackgroundStartType(const char* modId)
{
	ModInformation* aMod = gModManager->getModInformation(modId);
	return aMod != nullptr ? aMod->mNewBackgroundStartType : -1;
}
