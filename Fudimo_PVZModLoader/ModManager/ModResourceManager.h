#pragma once
#include "MiniGameMap.h"
#include <string>
#include <vector>
#include "../ModInterface/INewMiniGame.h"

namespace Sexy { class Image; }

class ModInformation;
struct BackgroundSettings;
class INewBackground;

struct ModMiniGameInfo
{
	std::string mName;
	int mIconIndex = 0;
	Sexy::Image* mCoverImage = nullptr;
	Sexy::Image* GetCoverImage() const;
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
	// 旧版小游戏也能继承背景地图，但它的虚表没有第 3 版的地图回调。
	INewMiniGame* mMapCallbacks = nullptr;
	INewBackground* mMapBackground = nullptr; // 仅继承背景地图时使用它的地表绘制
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
	bool mRegisteredPage = false;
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
	static std::string GameSaveId(const std::string& theModId, const std::string& theLevelId);
	static int RegisterNewBackground(INewBackground* theBackground, ModInformation* theMod);
	static int RegisterNewBackground(Sexy::Image* theImage, int theOffsetX, ModInformation* theMod);
	static INewBackground* GetBackground(int theType);
	static const BackgroundSettings& GetBackgroundSettings(int theType);
	static BackgroundType GetTerrain(int theType);
	static const MiniGameMap* GetBackgroundMap(int theType);
	static int RegisterNewMiniGame(INewMiniGame* theMiniGame, ModInformation* theMod);
	static const ModMiniGameInfo* GetMiniGame(int theGameMode);
};
