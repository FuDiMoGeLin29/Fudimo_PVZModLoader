#pragma once
#include "../PVZForward.h"
#ifndef __CUTSCENE_H__
#define __CUTSCENE_H__

class LawnApp;
class Board;
class ChallengeScreen;

class CutScene
{
public:
	LawnApp*					mApp;							//+0x0
	Board*						mBoard;							//+0x4
	int							mCutsceneTime;					//+0x8
	int							mSodTime;						//+0xC
	int							mGraveStoneTime;				//+0x10
	int							mReadySetPlantTime;				//+0x14
	int							mFogTime;						//+0x18
	int							mBossTime;						//+0x1C
	int							mCrazyDaveTime;					//+0x20
	int							mLawnMowerTime;					//+0x24
	int							mCrazyDaveDialogStart;			//+0x28
	bool						mSeedChoosing;					//+0x2C
	ReanimationID				mZombiesWonReanimID;			//+0x30
	bool						mPreloaded;						//+0x34
	bool						mPlacedZombies;					//+0x35
	bool						mPlacedLawnItems;				//+0x36
	int							mCrazyDaveCountDown;			//+0x38 【推销戴夫倒计时】
	int							mCrazyDaveLastTalkIndex;		//+0x3C 【戴夫推销的话的编号】
	bool						mUpsellHideBoard;				//+0x40 【推销隐藏关卡界面】
	ChallengeScreen*			mUpsellChallengeScreen;			//+0x44 【推销插入的小游戏界面】
	bool						mPreUpdatingBoard;				//+0x48 【场景布置阶段的关卡预更新】

public:
	//CutScene();
	//~CutScene();

	//void						StartLevelIntro();
	//void						CancelIntro();
	//void						Update();
	//void						AnimateBoard();
	//void						StartSeedChooser();
	//void						EndSeedChooser();
	//int							CalcPosition(int theTimeStart, int theTimeEnd, int thePositionStart, int thePositionEnd);
	//void						PlaceStreetZombies();
	//void						AddGraveStoneParticles();
	//void						PlaceAZombie(ZombieType theZombieType, int theGridX, int theGridY);
	//bool						CanZombieGoInGridSpot(ZombieType theZombieType, int theGridX, int theGridY, bool theZombieGrid[5][5]);
	bool						IsSurvivalRepick();
	//bool						IsAfterSeedChooser();
	//void						AddFlowerPots();
	//void						UpdateZombiesWon();
	//void						StartZombiesWon();
	//bool						ShowZombieWalking();
	//bool						IsCutSceneOver();
	//void						ZombieWonClick();
	//void						MouseDown(int theX, int theY);
	//void						KeyDown(Sexy::KeyCode theKey);
	//void						AdvanceCrazyDaveDialog(bool theJustSkipping);
	//void						ShowShovel();
	//bool						CanGetPacketUpgrade();
	//bool						CanGetPacketUpgrade(int theIndex);
	//void						FindPlaceForStreetZombies(ZombieType theZombieType, bool theZombieGrid[5][5], int& thePosX, int& thePosY);
	//void						FindAndPlaceZombie(ZombieType theZombieType, bool theZombieGrid[5][5]);
	//static bool					Is2x2Zombie(ZombieType theZombieType);
	//void						PreloadResources();
	//bool						IsBeforePreloading();
	//bool						IsShowingCrazyDave();
	//bool						IsNonScrollingCutscene();
	//bool						IsScrolledLeftAtStart();
	//bool						IsInShovelTutorial();
	//void						PlaceLawnItems();
	//bool						CanGetSecondPacketUpgrade();
	//int							ParseDelayTimeFromMessage();
	//int							ParseTalkTimeFromMessage();
	//void						ClearUpsellBoard();
	//void						LoadIntroBoard();
	//void						AddUpsellZombie(ZombieType theZombieType, int thePixelX, int theGridY);
	//void						LoadUpsellBoardPool();
	//void						LoadUpsellBoardFog();
	//void						LoadUpsellChallengeScreen();
	//void						LoadUpsellBoardRoof();
	//void						UpdateUpsell();
	//void						DrawUpsell(Sexy::Graphics* g);
	//void						UpdateIntro();
	//void						DrawIntro(Sexy::Graphics* g);
	//bool						ShouldRunUpsellBoard();

public:
	CutScene();  // 0x4390E0
	void PlaceAZombie(ZombieType theZombieType, int theGridX, int theGridY);  // 0x439140
	bool CanZombieGoInGridSpot(ZombieType theZombieType, int theGridX, int theGridY, bool (*theZombieGrid)[5]);  // 0x4393D0
	void FindPlaceForStreetZombies(ZombieType theZombieType, bool (*theZombieGrid)[5], int& thePosX, int& thePosY);  // 0x4394A0
	void FindAndPlaceZombie(ZombieType theZombieType, bool (*theZombieGrid)[5]);  // 0x439590
	void PreloadResources();  // 0x439640
	void PlaceStreetZombies();  // 0x43A140
	void PlaceLawnItems();  // 0x43A690
	bool IsNonScrollingCutscene();  // 0x43A740
	bool IsScrolledLeftAtStart();  // 0x43A7B0
	bool CanGetPacketUpgrade();  // 0x43A820
	bool CanGetSecondPacketUpgrade();  // 0x43A890
	void StartLevelIntro();  // 0x43A900
	bool IsBeforePreloading();  // 0x43B3A0
	void CancelIntro();  // 0x43B3C0
	void AddGraveStoneParticles();  // 0x43B6A0
	void AddFlowerPots();  // 0x43B6F0
	void AnimateBoard();  // 0x43B7D0
	void ShowShovel();  // 0x43C140
	bool IsInShovelToturial();  // 0x43C1E0
	void Update();  // 0x43C200
	void StartZombiesWon();  // 0x43C3C0
	void UpdateZombiesWon();  // 0x43C410
	void ZombieWonClick();  // 0x43C910
	void AdvanceCrazyDaveDialog(bool theJustSkipping);  // 0x43C950
	void MouseDown();  // 0x43CE00
	void KeyDown(Sexy::KeyCode theKey);  // 0x43D280
	int ParseDelayTimeFromMessage();  // 0x43D830
	int ParseTalkTimeFromMessage();  // 0x43D940
	void ClearUpsellBoard();  // 0x43DA50
	void LoadIntroBoard();  // 0x43DBA0
	void LoadUpsellBoardPool();  // 0x43E890
	void LoadUpsellBoardFog();  // 0x43F310
	void LoadUpsellChallengeScreen();  // 0x43FD20
	void LoadUpsellBoardRoof();  // 0x43FD90
	void UpdateUpsell();  // 0x440D20
	void DrawUpsell(Sexy::Graphics* g);  // 0x441320
	void UpdateIntro();  // 0x441480
	void DrawIntro(Sexy::Graphics* g);  // 0x441590
};

#endif

enum PacketUpgrade
{
	PACKET_UPGRADE_6_MAX = 0,
	PACKET_UPGRADE_7_MAX = 1,
	PACKET_UPGRADE_8_MAX = 2,
	PACKET_UPGRADE_9_MAX = 3,
	PACKET_UPGRADE_10_MAX = 4,
};
