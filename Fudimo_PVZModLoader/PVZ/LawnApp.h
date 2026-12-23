#pragma once
#include <stdint.h>
#include "TodCommon.h"
#include "TodFoley.h"
#include "LawnCommon.h"
#include "Reanimator.h"
#include "std_string_PVZ.h"
#include <Windows.h>
#include "TodParticle.h"
//#include "../ConsoleInterface.h"
#include "Common.h"
#include "SexyApp.h"
//class TodParticleSystem;

class Board;
class GameSelector;
class ChallengeDefinition;
class SeedChooserScreen;
class AwardScreen;
class CreditScreen;
class PoolEffect;
class ZenGarden;
class PottedPlant;
class EffectSystem;
class ReanimatorCache;
class ProfileMgr;
class PlayerInfo;
class Music;
class TitleScreen;
class PopDRMComm;
class ChallengeScreen;
class StoreScreen;
class AlmanacDialog;
class TypingCheck;
namespace Sexy
{
	class Dialog;
	class Graphics;
	class ButtonWidget;
};
enum AwardType;
enum ChallengePage;

class TodFoley;
class ButtonList
{
public:
	uint8_t data[0xC];
};
class ImageList
{
public:
	uint8_t data[0xC];
};

class LevelStats
{
public:
	int								mUnusedLawnMowers;

public:
	LevelStats() { Reset(); }
	inline void						Reset() { mUnusedLawnMowers = 0; }
};

enum GameScenes
{
	SCENE_LOADING,
	SCENE_MENU,
	SCENE_LEVEL_INTRO,
	SCENE_PLAYING,
	SCENE_ZOMBIES_WON,
	SCENE_AWARD,
	SCENE_CREDIT,
	SCENE_CHALLENGE
};

enum BoardResult
{
	BOARDRESULT_NONE,
	BOARDRESULT_WON,
	BOARDRESULT_LOST,
	BOARDRESULT_RESTART,
	BOARDRESULT_QUIT,
	BOARDRESULT_QUIT_APP,
	BOARDRESULT_CHEAT
};

enum CrazyDaveState
{
	CRAZY_DAVE_OFF,
	CRAZY_DAVE_ENTERING,
	CRAZY_DAVE_LEAVING,
	CRAZY_DAVE_IDLING,
	CRAZY_DAVE_TALKING,
	CRAZY_DAVE_HANDING_TALKING,
	CRAZY_DAVE_HANDING_IDLING
};

enum TrialType
{
	TRIALTYPE_NONE,
	TRIALTYPE_STAGELOCKED
};

class LawnApp : public Sexy::SexyApp
{

public:
	Board* mBoard;											//+0x768
	TitleScreen* mTitleScreen;									//+0x76C
	GameSelector* mGameSelector;									//+0x770
	SeedChooserScreen* mSeedChooserScreen;								//+0x774
	AwardScreen* mAwardScreen;									//+0x778
	CreditScreen* mCreditScreen;									//+0x77C
	ChallengeScreen* mChallengeScreen;								//+0x780
	TodFoley* mSoundSystem;									//+0x784
	ButtonList						mControlButtonList;								//+0x788
	ImageList						mCreatedImageList;								//+0x794
	std_string_PVZ					mReferId;										//+0x7A0
	std_string_PVZ					mRegisterLink;									//+0x7BC
	std_string_PVZ					mMod;											//+0x7D8
	bool							mRegisterResourcesLoaded;						//+0x7F4
	bool							mTodCheatKeys;									//+0x7F5
	GameMode						mGameMode;										//+0x7F8
	GameScenes						mGameScene;										//+0x7FC
	bool							mLoadingZombiesThreadCompleted;					//+0x800
	bool							mFirstTimeGameSelector;							//+0x801
	int								mGamesPlayed;									//+0x804
	int								mMaxExecutions;									//+0x808
	int								mMaxPlays;										//+0x80C
	int								mMaxTime;										//+0x810
	bool							mEasyPlantingCheat;								//+0x814
	PoolEffect* mPoolEffect;									//+0x818
	ZenGarden* mZenGarden;										//+0x81C
	EffectSystem* mEffectSystem;									//+0x820
	ReanimatorCache* mReanimatorCache;								//+0x824
	ProfileMgr* mProfileMgr;									//+0x828
	PlayerInfo* mPlayerInfo;									//+0x82C
	LevelStats* mLastLevelStats;								//+0x830
	bool							mCloseRequest;									//+0x834
	int								mAppCounter;									//+0x838
	Music* mMusic;											//+0x83C
	ReanimationID					mCrazyDaveReanimID;								//+0x840
	CrazyDaveState					mCrazyDaveState;								//+0x844
	int								mCrazyDaveBlinkCounter;							//+0x848
	ReanimationID					mCrazyDaveBlinkReanimID;						//+0x84C
	int								mCrazyDaveMessageIndex;							//+0x850
	SexyString						mCrazyDaveMessageText;							//+0x854
	int								mAppRandSeed;									//+0x870
	HICON							mBigArrowCursor;								//+0x874
	PopDRMComm* mDRM;											//+0x878
	int								mSessionID;										//+0x87C
	int								mPlayTimeActiveSession;							//+0x880
	int								mPlayTimeInactiveSession;						//+0x884
	BoardResult						mBoardResult;									//+0x888
	bool							mSawYeti;										//+0x88C
	TypingCheck* mKonamiCheck;									//+0x890
	TypingCheck* mMustacheCheck;									//+0x894
	TypingCheck* mMoustacheCheck;								//+0x898
	TypingCheck* mSuperMowerCheck;								//+0x89C
	TypingCheck* mSuperMowerCheck2;								//+0x8A0
	TypingCheck* mFutureCheck;									//+0x8A4
	TypingCheck* mPinataCheck;									//+0x8A8
	TypingCheck* mDanceCheck;									//+0x8AC
	TypingCheck* mDaisyCheck;									//+0x8B0
	TypingCheck* mSukhbirCheck;									//+0x8B4
	bool							mMustacheMode;									//+0x8B8
	bool							mSuperMowerMode;								//+0x8B9
	bool							mFutureMode;									//+0x8BA
	bool							mPinataMode;									//+0x8BB
	bool							mDanceMode;										//+0x8BC
	bool							mDaisyMode;										//+0x8BD
	bool							mSukhbirMode;									//+0x8BE
	TrialType						mTrialType;										//+0x8C0
	bool							mDebugTrialLocked;								//+0x8C4
	bool							mMuteSoundsForCutscene;							//+0x8C5

public:
	// LawnApp 自身新增的纯虚函数
	virtual void LoadingCompleted() = 0;
	virtual void ShowResourceError(bool doExit) = 0;

public:
	ReanimationID					ReanimationGetID(Reanimation* theReanimation);
	Reanimation*					ReanimationTryToGet(ReanimationID theReanimationID);
	Reanimation*					AddReanimation(float theX, float theY, int theRenderOrder, ReanimationType theReanimationType);
	TodParticleSystem*				AddTodParticle(float theX, float theY, int theRenderOrder, ParticleEffect theEffect);
	void							PlayFoley(FoleyType theFoleyType);
	//void							PlaySample(int theSoundNum); //SexyAppBase
	void							SetCursor(int theCursorNum);
	void							PlayFoleyPitch(FoleyType theFoleyType, float thePitch);
	void							DoBackToMain();
	bool							IsWallnutBowlingLevel();
	bool							HasFinishedAdventure();
	bool							IsFirstTimeAdventureMode();
	void 							KillGameSelector();
	int								LawnMessageBox(int theDialogId, const SexyChar* theHeaderName, const SexyChar* theLinesName, const SexyChar* theButton1Name, const SexyChar* theButton2Name, int theButtonMode);

};

enum FoleyType : int
{
	FOLEY_SUN,
	FOLEY_SPLAT,
	FOLEY_LAWNMOWER,
	FOLEY_THROW,
	FOLEY_SPAWN_SUN,
	FOLEY_CHOMP,
	FOLEY_CHOMP_SOFT,
	FOLEY_PLANT,
	FOLEY_USE_SHOVEL,
	FOLEY_DROP,
	FOLEY_BLEEP,
	FOLEY_GROAN,
	FOLEY_BRAINS,
	FOLEY_SUKHBIR,
	FOLEY_JACKINTHEBOX,
	FOLEY_ART_CHALLENGE,
	FOLEY_ZAMBONI,
	FOLEY_THUNDER,
	FOLEY_FROZEN,
	FOLEY_ZOMBIESPLASH,
	FOLEY_BOWLINGIMPACT,
	FOLEY_SQUISH,
	FOLEY_TIRE_POP,
	FOLEY_EXPLOSION,
	FOLEY_SLURP,
	FOLEY_LIMBS_POP,
	FOLEY_POGO_ZOMBIE,
	FOLEY_SNOW_PEA_SPARKLES,
	FOLEY_ZOMBIE_FALLING,
	FOLEY_PUFF,
	FOLEY_FUME,
	FOLEY_COIN,
	FOLEY_KERNEL_SPLAT,
	FOLEY_DIGGER,
	FOLEY_JACK_SURPRISE,
	FOLEY_VASE_BREAKING,
	FOLEY_POOL_CLEANER,
	FOLEY_BASKETBALL,
	FOLEY_IGNITE,
	FOLEY_FIREPEA,
	FOLEY_THUMP,
	FOLEY_SQUASH_HMM,
	FOLEY_MAGNETSHROOM,
	FOLEY_BUTTER,
	FOLEY_BUNGEE_SCREAM,
	FOLEY_BOSS_EXPLOSION_SMALL,
	FOLEY_SHIELD_HIT,
	FOLEY_SWING,
	FOLEY_BONK,
	FOLEY_RAIN,
	FOLEY_DOLPHIN_BEFORE_JUMPING,
	FOLEY_DOLPHIN_APPEARS,
	FOLEY_PLANT_WATER,
	FOLEY_ZOMBIE_ENTERING_WATER,
	FOLEY_GRAVEBUSTERCHOMP,
	FOLEY_CHERRYBOMB,
	FOLEY_JALAPENO_IGNITE,
	FOLEY_REVERSE_EXPLOSION,
	FOLEY_PLASTIC_HIT,
	FOLEY_WINMUSIC,
	FOLEY_BALLOONINFLATE,
	FOLEY_BIGCHOMP,
	FOLEY_MELONIMPACT,
	FOLEY_PLANTGROW,
	FOLEY_SHOOP,
	FOLEY_JUICY,
	FOLEY_NEWSPAPER_RARRGH,
	FOLEY_NEWSPAPER_RIP,
	FOLEY_FLOOP,
	FOLEY_COFFEE,
	FOLEY_LOW_GROAN,
	FOLEY_PRIZE,
	FOLEY_YUCK,
	FOLEY_UMBRELLA,
	FOLEY_GRASSSTEP,
	FOLEY_SHOVEL,
	FOLEY_COB_LAUNCH,
	FOLEY_WATERING,
	FOLEY_POLEVAULT,
	FOLEY_GRAVESTONE_RUMBLE,
	FOLEY_DIRT_RISE,
	FOLEY_FERTILIZER,
	FOLEY_PORTAL,
	FOLEY_WAKEUP,
	FOLEY_BUGSPRAY,
	FOLEY_SCREAM,
	FOLEY_PAPER,
	FOLEY_MONEYFALLS,
	FOLEY_IMP,
	FOLEY_HYDRAULIC_SHORT,
	FOLEY_HYDRAULIC,
	FOLEY_GARGANTUDEATH,
	FOLEY_CERAMIC,
	FOLEY_BOSS_BOULDER_ATTACK,
	FOLEY_CHIME,
	FOLEY_CRAZY_DAVE_SHORT,
	FOLEY_CRAZY_DAVE_LONG,
	FOLEY_CRAZY_DAVE_EXTRA_LONG,
	FOLEY_CRAZY_DAVE_CRAZY,
	FOLEY_PHONOGRAPH,
	FOLEY_DANCER,
	FOLEY_FINAL_FANFARE,
	FOLEY_CRAZY_DAVE_SCREAM,
	FOLEY_CRAZY_DAVE_SCREAM_2,
	NUM_FOLEY
};

//extern FoleyParams					gLawnFoleyParamArray[(int)FoleyType::NUM_FOLEY];			//0x69FAD0
//extern ParticleParams				gLawnParticleArray[(int)ParticleEffect::NUM_PARTICLES];		//0x6A0FF0
extern ReanimationParams*			gLawnReanimationArray;	//0x6A1340
//extern ReanimationParams			gLawnReanimationArray[(int)ReanimationType::NUM_REANIMS];	//0x6A1340
//extern TrailParams					gLawnTrailArray[(int)TrailType::NUM_TRAILS];				//0x6A19F4

//extern int							gLawnStringFormatCount;
//extern TodStringListFormat			gLawnStringFormats[12];  //0x6A5010