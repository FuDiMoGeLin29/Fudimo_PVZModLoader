#pragma once
#include <string>
#include <vector>
#include <Windows.h>

class ModInformation
{
public:
	std::string mModId;
	std::string mModName;
	std::string mModDescription;
	std::string mModAuthor;
	std::string mModVersion;
	HMODULE mModuleHandle;
	std::string mDllName;
	std::string mDllDirectory;
	std::vector<std::string> mDependModIds;
	int mNewProjectileStartType;
	int mNewReanimationStartType;
	int mNewPlantStartType;
	ModInformation()
	{
		mModId = std::string();
		mModName = std::string();
		mModDescription = std::string();
		mModAuthor = std::string();
		mModVersion = std::string();
		mModuleHandle = nullptr;
		mDllName = std::string();
		mDllDirectory = std::string();
		mNewProjectileStartType = 0;
		mNewReanimationStartType = 0;
        mNewPlantStartType = 0;
	}
};

