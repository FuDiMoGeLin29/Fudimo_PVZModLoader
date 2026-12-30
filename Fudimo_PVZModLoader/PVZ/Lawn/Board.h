#pragma once
#include "../../ModInterface/Internal/PVZArray.h"
#include "../../ModInterface/Internal/SceneEffectTypes.h"
#include "../../ModInterface/Internal/CrazyDaveDialog.h"
#include "../PVZForward.h"
#include "Plant.h"
#include "Zombie.h"
#include "Projectile.h"
#include "Coin.h"
#include "LawnMower.h"
#include "GridItem.h"
#include "LawnCommon.h"
#include "../TodLib/DataArray.h"
#include "../SexyAppFramework/Rect.h"
#include "../SexyAppFramework/ButtonListener.h"

class ModGameObject;
class CursorObject;
class CursorPreview;
class GameButton;
class MessageWidget;
class SeedBank;
class ToolTipWidget;
class CutScene;
class Challenge;
class Reanimation;
class DataSync;
class TodParticleSystem;
namespace Sexy
{
	class ButtonWidget;
	class MTRand;
}
enum MessageStyle;
enum BoardResult;
enum CursorType : int;
enum ParticleEffect;

class Coin;
class GridItem;
class LawnMower;

constexpr int	MAX_ZOMBIES_IN_WAVE = 50;
constexpr int	MAX_ZOMBIE_WAVES = 100;
constexpr int	MAX_GRAVE_STONES = MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y;
constexpr int	MAX_POOL_GRID_SIZE = 10;
constexpr int	MAX_RENDER_ITEMS = 2048;
constexpr int	PROGRESS_METER_COUNTER = 150;

constexpr int	WIDE_BOARD_WIDTH = 800;
constexpr int	BOARD_OFFSET = 220;
constexpr int	BOARD_EDGE = -100;
constexpr int	BOARD_IMAGE_WIDTH_OFFSET = 1180;
constexpr int   BOARD_ICE_START = 800;
constexpr int   LAWN_XMIN = 40;
constexpr int   LAWN_YMIN = 80;
constexpr int   HIGH_GROUND_HEIGHT = 30;

/* #################################################################################################### */

struct LawnFPoint
{
	float							x;
	float							y;
};

/* #################################################################################################### */

enum GameObjectType
{
	OBJECT_TYPE_NONE,
	OBJECT_TYPE_PLANT,
	OBJECT_TYPE_PROJECTILE,
	OBJECT_TYPE_COIN,
	OBJECT_TYPE_SEEDPACKET,
	OBJECT_TYPE_SHOVEL,
	OBJECT_TYPE_WATERING_CAN,
	OBJECT_TYPE_FERTILIZER,
	OBJECT_TYPE_BUG_SPRAY,
	OBJECT_TYPE_PHONOGRAPH,
	OBJECT_TYPE_CHOCOLATE,
	OBJECT_TYPE_GLOVE,
	OBJECT_TYPE_MONEY_SIGN,
	OBJECT_TYPE_WHEELBARROW,
	OBJECT_TYPE_TREE_FOOD,
	OBJECT_TYPE_NEXT_GARDEN,
	OBJECT_TYPE_MENU_BUTTON,
	OBJECT_TYPE_STORE_BUTTON,
	OBJECT_TYPE_SLOT_MACHINE_HANDLE,
	OBJECT_TYPE_SCARY_POT,
	OBJECT_TYPE_STINKY,
	OBJECT_TYPE_TREE_OF_WISDOM
};

class HitResult
{
public:
	void* mObject;
	GameObjectType					mObjectType;
};

/* #################################################################################################### */

enum RenderObjectType
{
	RENDER_ITEM_COIN,
	RENDER_ITEM_PROJECTILE,
	RENDER_ITEM_ZOMBIE,
	RENDER_ITEM_ZOMBIE_SHADOW,
	RENDER_ITEM_ZOMBIE_BUNGEE_TARGET,
	RENDER_ITEM_PLANT,
	RENDER_ITEM_PLANT_OVERLAY,
	RENDER_ITEM_PLANT_MAGNET_ITEMS,
	RENDER_ITEM_CURSOR_PREVIEW,
	RENDER_ITEM_PARTICLE,
	RENDER_ITEM_REANIMATION,
	RENDER_ITEM_ICE,
	RENDER_ITEM_TOP_UI,
	RENDER_ITEM_FOG,
	RENDER_ITEM_STORM,
	RENDER_ITEM_BOTTOM_UI,
	RENDER_ITEM_BACKDROP,
	RENDER_ITEM_DOOR_MASK,
	RENDER_ITEM_COIN_BANK,
	RENDER_ITEM_PROJECTILE_SHADOW,
	RENDER_ITEM_MOWER,
	RENDER_ITEM_SCREEN_FADE,
	RENDER_ITEM_BOSS_PART,
	RENDER_ITEM_GRID_ITEM,
	RENDER_ITEM_GRID_ITEM_OVERLAY,
	RENDER_ITEM_TRAIL,
	RENDER_ITEM_MOD_OBJECT
};

class RenderItem
{
public:
	RenderObjectType				mRenderObjectType;
	int								mZPos;
	union
	{
		GameObject* mGameObject;
		unsigned int mModObjectID;
		unsigned int mModValue;
		Plant* mPlant;
		Zombie* mZombie;
		Coin* mCoin;
		Projectile* mProjectile;
		CursorPreview* mCursorPreview;
		TodParticleSystem* mParticleSytem;
		Trail* mTrail;
		Reanimation* mReanimation;
		GridItem* mGridItem;
		LawnMower* mMower;
		BossPart					mBossPart;
		int							mBoardGridY;
	};
};
//bool RenderItemSortFunc(const RenderItem& theItem1, const RenderItem& theItem2);

/* #################################################################################################### */

struct ZombiePicker
{
	int mZombieCount;
	int mZombiePoints;
	PVZArray::List<PVZArray::Member::ZombieTypeCount, int, NUM_ZOMBIE_TYPES> mZombieTypeCount;
	PVZArray::List<PVZArray::Member::AllWavesZombieTypeCount, int, NUM_ZOMBIE_TYPES> mAllWavesZombieTypeCount;

#ifndef MODLOADOR_EXPORTS
	// Mod 在栈上创建的对象只有原版大小，额外计数由加载器持有。原版 PickZombieWaves 已自行扩栈。
	ZombiePicker() { PVZArray::InitModZombiePicker(this, nullptr); }
	ZombiePicker(const ZombiePicker& other) : ZombiePicker() { *this = other; }
	ZombiePicker& operator=(const ZombiePicker& other)
	{
		if (this != &other) PVZArray::InitModZombiePicker(this, &other);
		return *this;
	}
	~ZombiePicker() { PVZArray::FreeModZombiePicker(this); }
#endif
};

//void								ZombiePickerInitForWave(ZombiePicker* theZombiePicker);
//void								ZombiePickerInit(ZombiePicker* theZombiePicker);

/* #################################################################################################### */

enum PlantingReason
{
	PLANTING_OK,
	PLANTING_NOT_HERE,
	PLANTING_ONLY_ON_GRAVES,
	PLANTING_ONLY_IN_POOL,
	PLANTING_ONLY_ON_GROUND,
	PLANTING_NEEDS_POT,
	PLANTING_NOT_ON_ART,
	PLANTING_NOT_PASSED_LINE,
	PLANTING_NEEDS_UPGRADE,
	PLANTING_NOT_ON_GRAVE,
	PLANTING_NOT_ON_CRATER,
	PLANTING_NOT_ON_WATER,
	PLANTING_NEEDS_GROUND,
	PLANTING_NEEDS_SLEEPING
};

enum PlantPriority
{
	TOPPLANT_EATING_ORDER,
	TOPPLANT_DIGGING_ORDER,
	TOPPLANT_BUNGEE_ORDER,
	TOPPLANT_CATAPULT_ORDER,
	TOPPLANT_ZEN_TOOL_ORDER,
	TOPPLANT_ANY,
	TOPPLANT_ONLY_NORMAL_POSITION,
	TOPPLANT_ONLY_FLYING,
	TOPPLANT_ONLY_PUMPKIN,
	TOPPLANT_ONLY_UNDER_PLANT
};

struct PlantsOnLawn
{
	Plant* mUnderPlant;
	Plant* mPumpkinPlant;
	Plant* mFlyingPlant;
	Plant* mNormalPlant;
};

/* #################################################################################################### */

struct BungeeDropGrid
{
	TodWeightedGridArray			mGridArray[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
	int								mGridArrayCount;
};

/* #################################################################################################### */

enum InGameButtons
{
	GAME_MENU_BUTTON,
	GAME_STORE_BUTTON
};

enum AdviceType
{
	ADVICE_NONE = -1,
	ADVICE_CLICK_ON_SUN,
	ADVICE_CLICKED_ON_SUN,
	ADVICE_CLICKED_ON_COIN,
	ADVICE_SEED_REFRESH,
	ADVICE_CANT_AFFORD_PLANT,
	ADVICE_PLANT_GRAVEBUSTERS_ON_GRAVES,
	ADVICE_PLANT_LILYPAD_ON_WATER,
	ADVICE_PLANT_TANGLEKELP_ON_WATER,
	ADVICE_PLANT_SEASHROOM_ON_WATER,
	ADVICE_PLANT_POTATOE_MINE_ON_LILY,
	ADVICE_PLANT_WRONG_ART_TYPE,
	ADVICE_PLANT_NEED_POT,
	ADVICE_PLANT_NOT_ON_GRAVE,
	ADVICE_PLANT_NOT_ON_CRATER,
	ADVICE_CANT_PLANT_THERE,
	ADVICE_PLANT_NOT_ON_WATER,
	ADVICE_PLANTING_NEEDS_GROUND,
	ADVICE_BEGHOULED_DRAG_TO_MATCH_3,
	ADVICE_BEGHOULED_MATCH_3,
	ADVICE_BEGHOULED_MATCH_4,
	ADVICE_BEGHOULED_SAVE_SUN,
	ADVICE_BEGHOULED_USE_CRATER_1,
	ADVICE_BEGHOULED_USE_CRATER_2,
	ADVICE_PLANT_NOT_PASSED_LINE,
	ADVICE_PLANT_ONLY_ON_REPEATERS,
	ADVICE_PLANT_ONLY_ON_MELONPULT,
	ADVICE_PLANT_ONLY_ON_SUNFLOWER,
	ADVICE_PLANT_ONLY_ON_SPIKEWEED,
	ADVICE_PLANT_ONLY_ON_KERNELPULT,
	ADVICE_PLANT_ONLY_ON_MAGNETSHROOM,
	ADVICE_PLANT_ONLY_ON_FUMESHROOM,
	ADVICE_PLANT_ONLY_ON_LILYPAD,
	ADVICE_PLANT_NEEDS_REPEATER,
	ADVICE_PLANT_NEEDS_MELONPULT,
	ADVICE_PLANT_NEEDS_SUNFLOWER,
	ADVICE_PLANT_NEEDS_SPIKEWEED,
	ADVICE_PLANT_NEEDS_KERNELPULT,
	ADVICE_PLANT_NEEDS_MAGNETSHROOM,
	ADVICE_PLANT_NEEDS_FUMESHROOM,
	ADVICE_PLANT_NEEDS_LILYPAD,
	ADVICE_SLOT_MACHINE_PULL,
	ADVICE_HUGE_WAVE,
	ADVICE_SHOVEL_REFRESH,
	ADVICE_PORTAL_RELOCATING,
	ADVICE_SLOT_MACHINE_COLLECT_SUN,
	ADVICE_DESTORY_POTS_TO_FINISIH_LEVEL,
	ADVICE_USE_SHOVEL_ON_POTS,
	ADVICE_ALMOST_THERE,
	ADVICE_ZOMBIQUARIUM_CLICK_TROPHY,
	ADVICE_ZOMBIQUARIUM_COLLECT_SUN,
	ADVICE_ZOMBIQUARIUM_CLICK_TO_FEED,
	ADVICE_ZOMBIQUARIUM_BUY_SNORKEL,
	ADVICE_I_ZOMBIE_PLANTS_NOT_REAL,
	ADVICE_I_ZOMBIE_NOT_PASSED_LINE,
	ADVICE_I_ZOMBIE_LEFT_OF_LINE,
	ADVICE_SLOT_MACHINE_SPIN_AGAIN,
	ADVICE_I_ZOMBIE_EAT_ALL_BRAINS,
	ADVICE_PEASHOOTER_DIED,
	ADVICE_STINKY_SLEEPING,
	ADVICE_BEGHOULED_NO_MOVES,
	ADVICE_PLANT_SUNFLOWER5,
	ADVICE_PLANTING_NEED_SLEEPING,
	ADVICE_CLICK_TO_CONTINUE,
	ADVICE_SURVIVE_FLAGS,
	ADVICE_UNLOCKED_MODE,
	ADVICE_NEED_WHEELBARROW,
	NUM_ADVICE_TYPES
};

enum BackgroundType
{
	BACKGROUND_1_DAY,
	BACKGROUND_2_NIGHT,
	BACKGROUND_3_POOL,
	BACKGROUND_4_FOG,
	BACKGROUND_5_ROOF,
	BACKGROUND_6_BOSS,
	BACKGROUND_MUSHROOM_GARDEN,
	BACKGROUND_GREENHOUSE,
	BACKGROUND_ZOMBIQUARIUM,
	BACKGROUND_TREEOFWISDOM,
	NUM_BACKGROUND_TYPES,
	BACKGROUND_CUSTOM = -2 // 仅用于 BackgroundSettings::mTerrain，不占用注册编号
};

enum DebugTextMode
{
	DEBUG_TEXT_NONE,
	DEBUG_TEXT_ZOMBIE_SPAWN,
	DEBUG_TEXT_MUSIC,
	DEBUG_TEXT_MEMORY,
	DEBUG_TEXT_COLLISION
};

enum GridSquareType
{
	GRIDSQUARE_NONE,
	GRIDSQUARE_GRASS,
	GRIDSQUARE_DIRT,
	GRIDSQUARE_POOL,
	GRIDSQUARE_HIGH_GROUND
};

enum PlantRowType
{
	PLANTROW_DIRT,
	PLANTROW_NORMAL,
	PLANTROW_POOL,
	PLANTROW_HIGH_GROUND
};

enum TutorialState
{
	TUTORIAL_OFF,
	TUTORIAL_LEVEL_1_PICK_UP_PEASHOOTER,
	TUTORIAL_LEVEL_1_PLANT_PEASHOOTER,
	TUTORIAL_LEVEL_1_REFRESH_PEASHOOTER,
	TUTORIAL_LEVEL_1_COMPLETED,
	TUTORIAL_LEVEL_2_PICK_UP_SUNFLOWER,
	TUTORIAL_LEVEL_2_PLANT_SUNFLOWER,
	TUTORIAL_LEVEL_2_REFRESH_SUNFLOWER,
	TUTORIAL_LEVEL_2_COMPLETED,
	TUTORIAL_MORESUN_PICK_UP_SUNFLOWER,
	TUTORIAL_MORESUN_PLANT_SUNFLOWER,
	TUTORIAL_MORESUN_REFRESH_SUNFLOWER,
	TUTORIAL_MORESUN_COMPLETED,
	TUTORIAL_SLOT_MACHINE_PULL,
	TUTORIAL_SLOT_MACHINE_COMPLETED,
	TUTORIAL_SHOVEL_PICKUP,
	TUTORIAL_SHOVEL_DIG,
	TUTORIAL_SHOVEL_KEEP_DIGGING,
	TUTORIAL_SHOVEL_COMPLETED,
	TUTORIAL_ZOMBIQUARIUM_BUY_SNORKEL,
	TUTORIAL_ZOMBIQUARIUM_BOUGHT_SNORKEL,
	TUTORIAL_ZOMBIQUARIUM_CLICK_TROPHY,
	TUTORIAL_ZEN_GARDEN_PICKUP_WATER,
	TUTORIAL_ZEN_GARDEN_WATER_PLANT,
	TUTORIAL_ZEN_GARDEN_KEEP_WATERING,
	TUTORIAL_ZEN_GARDEN_VISIT_STORE,
	TUTORIAL_ZEN_GARDEN_FERTILIZE_PLANTS,
	TUTORIAL_ZEN_GARDEN_COMPLETED,
	TUTORIAL_WHACK_A_ZOMBIE_BEFORE_PICK_SEED,
	TUTORIAL_WHACK_A_ZOMBIE_PICK_SEED,
	TUTORIAL_WHACK_A_ZOMBIE_COMPLETED
};

class Board : public Sexy::Widget, public Sexy::ButtonListener
{
//public:
//	uint8_t data[0x8C];
public:
	LawnApp* mApp;													//+0x8C
	DataArray<Zombie>				mZombies;												//+0x90
	DataArray<Plant>				mPlants;												//+0xAC
	DataArray<Projectile>			mProjectiles;											//+0xC8
	DataArray<Coin>					mCoins;													//+0xE4
	DataArray<LawnMower>			mLawnMowers;											//+0x100
	DataArray<GridItem>				mGridItems;												//+0x11C
	CursorObject* mCursorObject;											//+0x138
	CursorPreview* mCursorPreview;											//+0x13C
	MessageWidget* mAdvice;												//+0x140
	SeedBank* mSeedBank;												//+0x144
	GameButton* mMenuButton;											//+0x148
	GameButton* mStoreButton;											//+0x14C
	bool							mIgnoreMouseUp;											//+0x150
	ToolTipWidget* mToolTip;												//+0x154
	Sexy::Font* mDebugFont;												//+0x158
	CutScene* mCutScene;												//+0x15C
	Challenge* mChallenge;												//+0x160
	bool							mPaused;												//+0x164
	PVZArray::Grid<PVZArray::Member::GridSquareType, GridSquareType, MAX_GRID_SIZE_X, MAX_GRID_SIZE_Y> mGridSquareType;		//+0x168
	PVZArray::Grid<PVZArray::Member::GridCelLook, int, MAX_GRID_SIZE_X, MAX_GRID_SIZE_Y> mGridCelLook;			//+0x240
	PVZArray::Grid<PVZArray::Member::GridCelOffset, int[2], MAX_GRID_SIZE_X, MAX_GRID_SIZE_Y> mGridCelOffset;	//+0x318
	PVZArray::Grid<PVZArray::Member::GridCelFog, int, MAX_GRID_SIZE_X, MAX_GRID_SIZE_Y + 1> mGridCelFog;		//+0x4C8
	bool							mEnableGraveStones;										//+0x5C4
	int								mSpecialGraveStoneX;									//+0x5C8
	int								mSpecialGraveStoneY;									//+0x5CC
	float							mFogOffset;												//+0x5D0
	int								mFogBlownCountDown;										//+0x5D4
	PVZArray::List<PVZArray::Member::PlantRow, PlantRowType, MAX_GRID_SIZE_Y> mPlantRow;								//+0x5D8
	PVZArray::List<PVZArray::Member::WaveRowGotLawnMowered, int, MAX_GRID_SIZE_Y> mWaveRowGotLawnMowered;				//+0x5F0
	int								mBonusLawnMowersRemaining;								//+0x608
	PVZArray::List<PVZArray::Member::IceMinX, int, MAX_GRID_SIZE_Y> mIceMinX;								//+0x60C
	PVZArray::List<PVZArray::Member::IceTimer, int, MAX_GRID_SIZE_Y> mIceTimer;								//+0x624
	PVZArray::List<PVZArray::Member::IceParticleID, ParticleSystemID, MAX_GRID_SIZE_Y> mIceParticleID;						//+0x63C
	PVZArray::List<PVZArray::Member::RowPickingArray, TodSmoothArray, MAX_GRID_SIZE_Y> mRowPickingArray;						//+0x654
	ZombieType						mZombiesInWave[MAX_ZOMBIE_WAVES][MAX_ZOMBIES_IN_WAVE];	//+0x6B4
	PVZArray::List<PVZArray::Member::ZombieAllowed, bool, 100> mZombieAllowed;									//+0x54D4
	int								mSunCountDown;											//+0x5538
	int								mNumSunsFallen;											//+0x553C
	int								mShakeCounter;											//+0x5540
	int								mShakeAmountX;											//+0x5544
	int								mShakeAmountY;											//+0x5548
	BackgroundType					mBackground;											//+0x554C
	int								mLevel;													//+0x5550
	int								mSodPosition;											//+0x5554
	int								mPrevMouseX;											//+0x5558
	int								mPrevMouseY;											//+0x555C
	int								mSunMoney;												//+0x5560
	int								mNumWaves;												//+0x5564
	int								mMainCounter;											//+0x5568
	int								mEffectCounter;											//+0x556C
	int								mDrawCount;												//+0x5570
	int								mRiseFromGraveCounter;									//+0x5574
	int								mOutOfMoneyCounter;										//+0x5578
	int								mCurrentWave;											//+0x557C
	int								mTotalSpawnedWaves;										//+0x5580
	TutorialState					mTutorialState;											//+0x5584
	ParticleSystemID				mTutorialParticleID;									//+0x5588
	int								mTutorialTimer;											//+0x558C
	int								mLastBungeeWave;										//+0x5590
	int								mZombieHealthToNextWave;								//+0x5594
	int								mZombieHealthWaveStart;									//+0x5598
	int								mZombieCountDown;										//+0x559C
	int								mZombieCountDownStart;									//+0x55A0
	int								mHugeWaveCountDown;										//+0x55A4
	PVZArray::List<PVZArray::Member::HelpDisplayed, bool, NUM_ADVICE_TYPES> mHelpDisplayed;						//+0x55A8
	AdviceType						mHelpIndex;												//+0x55EC
	bool							mFinalBossKilled;										//+0x55F0
	bool							mShowShovel;											//+0x55F1
	int								mCoinBankFadeCount;										//+0x55F4
	DebugTextMode					mDebugTextMode;											//+0x55F8
	bool							mLevelComplete;											//+0x55FC
	int								mBoardFadeOutCounter;									//+0x5600
	int								mNextSurvivalStageCounter;								//+0x5604
	int								mScoreNextMowerCounter;									//+0x5608
	bool							mLevelAwardSpawned;										//+0x560C
	int								mProgressMeterWidth;									//+0x5610
	int								mFlagRaiseCounter;										//+0x5614
	int								mIceTrapCounter;										//+0x5618
	int								mBoardRandSeed;											//+0x561C
	ParticleSystemID				mPoolSparklyParticleID;									//+0x5620
	PVZArray::Grid<PVZArray::Member::FwooshID, ReanimationID, MAX_GRID_SIZE_Y, 12> mFwooshID;							//+0x5624
	int								mFwooshCountDown;										//+0x5744
	int								mTimeStopCounter;										//+0x5748
	bool							mDroppedFirstCoin;										//+0x574C
	int								mFinalWaveSoundCounter;									//+0x5750
	int								mCobCannonCursorDelayCounter;							//+0x5754
	int								mCobCannonMouseX;										//+0x5758
	int								mCobCannonMouseY;										//+0x575C
	bool							mKilledYeti;											//+0x5760
	bool							mMustacheMode;											//+0x5761
	bool							mSuperMowerMode;										//+0x5762
	bool							mFutureMode;											//+0x5763
	bool							mPinataMode;											//+0x5764
	bool							mDanceMode;												//+0x5765
	bool							mDaisyMode;												//+0x5766
	bool							mSukhbirMode;											//+0x5767
	BoardResult						mPrevBoardResult;										//+0x5768
	int								mTriggeredLawnMowers;									//+0x576C
	int								mPlayTimeActiveLevel;									//+0x5770
	int								mPlayTimeInactiveLevel;									//+0x5774
	int								mMaxSunPlants;											//+0x5778
	int								mStartDrawTime;											//+0x577C
	int								mIntervalDrawTime;										//+0x5780
	int								mIntervalDrawCountStart;								//+0x5784
	float							mMinFPS;												//+0x5788
	int								mPreloadTime;											//+0x578C
	int								mGameID;												//+0x5790
	int								mGravesCleared;											//+0x5794
	int								mPlantsEaten;											//+0x5798
	int								mPlantsShoveled;										//+0x579C
	int								mCoinsCollected;										//+0x57A0
	int								mDiamondsCollected;										//+0x57A4
	int								mPottedPlantsCollected;									//+0x57A8
	int								mChocolateCollected;									//+0x57AC

public:
	Board(LawnApp* theApp);
	~Board() override;
	using Sexy::Widget::MouseDown;
	using Sexy::Widget::MouseUp;
	void KeyChar(SexyChar theChar) override;
	void KeyDown(Sexy::KeyCode theKey) override;
	void MouseMove(int x, int y) override;
	void MouseDown(int x, int y, int theClickCount) override;
	void MouseUp(int x, int y, int theClickCount) override;
	void MouseDrag(int x, int y) override;
	void Draw(Sexy::Graphics* g) override;
	void Update() override;

	/// <summary>
	/// 在场地上创建掉落物，原版和新增类型使用同一入口。
	/// </summary>
	/// <param name="theX">起始位置的像素横坐标</param>
	/// <param name="theY">起始位置的像素纵坐标</param>
	/// <param name="theCoinType">掉落物类型</param>
	/// <param name="theCoinMotion">掉落物生成时的运动方式</param>
	Coin* AddCoin(int theX, int theY, CoinType theCoinType, CoinMotion theCoinMotion);
	Plant* AddPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType = SEED_NONE);
	bool IteratePlants(Plant*& thePlant);
	bool IterateZombies(Zombie*& theZombie);
	bool IterateProjectiles(Projectile*& theProjectile);
	bool IterateReanimations(Reanimation*& theReanimation);
	Zombie* ZombieTryToGet(ZombieID theZombieID);
	Zombie* ZombieGet(ZombieID theZombieID);
	Plant* PlantTryToGet(PlantID thePlantID);
	// 保存同一块 Board 内的对象 ID，跨帧再查。对象被回收后返回 nullptr。
	Projectile* ProjectileTryToGet(ProjectileID theProjectileID);
	Coin* CoinTryToGet(CoinID theCoinID);
	LawnMower* LawnMowerTryToGet(LawnMowerID theLawnMowerID);
	GridItem* GridItemTryToGet(GridItemID theGridItemID);
	/// <summary>
	/// 在指定行创建子弹。
	/// </summary>
	/// <param name="theX">起始位置的像素横坐标</param>
	/// <param name="theY">起始位置的像素纵坐标</param>
	/// <param name="theRenderOrder">子弹的绘制顺序</param>
	/// <param name="theRow">子弹所在行，从 0 开始</param>
	/// <param name="theProjectileType">原版或本次加载分配的子弹类型</param>
	Projectile* AddProjectile(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType);
	void KillAllZombiesInRadius(int theRow, int theX, int theY, int theRadius, int theRowRange, bool theBurn, int theDamageRangeFlags);
	int	PixelToGridX(int theX, int theY);
	int	PixelToGridY(int theX, int theY);
	/// <summary>
	/// 立即在指定行创建僵尸。
	/// </summary>
	/// <param name="theZombieType">原版或本次加载分配的僵尸类型</param>
	/// <param name="theRow">出怪行，从 0 开始</param>
	/// <param name="theFromWave">记录僵尸来源的波次或特殊标记，不控制生成时间</param>
	Zombie* AddZombieInRow(ZombieType theZombieType, int theRow, int theFromWave);
	Zombie* AddZombie(ZombieType theZombieType, int theFromWave);
	ZombieID						ZombieGetID(Zombie* theZombie);
	PlantID						    PlantGetID(Plant* thePlant);
	ProjectileID ProjectileGetID(Projectile* theProjectile);
	CoinID CoinGetID(Coin* theCoin);
	LawnMowerID LawnMowerGetID(LawnMower* theLawnMower);
	GridItemID GridItemGetID(GridItem* theGridItem);
	void GetPlantsOnLawn(int theGridX, int theGridY, PlantsOnLawn* thePlantOnLawn);
	Plant* GetTopPlantAt(int theGridX, int theGridY, PlantPriority thePriority = TOPPLANT_ANY);
	float GetPosYBasedOnRow(float thePosX, int theRow);
	int GridToPixelX(int theGridX, int theGridY);
	int GridToPixelY(int theGridX, int theGridY);
	void ShakeBoard(int theShakeAmountX, int theShakeAmountY);
	static int MakeRenderOrder(RenderLayer theRenderLayer, int theRow, int theLayerOffset);
	GridItem* GetGridItemAt(GridItemType theGridItemType, int theGridX, int theGridY);  // 0x408E40
	GridItem* GetCraterAt(int theGridX, int theGridY);
	GridItem* GetGraveStoneAt(int theGridX, int theGridY);
	GridItem* GetLadderAt(int theGridX, int theGridY);
	GridItem* GetScaryPotAt(int theGridX, int theGridY);
	GridItem* GetSquirrelAt(int theGridX, int theGridY);
	GridItem* GetZenToolAt(int theGridX, int theGridY);
	bool StageHasPool();
	bool StageHas6Rows();
	Plant* NewPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType);
	void PickUpTool(GameObjectType theGameObjectType);
	void ClearCursor();
	Plant* FindUmbrellaPlant(int theGridX, int theGridY);
	Plant* GetFlowerPotAt(int theGridX, int theGridY);
	void DrawUIBottom(Sexy::Graphics* g);
	void DrawUICoinBank(Sexy::Graphics* g);
	void ShowCoinBank(int theDuration = 1000);
	void DrawUITop(Sexy::Graphics* g);
	void DrawBackdrop(Sexy::Graphics* g);
	// 仅改变当前关卡的场景效果，随关卡存档按 ModId:TypeId 恢复。
	MODLOADOR_API PoolEffectType GetPoolEffectType() const;
	MODLOADOR_API bool SetPoolEffectType(PoolEffectType theType);
	MODLOADOR_API CutSceneType GetCutSceneType() const;
	MODLOADOR_API bool SetCutSceneType(CutSceneType theType);
	// 选卡、过场期间调用时排队到进入战斗。已有脚本运行时 Start 返回 false。
	MODLOADOR_API bool StartCrazyDaveDialog(CrazyDaveDialogType theType, int theStep = 0);
	MODLOADOR_API bool AdvanceCrazyDaveDialog();
	MODLOADOR_API bool StopCrazyDaveDialog();
	MODLOADOR_API CrazyDaveDialogType GetCrazyDaveDialogType() const;
	MODLOADOR_API int GetCrazyDaveDialogStep() const; // 空闲返回 -1

	void LoadBackgroundImages();
	GridItem* AddACrater(int theGridX, int theGridY);
	bool							TakeSunMoney(int theAmount);
	bool							CanTakeSunMoney(int theAmount);
	void DisposeBoard();
	bool AreEnemyZombiesOnScreen();
	int CountUntriggerLawnMowers();
	void TryToSaveGame();
	bool NeedSaveGame();
	GridItem* GetRake();
	bool CanAddGraveStoneAt(int theGridX, int theGridY);
	GridItem* AddAGraveStone(int theGridX, int theGridY);
	GridItem* AddALadder(int theGridX, int theGridY);
	void AddGraveStones(int theGridX, int theCount, Sexy::MTRand& theLevelRNG);
	int GetNumWavesPerFlag();
	bool IsFlagWave(int theWaveNumber);
	void PickZombieWaves();
	int GetLevelRandSeed();
	void InitZombieWavesForLevel(int theForLevel);
	void InitZombieWaves();
	void FreezeEffectsForCutscene(bool theFreeze);
	void InitSurvivalStage();
	void InitLevel();
	void ResetFPSStats();
	void PlaceRake();
	Reanimation* CreateRakeReanim(float theRakeX, float theRakeY, int theRenderOrder);
	void InitLawnMowers();
	bool ChooseSeedsOnCurrentLevel();
	void StartLevel();
	LawnMower* GetBottomLawnMower();
	LawnMower* FindLawnMowerInRow(int theRow);
	void UpdateLevelEndSequence();
	void CompleteEndLevelSequenceForSaving();
	void FadeOutLevel();
	void ClearAdviceImmediately();
	void ClearAdvice(AdviceType theHelpIndex);
	bool IsPlantInCursor();
	SeedType GetSeedTypeInCursor();
	void RefreshSeedPacketFromCursor();
	bool IsPoolSquare(int theGridX, int theGridY);
	void DoPlantingEffects(int theGridX, int theGridY, Plant* thePlant);
	Plant* GetPumpkinAt(int theGridX, int theGridY);
	int CountSunFlowers();
	int CountPlantByType(SeedType theSeedType);
	bool IsValidCobCannonSpot(int theGridX, int theGridY);
	bool HasValidCobCannonSpot();
	ZombieType GetIntroducedZombieType();
	bool RowCanHaveZombieType(int theRow, ZombieType theZombieType);
	int PickRowForNewZombie(ZombieType theZombieType);
	bool CanAddBobSled();
	void RemoveAllZombies();
	void RemoveZombiesForRepick();
	void RemoveCutsceneZombies();
	bool IsIceAt(int theGridX, int theGridY);
	PlantingReason CanPlantAt(int theGridX, int theGridY, SeedType theSeedType);
	void UpdateCursor();
	Zombie* ZombieHitTest(int theMouseX, int theMouseY);
	bool IsPlantInGoldWateringCanRange(int theMouseX, int theMouseY, Plant* thePlant);
	void HighlightPlantsForMouse(int theMouseX, int theMouseY);
	void UpdateMousePosition();
	void UpdateToolTip();
	void MouseDownCobcannonFire(int x, int y, int theClickCount);
	void MouseDownWithPlant(int x, int y, int theClickCount);
	Plant* ToolHitTestHelper(HitResult* theHitResult);
	Plant* ToolHitTest(int theX, int theY);
	void TutorialArrowRemove();
	void MouseDownWithTool(int x, int y, int theClickCount, CursorType theCursorType);
	Plant* SpecialPlantHitTest(int x, int y);
	bool CanInteractWithBoardButtons();
	void Pause(bool thePause);
	int GetGraveStonesCount();  // 0x412850
	void PickSpecialGraveStone();
	void SpawnZombiesFromPool();
	void BungeeDropZombie(BungeeDropGrid* theBungeeDropGrid, ZombieType theZombieType);
	void SpawnZombiesFromSky();
	void SpawnZombiesFromGraves();
	void SpawnZombieWave();
	void UpdateGameObjects();
	void StopAllZombieSounds();
	void SurvivalSaveScore();
	void PuzzleSaveStreak();
	void ZombiesWon(Zombie* theZombie);
	bool IsFinalScaryPotterStage();
	bool IsFinalSurvivalStage();
	bool IsSurvivalStageWithRepick();
	bool IsLastStandStageWithRepick();
	bool IsLastStandFinalStage();
	bool HasLevelAwardDropped();
	void UpdateSunSpawning();
	void NextWaveComing();
	void UpdateZombieSpawning();
	void UpdateIce();
	void UpdateProgressMeter();
	void UpdateTutorial();
	void SetTutorialState(TutorialState theTutorialState);
	void UpdateGame();
	void UpdateLayers();
	bool RowCanHaveZombies(int theRow);
	void AddBossRenderItem(RenderItem* theRenderList, int& theCurRenderItem, Zombie* theBossZombie);
	void DrawGameObjects(Sexy::Graphics* g);
	bool HasProgressMeter();
	bool ProgressMeterHasFlags();
	void DrawProgressMeter(Sexy::Graphics* g);
	void DrawHouseDoorBottom(Sexy::Graphics* g);
	void DrawHouseDoorTop(Sexy::Graphics* g);
	void DrawLevel(Sexy::Graphics* g);
	void DrawZenWheelBarrowButton(Sexy::Graphics* g, int theOffsetY);
	void DrawZenButtons(Sexy::Graphics* g);
	void DrawShovel(Sexy::Graphics* g);
	void DrawDebugText(Sexy::Graphics* g);
	void DrawDebugObjectRects(Sexy::Graphics* g);
	void DrawFadeOut(Sexy::Graphics* g);
	void DrawTopRightUI(Sexy::Graphics* g);
	void ClearFogAroundPlant(Plant* thePlant, int theSize);
	void UpdateFog();
	void DrawFog(Sexy::Graphics* g);
	bool IsScaryPotterDaveTalking();
	void SetMustacheMode(bool theEnableMustache);
	void SetFutureMode(bool theEnableFuture);
	void SetPinataMode(bool theEnablePinata);
	void SetDanceMode(bool theEnableDance);
	void SetSuperMowerMode(bool theEnableSuperMower);
	void SetDaisyMode(bool theEnableDaisy);
	void SetSukhbirMode(bool theEnableSukhbir);
	void DoTypingCheck(Sexy::KeyCode theKey);
	void AddSunMoney(int theAmount);
	int CountSunBeingCollected();
	int CountCoinsBeingCollected();
	void ProcessDeleteQueue();
	bool HasConveyorBeltSeedBank();
	int GetNumSeedsInBank();
	bool StageIsNight();
	bool StageHasGraveStones();
	bool StageHasRoof();
	bool StageHasZombieWalkInFromRight();
	bool StageHasFog();
	int LeftFogColumn();
	int GetSeedPacketPositionX(int theIndex);
	int GetSeedBankExtraWidth();
	int PlantingPixelToGridX(int theX, int theY, SeedType theSeedType);
	int PlantingPixelToGridY(int theX, int theY, SeedType theSeedType);
	void OffsetYForPlanting(int& theY, SeedType theSeedType);
	int PixelToGridXKeepOnBoard(int theX, int theY);
	int PixelToGridYKeepOnBoard(int theX, int theY);
	bool IterateCoins(Coin*& theCoin);
	bool IterateLawnMowers(LawnMower*& theLawnMower);
	unsigned int SeedNotRecommendedForLevel(SeedType theSeedType);
	int CountCoinByType(CoinType theCoinType);
	void DropLootPiece(int thePosX, int thePosY, int theDropFactor);
	bool CanDropLoot();
	bool BungeeIsTargetingCell(int theGridX, int theGridY);
	Zombie* GetBossZombie();
	Zombie* GetWinningZombie();
	void DoFwoosh(int theRow);
	void UpdateFwoosh();
	void UpdateGridItems();
	bool PlantingRequirementsMet(SeedType theSeedType);
	int GetNumWavesPerSurvivalStage();
	void RemoveParticleByType(ParticleEffect theEffectType);
	bool PlantUsesAcceleratedPricing(SeedType theSeedType);
	int GetCurrentPlantCost(SeedType theSeedType, SeedType theImitaterType);
	bool CanUseGameObject(GameObjectType theGameObject);

public:
	int CountZombiesOnScreen();  // 0x408B60
	int CountZombieByType(ZombieType theZombieType);
	bool LoadGame(const std_string_PVZ& theFileName);  // 0x408DE0
	void SaveGame(const std_string_PVZ& theFileName);
	void PutZombieInWave(ZombieType theZombieType, int theWaveNumber, ZombiePicker* theZombiePicker);  // 0x409240
	void PutInMissingZombies(int theWaveNumber, ZombiePicker* theZombiePicker);  // 0x409290
	void PickBackground();  // 0x40A550
	Sexy::Rect GetShovelButtonRect();  // 0x40AE70
	Sexy::Rect& GetZenButtonRect(GameObjectType theObjectType, Sexy::Rect& theRect);  // 0x40AF00
	// 使用已注册的提示文本及样式。默认每局只出现一次。
	MODLOADOR_API bool DisplayAdvice(AdviceType theHelpIndex, bool theAgain = false);
	void DisplayAdviceAgain(const std_string_PVZ& theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex);  // 0x40CA10
	void DisplayAdvice(const std_string_PVZ& theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex);
	int CountEmptyPotsOrLilies(SeedType theSeedType);  // 0x40D430
	bool IsValidCobCannonSpotHelper(int theGridX, int theGridY);  // 0x40D4F0
	static bool CanZombieSpawnOnLevel(ZombieType theZombieType, int theLevel);  // 0x40D660
	bool IsZombieWaveDistributionOk();
	static bool IsZombieTypePoolOnly(ZombieType theZombieType);
	static bool IsZombieTypeSpawnedOnly(ZombieType theZombieType);
	ZombieType PickGraveRisingZombieType();  // 0x40D770
	ZombieType PickZombieType(int theZombiePoints, int theWaveIndex, ZombiePicker* theZombiePicker);  // 0x40D8A0
	TodParticleSystem* TutorialArrowShow(int x, int y);  // 0x410FA0
	bool MouseHitTestPlant(int x, int y, HitResult* theHitResult);  // 0x411470
	bool MouseHitTest(int x, int y, HitResult* theHitResult);  // 0x411730
	static void SetupBungeeDrop(BungeeDropGrid* theBungeeDropGrid);  // 0x412A90
	int TotalZombiesHealthInWave(int theWaveIndex);  // 0x412E30
	int NumberZombiesInWave(int theWaveIndex);
	int GetSurvivalFlagsCompleted();  // 0x413260
	void DrawIce(Sexy::Graphics* g, int theRow);  // 0x416140
	int GetIceZPos(int theRow);
	// Mod 新增的独立场上对象。与原版的场上对象共用 Board 坐标、层次和生命周期。
	MODLOADOR_API ModGameObject* AddGameObject(GameObjectType theType, int theX, int theY, int theRow = -1);
	MODLOADOR_API bool IterateGameObjects(ModGameObject*& theObject);
	MODLOADOR_API ModGameObject* GameObjectTryToGet(unsigned int theID);
	MODLOADOR_API unsigned int GameObjectGetID(const ModGameObject* theObject);
	bool IterateGridItems(GridItem*& theGridItem);  // 0x41CAD0
	bool IterateParticleSystems(TodParticleSystem*& theParticle);  // 0x41CB30
	void KillAllPlantsInRadius(int theX, int theY);  // 0x41CBF0
};

int GetRectOverlap(const Sexy::Rect& rect1, const Sexy::Rect& rect2);
bool GetCircleRectOverlap(int theCircleX, int theCircleY, int theRadius, const Sexy::Rect& theRect);

void ZombiePickerInitForWave(ZombiePicker* theZombiePicker);  // 0x4090F0

void ZombiePickerInit(ZombiePicker* theZombiePicker);  // 0x409170

bool RenderItemSortFunc(const RenderItem& theItem1, const RenderItem& theItem2);  // 0x416690
