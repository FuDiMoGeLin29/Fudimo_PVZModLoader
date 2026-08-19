#include "FudimoIModInformation.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"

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
	return gModManager->getCurrentMod(_ReturnAddress())->mNewProjectileStartType;
}

int FudimoIModInformation::getNewProjectileStartType(const char* modId)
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

int FudimoIModInformation::getNewReanimationStartType()
{
	return gModManager->getCurrentMod(_ReturnAddress())->mNewReanimationStartType;
}

int FudimoIModInformation::getNewReanimationStartType(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mNewReanimationStartType;
		}
	}
	return -1;
}

int FudimoIModInformation::getNewPlantStartType()
{
	return gModManager->getCurrentMod(_ReturnAddress())->mNewPlantStartType;
}

int FudimoIModInformation::getNewPlantStartType(const char* modId)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			return gModManager->getMods()[i].mNewPlantStartType;
		}
	}
	return -1;
}

void FudimoIModInformation::getNewSpecialSeedCardStartType(int& theReturnStartType)
{
	if (gModManager->Initialized())
	{
		theReturnStartType = gModManager->getCurrentMod(_ReturnAddress())->mNewSpecialSeedCardStartType;
	}
	else
	{
		gModManager->getCurrentMod(_ReturnAddress())->mReturnNewSpecialSeedCardTypes.push_back(&theReturnStartType);
	}
}

void FudimoIModInformation::getNewSpecialSeedCardStartType(const char* modId, int& theReturnStartType)
{
	for (size_t i = 0; i < gModManager->getMods().size(); i++)
	{
		if (gModManager->getMods()[i].mModId == modId)
		{
			if (gModManager->Initialized())
			{
                theReturnStartType = gModManager->getMods()[i].mNewSpecialSeedCardStartType;
			}
			else
			{
				gModManager->getMods()[i].mReturnNewSpecialSeedCardTypes.push_back(&theReturnStartType);
			}
			return;
		}
	}
	theReturnStartType = -1;
	return;
}
