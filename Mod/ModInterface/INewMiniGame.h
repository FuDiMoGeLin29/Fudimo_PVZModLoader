#pragma once
#include "Internal/ModInterface.h"
#include "IObjectSave.h"
#include "IMiniGameMap.h"
#include "Internal/MiniGameDefinition.h"
#include "../PVZ/Board.h"
#include "../PVZ/SeedPacket.h"
#include "../PVZ/Zombie.h"

class HitResult;
using IMiniGameSave = IObjectSave<Board>;

//-1 使用标准小游戏规则。倒计时的单位是游戏更新次数。
struct MiniGameSettings
{
	int mSeedSlots = -1;
	int mChooseSeeds = -1;
	int mShowShovel = -1;
	int mShowBowlingLine = -1;
	int mGraveStones = -1;
	int mFog = -1;
	int mMusicTune = -1;
	int mFirstWaveDelay = -1;
	int mWaveInterval = -1;
	int mWavesPerFlag = -1;
	int mConveyorDelay = -1;
	int mSunCountDown = -1;
	int mMaxSunPlants = -1;
	int mChallengeScore = -1;
	int mChallengeStateCounter = -1;
	int mSurvivalStage = -1;
	int mChallengeState = -1;
	int mConveyorBeltCounter = -1;
	int mLastConveyorSeedType = -1;
	int mSlotMachineRollCount = -1;
	int mScaryPotterPots = -1;
	int mRainCounter = -1;
	int mBoardRandSeed = -1;
	int mFogBlownCountDown = -1;
	int mRiseFromGraveCounter = -1;
	int mTimeStopCounter = -1;
	int mNumSunsFallen = -1;
	int mMustacheMode = -1;
	int mSuperMowerMode = -1;
	int mFutureMode = -1;
	int mPinataMode = -1;
	int mDanceMode = -1;
	int mDaisyMode = -1;
	int mSukhbirMode = -1;
};

enum MiniGameResult
{
	MINIGAME_PLAYING,
	MINIGAME_WIN,
	MINIGAME_LOSE
};

//每波先填入原版选出的僵尸。调用 Clear 后可以完全自己编排。
struct MiniGameWave
{
	ZombieType mZombies[MAX_ZOMBIES_IN_WAVE];
	int mCount = 0;

	void Clear() { mCount = 0; }
	bool Add(ZombieType theType, int theCount = 1)
	{
		if (theType < 0 || theCount <= 0 || mCount < 0 || mCount > MAX_ZOMBIES_IN_WAVE - theCount)
		{
			return false;
		}
		for (int i = 0; i < theCount; i++)
		{
			mZombies[mCount++] = theType;
		}
		return true;
	}
};

class INewMiniGame : public ModInterface
{
public:
	int GetVTableVersion() override { return 3; }
	virtual MiniGameDefinition GetMiniGameDefinition() = 0;
	//同一个 Mod 内保持唯一。返回空指针时用关卡名称识别存档和奖杯。
	virtual const char* GetLevelId() { return nullptr; }
	//每次进关或重开都会调用。此时背景已经确定，尚未生成波次。
	virtual void Initialize(Board* theBoard) {}
	virtual void PickZombieWave(Board* theBoard, int theWave, MiniGameWave& theZombies) {}
	virtual void StartLevel(Board* theBoard) {}
	virtual void OnWave(Board* theBoard, int theWave) {}
	virtual MiniGameResult Update(Board* theBoard) { return MINIGAME_PLAYING; }
	virtual void Draw(Board* theBoard, Sexy::Graphics* g) {}
	virtual bool CanPlantAt(Board* theBoard, int theGridX, int theGridY, SeedType theType) { return true; }
	//仅在自定义传送带有空位时调用。返回 SEED_NONE 跳过本次发卡。
	virtual SeedType PickConveyorSeed(Board* theBoard, SeedType theSeed, int& theNextDelay) { return theSeed; }
	//原版字段和玩法扩展。处理输入时返回 true 可以阻止原版继续处理。
	virtual void GetLevelSettings(MiniGameSettings& theSettings) {}
	virtual void InitLevel(Board* theBoard, Challenge* theChallenge) {}
	virtual bool MouseDown(Board* theBoard, int x, int y, int theClickCount, HitResult* theHit) { return false; }
	virtual bool MouseUp(Board* theBoard) { return false; }
	virtual void MouseMove(Board* theBoard, int x, int y) {}
	virtual bool KeyDown(Board* theBoard, int theKey) { return false; }
	virtual void EndLevel(Board* theBoard, bool theWon) {}

	//第 2 版。保存接口的生命周期与关卡相同。修改不兼容的数据格式时提高版本号。
	virtual IMiniGameSave* GetMiniGameSave() { return nullptr; }
	virtual int GetSaveVersion() { return 1; }
	//原版场地和自定义数据已恢复。续关不会重新调用 Initialize、InitLevel 和 StartLevel。
	virtual void OnLoaded(Board* theBoard) {}

	//第 3 版。返回 false 时沿用原版场地。地图接口由框架管理，仅在本局有效。
	virtual bool GetMapDefinition(MiniGameMapDefinition& theMap) { return false; }
	virtual void OnMapReady(Board* theBoard, IMiniGameMap* theMap, bool theLoading) {}
	//在背景之后、单位之前绘制。g 已按镜头平移，保留游戏画面的裁剪范围，使用世界坐标。
	virtual void DrawMap(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}
	//返回 true 消费点击，返回 false 继续原版的种植与工具处理。
	virtual bool MapMouseDown(Board* theBoard, IMiniGameMap* theMap, const MiniGameCell& theCell, int theClickCount) { return false; }
};
