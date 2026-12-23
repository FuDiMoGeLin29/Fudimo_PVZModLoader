#pragma once
#include "MiniGameMap.h"
#include <string>
#include <vector>
#include "../ModInterface/INewMiniGame.h"

namespace Sexy { class Image; }

class ModInformation;
struct MiniGameDefinition;
class INewMiniGame;
class INewBackground;

struct ModMiniGameInfo
{
	std::string mName;
	int mIconIndex = 0;
	Sexy::Image* mCoverImage = nullptr;
	int mGameMode = 0;          // 注册后直接作为 LawnApp::mGameMode
	int mLegacyTemplate = 0;    // 仅用于兼容 MG01 存档头
	std::string mModId;
	std::string mLevelId;
	std::string mSaveId;
	IMiniGameSave* mSave = nullptr;
	int mSaveVersion = 0;
	INewMiniGame* mMiniGame = nullptr;
	MiniGameSettings mSettings;
	MiniGameMap mMap;
	int mBackground = -1;
	int mStartingSun = -1;
	int mConveyorBelt = -1;
	std::vector<int> mSeedTypes;
	int mFirstSpecialSeed = -1;
	std::vector<int> mZombieTypes;
	int mWaveCount = 0;
	int mFlags = 0;
	// -1 = automatic sequential placement (only used when mUseCustomPlacement).
	bool mUseCustomPlacement = false;
	int mPage = -1;
	int mRow = -1;
	int mCol = -1;
};

class ModResourceManager
{
public:
	static void Init();
	static bool IsValidMiniGameSeed(int theType);
	static const std::vector<ModMiniGameInfo>& GetMiniGames();
	static int RegisterBackground(INewBackground* theBackground, ModInformation* theMod);
	static int RegisterNewBackground(Sexy::Image* theImage, int theOffsetX, ModInformation* theMod);
	static INewBackground* GetBackground(int theType);
	static int RegisterMiniGame(const MiniGameDefinition& theDefinition, ModInformation* theMod, INewMiniGame* theMiniGame = nullptr);
	static const ModMiniGameInfo* GetMiniGame(int theGameMode);
};
