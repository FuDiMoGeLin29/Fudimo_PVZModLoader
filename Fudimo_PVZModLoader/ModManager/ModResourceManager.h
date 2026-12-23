#pragma once
#include <string>
#include <vector>
#include "../ModInterface/INewMiniGame.h"

namespace Sexy { class Image; }

class ModInformation;
struct MiniGameDefinition;
class INewMiniGame;

struct ModMiniGameInfo
{
	std::string mName;
	int mIconIndex = 0;
	Sexy::Image* mCoverImage = nullptr;
	int mGameMode = 0;          // unique id assigned by the loader (73+); used for records / UI
	int mTemplateMode = 0;      // vanilla GameMode that supplies the level logic
	std::string mModId;
	std::string mLevelId;
	std::string mSaveId;
	IMiniGameSave* mSave = nullptr;
	int mSaveVersion = 0;
	INewMiniGame* mMiniGame = nullptr;
	MiniGameSettings mSettings;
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
	static int RegisterNewBackground(Sexy::Image* theImage, int theOffsetX);
	static int RegisterMiniGame(const MiniGameDefinition& theDefinition, ModInformation* theMod, INewMiniGame* theMiniGame = nullptr);
	static int GetMiniGameTemplateMode(int theIndex);
};
