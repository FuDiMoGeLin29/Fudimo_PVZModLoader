#pragma once
#include <string>
#include <vector>
#include <Windows.h>

constexpr int MAX_SYNCED_MOD_ID_SIZE = 512;

class ModInformation
{
public:
	std::string mModId;
	std::string mModName;
	std::string mModDescription;
	std::string mModAuthor;
	std::string mModVersion;
	// Relative to this Mod folder, or @<RCDATA id> in its DLL. Decoded by the list on demand.
	std::string mModIcon;
	std::string mModCover;
	HMODULE mModuleHandle;
	bool mDataOnly = false;
	int mDataPriority = 0;
	int mResourcePriority = 0;
	bool mUseData = true;
	bool mUseResources = true;
	std::string mDllName;
	std::string mDllDirectory;
	std::string mGameDirectory;
	std::vector<std::string> mDependModIds;
	int mNewProjectileStartType;
	int mNewReanimationStartType;
	int mNewPlantStartType;
	int mNewZombieStartType;
	int mNewLawnMowerStartType;
	int mNewCoinStartType;
	int mNewGridItemStartType;
	int mNewBackgroundStartType;
	int mNewCursorStartType;
	int mNewSpecialSeedCardStartType;
	int mNewZombieCount = 0;
	int mNewLawnMowerCount = 0;
	int mNewCoinCount = 0;
	int mNewGridItemCount = 0;
	int mNewBackgroundCount = 0;
	int mNewPlantCount = 0;
	int mNewSpecialSeedCardCount = 0;
	int mNewReanimationCount = 0;
	int mNewProjectileCount = 0;
	std::vector<int*> mReturnNewSpecialSeedCardTypes;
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
		mNewProjectileStartType = -1;
		mNewReanimationStartType = -1;
		mNewPlantStartType = -1;
		mNewZombieStartType = -1;
		mNewLawnMowerStartType = -1;
		mNewCoinStartType = -1;
		mNewGridItemStartType = -1;
		mNewBackgroundStartType = -1;
		mNewCursorStartType = -1;
		mNewSpecialSeedCardStartType = -1;
	}
};

