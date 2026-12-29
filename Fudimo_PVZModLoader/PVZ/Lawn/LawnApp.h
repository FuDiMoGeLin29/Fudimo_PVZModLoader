#pragma once
#include "../PVZForward.h"
#include "../../ModInterface/Internal/ModLoaderAPI.h"
#include <stdint.h>
#include "../TodLib/TodCommon.h"
#include "../TodLib/TodStringFile.h"
#include "../TodLib/TodFoley.h"
#include "LawnCommon.h"
#include "../TodLib/Reanimator.h"
#include "../std_string_PVZ.h"
#include <Windows.h>
#include "../TodLib/TodParticle.h"
#include "../TodLib/Trail.h"
//#include "../ConsoleInterface.h"
#include "../SexyAppFramework/Common.h"
#include "../SexyAppFramework/SexyApp.h"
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
enum ChallengePage : int;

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
	virtual void LoadingCompleted();
	virtual void ShowResourceError(bool doExit);

public:
	ParticleSystemID ParticleGetID(TodParticleSystem* theParticle);
	TodParticleSystem* ParticleGet(ParticleSystemID theParticleID);
	TodParticleSystem* ParticleTryToGet(ParticleSystemID theParticleID);
	void RemoveParticle(ParticleSystemID theParticleID);
	// ParticleGetID 对应整个粒子系统，以下接口分别用于发射器、单个粒子和附件。
	ParticleEmitterID ParticleEmitterGetID(TodParticleEmitter* theTodParticleEmitter);
	TodParticleEmitter* ParticleEmitterTryToGet(ParticleEmitterID theID);
	ParticleID TodParticleGetID(TodParticle* theTodParticle);
	TodParticle* TodParticleTryToGet(ParticleID theID);
	AttachmentID AttachmentGetID(Attachment* theAttachment);
	Attachment* AttachmentTryToGet(AttachmentID theID);
	Trail* AddTrail(int theRenderOrder, TrailType theTrailType);
	TrailID TrailGetID(Trail* theTrail);
	Trail* TrailTryToGet(TrailID theTrailID);
	void RemoveTrail(TrailID theTrailID);
	Reanimation* ReanimationGet(ReanimationID theReanimationID);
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
	bool IsAdventureMode();
	int GetCurrentChallengeIndex();
	ChallengeDefinition& GetCurrentChallengeDef();
	bool							IsFirstTimeAdventureMode();
	void 							KillGameSelector();
	int								LawnMessageBox(int theDialogId, const SexyChar* theHeaderName, const SexyChar* theLinesName, const SexyChar* theButton1Name, const SexyChar* theButton2Name, int theButtonMode);

public:
	LawnApp();  // 0x44EAA0
	virtual void UpdateFrames() override;  // 0x452650
	virtual void EnforceCursor() override;  // 0x455930
	virtual ~LawnApp();  // 0x44EDF0
	virtual void InitHook() override;  // 0x455CC0
	virtual void WriteToRegistry() override;  // 0x44F480
	virtual void ReadFromRegistry() override;  // 0x44F530
	virtual Sexy::Dialog* NewDialog(int theDialogId, bool isModal, const std_string_PVZ& theDialogHeader, const std_string_PVZ& theDialogLines, const std_string_PVZ& theDialogFooter, int theButtonMode) override;  // 0x451580
	virtual void PreDisplayHook() override;  // 0x4531D0
	virtual void URLOpenFailed(const std_string_PVZ& theURL) override;  // 0x452D80
	virtual void URLOpenSucceeded(const std_string_PVZ& theURL) override;  // 0x452EE0
	virtual bool OpenURL(const std_string_PVZ& theURL, bool shutdownOnOpen) override;  // 0x452F00
	virtual void Shutdown() override;  // 0x44F200
	virtual void HandleCmdLineParam(const std_string_PVZ& theParamName, const std_string_PVZ& theParamValue) override;  // 0x4522E0
	virtual void Start() override;  // 0x4522B0
	virtual void Init() override;  // 0x451880
	virtual bool ChangeDirHook(const char* theIntendedPath) override;  // 0x4522A0
	virtual void PlaySample(int theSoundNum) override;  // 0x4560C0
	virtual void SwitchScreenMode(bool wantWindowed, bool is3d, bool force) override;  // 0x4560E0
	virtual Sexy::Dialog* DoDialog(int theDialogId, bool isModal, const std_string_PVZ& theDialogHeader, const std_string_PVZ& theDialogLines, const std_string_PVZ& theDialogFooter, int theButtonMode) override;  // 0x450770
	virtual bool KillDialog(int theDialogId) override;  // 0x451800
	virtual void ModalOpen() override;  // 0x451780
	virtual void LostFocus() override;  // 0x44F460
	virtual bool DebugKeyDown(int theKey) override;  // 0x4522C0
	virtual void CloseRequestAsync() override;  // 0x453A70
	virtual bool UpdateApp() override;  // 0x453A50
	void KillBoard();  // 0x44F380
	static void CheckForUpdates();  // 0x44F400
	bool CanPauseNow();  // 0x44F410
	bool WriteCurrentUserConfig();  // 0x44F540
	void PreNewGame(GameMode theGameMode, bool theLookForSavedGame);  // 0x44F560
	void MakeNewBoard();  // 0x44F5F0
	void StartPlaying();  // 0x44F6B0
	bool SaveFileExists();  // 0x44F700，只检查当前玩家的冒险模式存档（GameMode 0）
	bool TryLoadGame();  // 0x44F7A0
	void NewGame();  // 0x44F890
	void ShowGameSelector();  // 0x44F8E0
	// 从主菜单或独立 Mod 界面切换。失败时保留原界面，返回 nullptr。
	MODLOADOR_API Sexy::Widget* ShowGameScene(GameScenes theScene);
	MODLOADOR_API Sexy::Widget* GetGameSceneWidget() const;
	MODLOADOR_API bool KillGameScene(bool theReturnToMenu = true);
	void ShowAwardScreen(AwardType theAwardType);  // 0x44FA20
	void KillAwardScreen();  // 0x44FAF0
	void ShowCreditScreen();  // 0x44FB30
	void KillCreditScreen();  // 0x44FBF0
	void ShowChallengeScreen(ChallengePage thePage);  // 0x44FC30
	void KillChallengeScreen();  // 0x44FD00
	StoreScreen* ShowStoreScreen();  // 0x44FD40
	void ShowSeedChooserScreen();  // 0x44FDC0
	void KillSeedChooserScreen();  // 0x44FE70
	void DoConfirmBackToMain();  // 0x44FF00
	void DoNewOptions(bool theFromGameSelector);  // 0x4500D0
	AlmanacDialog* DoAlmanacDialog(ZombieType theZombieType);  // 0x450180
	void DoContinueDialog();  // 0x450220
	void DoPauseDialog();  // 0x4502C0
	void DoUserDialog();  // 0x450880
	void FinishUserDialog(bool isYes);  // 0x450930
	void DoCreateUserDialog();  // 0x450A10
	void FinishCreateUserDialog(bool isYes);  // 0x450AC0
	void DoConfirmDeleteUserDialog(const std_string_PVZ& theName);  // 0x450E20
	void FinishConfirmDeleteUserDialog(bool isYes);  // 0x450F40
	void DoRenameUserDialog(std_string_PVZ& name);  // 0x451180
	void FinishRenameUserDialog(bool isYes);  // 0x451260
	void FinishNameError(int theId);  // 0x451490
	void FinishRestartConfirmDialog();  // 0x4514D0
	bool KillNewOptionsDialog();  // 0x451630
	bool KillAlmanacDialog();  // 0x4516C0
	bool NeedPauseGame();  // 0x4516F0
	bool UpdatePlayerProfileForFinishingLevel();  // 0x452310
	void CheckForGameEnd();  // 0x4524F0
	void LoadGroup(const char* theGroupName, int theGroupAveMsToLoad);  // 0x452740
	void LoadingThreadProc();  // 0x4528E0
	void FastLoad(GameMode theGameMode);  // 0x452C60
	void ConfirmQuit();  // 0x453040
	void ButtonDepress(int theId);  // 0x4531E0
	static std_string_PVZ GetStageString(int theLevel);  // 0x453670
	bool IsSurvivalMode();  // 0x4536D0
	static bool IsSurvivalNormal(GameMode theGameMode);
	static bool IsSurvivalHard(GameMode theGameMode);
	static bool IsSurvivalEndless(GameMode theGameMode);
	static bool IsEndlessScaryPotter(GameMode theGameMode);
	static bool IsEndlessIZombie(GameMode theGameMode);
	bool IsArtChallenge();
	bool IsNight();
	bool IsPuzzleMode();  // 0x4536F0
	bool IsChallengeMode();  // 0x453710
	bool IsContinuousChallenge();  // 0x453740
	bool IsSquirrelLevel();  // 0x4537B0
	bool IsIZombieLevel();  // 0x4537D0
	bool IsShovelLevel();  // 0x453820
	bool IsSlotMachineLevel();  // 0x453870
	bool IsWhackAZombieLevel();  // 0x453890
	bool IsLittleTroubleLevel();  // 0x4538C0
	bool IsScaryPotterLevel();  // 0x4538F0
	bool IsStormyNightLevel();  // 0x453920
	bool IsBungeeBlitzLevel();  // 0x453950
	bool IsMiniBossLevel();  // 0x453980
	bool IsFinalBossLevel();  // 0x4539D0
	bool IsChallengeWithoutSeedBank();  // 0x453A00
	static SeedType GetAwardSeedForLevel(int theLevel);  // 0x453A90
	int GetSeedsAvailable();  // 0x453AC0
	bool HasSeedType(SeedType theSeedType);  // 0x453B20
	bool SeedTypeAvailable(SeedType theSeedType);
	bool CanSpawnYetis();
	PottedPlant* GetPottedPlantByIndex(int thePottedPlantIndex);
	void RemoveReanimation(ReanimationID theReanimationID);  // 0x453CF0
	bool AdvanceCrazyDaveText();  // 0x453D20
	std_string_PVZ GetCrazyDaveText(int theMessageIndex);  // 0x453DC0
	bool CanShowAlmanac();  // 0x454070
	bool CanShowStore();  // 0x454090
	bool CanShowZenGarden();  // 0x4540C0
	bool HasBeatenChallenge(GameMode theGameMode);  // 0x454120
	void CrazyDaveEnter();  // 0x4541B0
	void CrazyDaveDie();  // 0x4542F0
	void CrazyDaveLeave();  // 0x454350
	void CrazyDaveTalkIndex(int theMessageIndex);  // 0x454430
	void CrazyDaveDoneHanding();  // 0x4544A0
	void CrazyDaveStopSound();  // 0x454520
	void CrazyDaveTalkMessage(const std_string_PVZ& theMessage);  // 0x454570
	void CrazyDaveStopTalking();  // 0x454ED0
	void UpdateCrazyDave();  // 0x455040
	void DrawCrazyDave(Sexy::Graphics* g);  // 0x4552F0
	int GetNumPreloadingTasks();  // 0x455670
	void PreloadForUser();  // 0x455720
	static std_string_PVZ Pluralize(int theCount, const char* theSingular, const char* thePlural);  // 0x455AA0
	int GetNumTrophies(ChallengePage thePage);  // 0x455BA0
	int TrophiesNeedForGoldSunflower();  // 0x455C20
	bool EarnedGoldTrophy();  // 0x455C50
	bool IsTrialStageLocked();  // 0x455C90
	static std_string_PVZ GetMoneyString(int theAmount);  // 0x455E10
	bool CanDoPinataMode();  // 0x456060
	bool CanDoDanceMode();  // 0x456080
	bool CanDoDaisyMode();  // 0x4560A0
};

enum FoleyType : int
{
	FOLEY_NONE = -1,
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

// LawnApp installs this table at 0x44E907. The count is an immediate in 1051.
constexpr int gLawnStringFormatCount = 12;
extern TodStringListFormat (&gLawnStringFormats)[gLawnStringFormatCount];  // 0x6A5010

bool LawnGetCloseRequest();  // 0x44E8A0

bool LawnHasUsedCheatKeys();  // 0x44E8C0

std_string_PVZ LawnGetCurrentLevelName();  // 0x455EE0
