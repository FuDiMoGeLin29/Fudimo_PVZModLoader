// Mod.cpp : 定义 DLL 的导出函数。
//

#include "pch.h"
#include "framework.h"
#include "Mod.h"
#include "Config.h"
#include <stdio.h>
#include "GameNewOperator.h"
#include"ModInterface/ModInterfaceIncludes.h"
#include "PVZ/PVZ.h"
#include "PtrAPI.h"
#include <Windows.h>
#pragma comment(lib, "user32.lib")
#include <cmath>
#include <corecrt_math_defines.h>
//// 这是导出变量的一个示例
//MOD_API int nMod=0;
//
//// 这是导出函数的一个示例。
//MOD_API int fnMod(void)
//{
//    return 0;
//}
//
//// 这是已导出类的构造函数。
//CMod::CMod()
//{
//    return;
//}

// 编辑 ModMetadata.xml，构建时同时生成导出数据和启动器的 FudimoMod.ini。
#include "ModMetadata.generated.h"

MOD_API const char* ModId()
{
	return ModMetadata::ModId;
}

MOD_API const char* ModName()
{
	return ModMetadata::ModName;
}

MOD_API const char* ModDescription()
{
	return ModMetadata::ModDescription;
}

MOD_API const char* ModAuthor()
{
	return ModMetadata::ModAuthor;
}

MOD_API const char* ModVersion()
{
	return ModMetadata::ModVersion;
}

MOD_API void DependModIds(const char*** outIds, int* outCount)
{
	*outIds = ModMetadata::DependModIds;
	*outCount = ModMetadata::DependModCount;
}

int gNewProjectileStartType = -1;

int gNewReaimationStartType = -1;

int gNewPlantStartType = -1;
int gNewLawnMowerStartType = -1;
int gNewCoinStartType = -1;
int gNewGridItemStartType = -1;
int gNewBackgroundStartType = -1;

IObjectRegistry* gObjectRegistry = nullptr;

Sexy::Image* IMAGE_XIAOHUI = nullptr;

IModInformation* gIModInformation = nullptr;

class MyNewProjectile : public INewProjectile
{
public:
	const char* GetTypeId() override { return "TestProjectile"; }
	ProjectileDefinition GetProjectileDef() override
	{
		return { (ProjectileType)gNewProjectileStartType,0,114514 };
	}
	Sexy::Image* GetProjectileImage(Projectile* theProjectile, IExtraClass* theIExtraClass) override
	{
		return *(Sexy::Image**)0x6A77E4;
	}
	void Initialize(Projectile* theProjectile, IExtraClass* theIExtraClass) override
	{
		theProjectile->mRotationSpeed = 0.1f;
	}
	void Update(Projectile* theProjectile, IExtraClass* theIExtraClass) override
	{
		Board* board = theProjectile->mBoard;
		Projectile* aAddedProjectile = board->AddProjectile(theProjectile->mX, theProjectile->mY, theProjectile->mRenderOrder, theProjectile->mRow, PROJECTILE_PEA);
		aAddedProjectile->mMotionType = MOTION_STAR;
		aAddedProjectile->mDamageRangeFlags = 0xB;
		aAddedProjectile->mVelX = cos(theProjectile->mRotation) * 2.0f;
		aAddedProjectile->mVelY = -sin(theProjectile->mRotation) * 2.0f;
		//aAddedProjectile->mRotationSpeed =  2 * M_PI / 180.0f;
	}
	void OverrideColor(Projectile* theProjectile, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) override
	{
		theColorOverride.mFilterEffect = FILTER_EFFECT_WASHED_OUT;
	}
};

struct MyProjectileExtraClass
{
	float mDrawMoneyAngle;
};

class MyProjectileEvent : public IProjectileEvent
{
private:
	static MyProjectileExtraClass* GetExtraClass(Projectile* theProjectile, IExtraClass* theIExtraClass)
	{
		return (MyProjectileExtraClass*)theIExtraClass->getProjectileExtraClassPointer(theProjectile, ModId());
	}

public:
	virtual int getProjectileType() override
	{
		return PROJECTILE_PEA;
	}

	virtual void Initialize(Projectile* theProjectile, IExtraClass* theIExtraClass) override
	{
		MyProjectileExtraClass* aData = GetExtraClass(theProjectile, theIExtraClass);
		if (aData != nullptr)
		{
			aData->mDrawMoneyAngle = 0.0f;
		}
	}

	virtual void Update(Projectile* theProjectile, IExtraClass* theIExtraClass) override
	{
		MyProjectileExtraClass* aData = GetExtraClass(theProjectile, theIExtraClass);
		if (aData != nullptr)
		{
			aData->mDrawMoneyAngle += 0.1f;
		}
	}

	virtual void Draw(Projectile* theProjectile, IExtraClass* theIExtraClass, Sexy::Graphics* g) override
	{
		MyProjectileExtraClass* aData = GetExtraClass(theProjectile, theIExtraClass);
		if (aData == nullptr)
		{
			return;
		}
		for (size_t i = 0; i < 3; i++)
		{
			float aX = theProjectile->mWidth * 0.25f + cos(aData->mDrawMoneyAngle + i * 2 * M_PI / 3) * 30;
			float aY = theProjectile->mHeight * 0.25f + -sin(aData->mDrawMoneyAngle + i * 2 * M_PI / 3) * 30;
			TodDrawImageScaledF(g, *(Sexy::Image**)0x6A77E4, aX, aY, 0.1f, 0.1f);
		}
	}
};

class MyReanimation :public INewReanimation
{
public:
	// 存档用这个固定标识找到 TestPlant，即使其他 Mod 改变了它的动画编号。
	const char* GetReanimationId() override { return "TestPlant"; }
	ReanimationParams GetReanimationParams() override
	{
		return { (ReanimationType)gNewReaimationStartType,"reanim\\test.reanim",0 };
	}
};

class MyPlant : public INewPlant
{
public:
	const char* GetTypeId() override { return "TestPlant"; }
	PlantDefinition GetPlantDef() override
	{
		return { (SeedType)gNewPlantStartType,nullptr, (ReanimationType)gNewReaimationStartType,0,100,750,PlantSubClass::SUBCLASS_SHOOTER,150,"TEST" };
	}
	ProjectileType GetFireProjectileType(Plant* thePlant, IExtraClass* theIExtraClass) override
	{
        return PROJECTILE_COBBIG;
	}
};

class MyNewZombie : public INewZombie
{
private:
	int mNumber;
	char mName[32];

public:
	const char* GetTypeId() override { return mNumber == TEST_ZOMBIE_COUNT ? "WaveZombie" : mName; }
	explicit MyNewZombie(int theNumber) : mNumber(theNumber)
	{
		sprintf_s(mName, "Test Zombie %03d", mNumber);
	}
	ZombieDefinition GetZombieDefinition() override
	{
		//只有最后一种参与原版出怪，其余用于测试图鉴和出怪表扩容。
		bool aCanSpawn = mNumber == TEST_ZOMBIE_COUNT;
		ZombieType aTypes[] = { ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE, ZOMBIE_PAIL };
		ZombieType aType = aCanSpawn ? ZOMBIE_NORMAL : aTypes[(mNumber - 1) % 3];
		ZombieDefinition aDef = ::GetZombieDefinition(aType);
		aDef.mStartingLevel = aCanSpawn ? 1 : 999;
		aDef.mFirstAllowedWave = 1;
		aDef.mPickWeight = aCanSpawn ? 1000 : 0;
		aDef.mZombieName = mName;
		return aDef;
	}
	bool IsShownInAlmanac() override
	{
		//隐藏中间的一种，检查翻页和选中时有没有把图鉴下标当成类型。
		return mNumber != 2 || mNumber == TEST_ZOMBIE_COUNT;
	}
	void Initialize(Zombie* theZombie, IExtraClass* theIExtraClass) override
	{
		theZombie->mBodyHealth = theZombie->mBodyMaxHealth = 500;
	}
	void Draw(Zombie* theZombie, IExtraClass* theIExtraClass, Sexy::Graphics* g) override
	{
		if (theZombie->mBodyHealth > 0)
		{
			g->SetColor(Sexy::Color(20, 50, 60));
			g->FillRect(34, -9, 52, 7);
			g->SetColor(Sexy::Color(40, 230, 255));
			g->FillRect(35, -8, theZombie->mBodyHealth * 50 / theZombie->mBodyMaxHealth, 5);
		}
	}
};

class MyNewLawnMower : public INewLawnMower
{
public:
	const char* GetTypeId() override { return "TestMower"; }
	void StartMower(LawnMower* theLawnMower, IExtraClass* theIExtraClass) override
	{
		//启动时在原地留下一枚可拾取的测试掉落物。
		Board* aBoard = theLawnMower->mBoard;
		if (aBoard->mCoins.CanAlloc())
		{
			aBoard->AddCoin((int)theLawnMower->mPosX + 10, (int)theLawnMower->mPosY,
				(CoinType)gNewCoinStartType, COIN_MOTION_COIN);
		}
	}
	void Draw(LawnMower* theLawnMower, IExtraClass* theIExtraClass, Sexy::Graphics* g) override
	{
		g->SetColor(Sexy::Color(40, 230, 255));
		g->FillRect((int)theLawnMower->mPosX, (int)(theLawnMower->mPosY - theLawnMower->mAltitude) - 8, 48, 5);
	}
};

class MyNewCoin : public INewCoin
{
public:
	const char* GetTypeId() override { return "TestCoin"; }
	void Draw(Coin* theCoin, IExtraClass* theIExtraClass, Sexy::Graphics* g) override
	{
		int x = (int)theCoin->mPosX + theCoin->mWidth / 2;
		int y = (int)theCoin->mPosY + theCoin->mHeight / 2;
		g->SetColor(Sexy::Color(30, 90, 125));
		g->FillRect(x - 18, y - 18, 36, 36);
		g->SetColor(Sexy::Color(255, 225, 50));
		g->FillRect(x - 12, y - 4, 24, 8);
		g->FillRect(x - 4, y - 12, 8, 24);
	}
	void Collect(Coin* theCoin, IExtraClass* theIExtraClass) override
	{
		Board* aBoard = theCoin->mBoard;
		if (aBoard != nullptr && aBoard->mSunMoney < 9990)
		{
			aBoard->mSunMoney += 50;
			if (aBoard->mSunMoney > 9990)
			{
				aBoard->mSunMoney = 9990;
			}
		}
	}
};

struct MyGridItemExtraClass
{
	int mTimeLeft;
};

class MyNewGridItem : public INewGridItem
{
private:
	static constexpr int LIFE_TIME = 600;

public:
	const char* GetTypeId() override { return "TestGridItem"; }
	void Initialize(GridItem* theGridItem, IExtraClass* theIExtraClass) override
	{
		MyGridItemExtraClass* aData = (MyGridItemExtraClass*)theIExtraClass->getGridItemExtraClassPointer(theGridItem);
		if (aData != nullptr)
		{
			aData->mTimeLeft = LIFE_TIME;
		}
	}
	void Update(GridItem* theGridItem, IExtraClass* theIExtraClass) override
	{
		MyGridItemExtraClass* aData = (MyGridItemExtraClass*)theIExtraClass->getGridItemExtraClassPointer(theGridItem);
		if (aData == nullptr || --aData->mTimeLeft <= 0)
		{
			theGridItem->GridItemDie();
		}
	}
	void Draw(GridItem* theGridItem, IExtraClass* theIExtraClass, Sexy::Graphics* g) override
	{
		MyGridItemExtraClass* aData = (MyGridItemExtraClass*)theIExtraClass->getGridItemExtraClassPointer(theGridItem);
		if (aData == nullptr)
		{
			return;
		}
		int x = (int)theGridItem->mPosX + 10;
		int y = (int)theGridItem->mPosY + 68;
		g->SetColor(Sexy::Color(20, 50, 60));
		g->FillRect(x - 2, y - 2, 64, 10);
		g->SetColor(Sexy::Color(80, 255, 100));
		g->FillRect(x, y, 60 * aData->mTimeLeft / LIFE_TIME, 6);
	}
};

class MySpecialSeedCard : public INewSpecialSeedCard
{
public:
	const char* GetTypeId() override { return "TestSpecialCard"; }
	NewSpecialSeedCardDefinition GetCardDef() override
	{
		LawnApp* aLawnApp = ReadPtr(LawnApp*, 0x6A9EC0);
		NewSpecialSeedCardDefinition aReturn;
		aReturn.mRefreshTime = 0;
		aReturn.mSunMoney = 0;
		aReturn.mName = "小推车";
		aReturn.mTooltip = "启动测试小推车，拾取加号获得50阳光";
		if (aLawnApp->mReanimatorCache->mLawnMowers[LawnMowerType::LAWNMOWER_LAWN] == nullptr)
		{
			aLawnApp->mReanimatorCache->mLawnMowers[LawnMowerType::LAWNMOWER_LAWN] = ReanimatorCache::MakeCachedMowerFrame(LawnMowerType::LAWNMOWER_LAWN);
		}
		aReturn.mImage = aLawnApp->mReanimatorCache->mLawnMowers[LawnMowerType::LAWNMOWER_LAWN];
		aReturn.mImageOffset = Sexy::SexyVector2(-14, 42);
		aReturn.mImageScale = Sexy::SexyVector2(1, 1);
		return aReturn;
	}
	bool OnPlanting(Board* theBoard, int theGridX, int theGridY) override
	{
		if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y ||
			!theBoard->mLawnMowers.CanAlloc() || !theBoard->mGridItems.CanAlloc())
		{
			return false;
		}
		// 小推车按行初始化，再把起点移到玩家选中的列。场地物品直接使用格子坐标。
		LawnMower* aMower = theBoard->mLawnMowers.DataArrayAlloc();
		aMower->LawnMowerInitialize(theGridY, (LawnMowerType)gNewLawnMowerStartType);
		aMower->mPosX = (float)theBoard->GridToPixelX(theGridX, theGridY);
		GridItem* aItem = theBoard->mGridItems.DataArrayAlloc();
		aItem->GridItemInitialize(theGridX, theGridY, (GridItemType)gNewGridItemStartType);
		// 两个对象都初始化完毕后再启动小推车，触发 MyNewLawnMower::StartMower 中的掉落逻辑。
		aMower->StartMower();
		return true;
	}
};

class MyMiniGame : public INewMiniGame
{
private:
	int mZombieType;
	int mZombies[3];
	int mSeeds[4] = { SEED_SUNFLOWER, SEED_PEASHOOTER, SEED_WALLNUT, SEED_CHERRYBOMB };

public:
	explicit MyMiniGame(int theZombieType) : mZombieType(theZombieType),
		mZombies{ ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE, theZombieType } {}

	MiniGameDefinition GetMiniGameDefinition() override
	{
		MiniGameDefinition aDef = {};
		aDef.mName = "守住左三列";
		aDef.mIconIndex = 4;
		aDef.mBackground = BACKGROUND_1_DAY;
		aDef.mStartingSun = 500;
		aDef.mConveyorBelt = 0;
		aDef.mSeedTypes = mSeeds;
		aDef.mSeedCount = 4;
		aDef.mZombieTypes = mZombies;
		aDef.mZombieTypeCount = 3;
		aDef.mWaveCount = 10;
		return aDef;
	}
	const char* GetLevelId() override { return "LeftThree"; }
	void GetLevelSettings(MiniGameSettings& theSettings) override
	{
		theSettings.mFirstWaveDelay = 800;
		theSettings.mWavesPerFlag = 5;
		theSettings.mShowShovel = 1;
		theSettings.mMusicTune = 10;
	}
	bool CanPlantAt(Board* theBoard, int theGridX, int theGridY, SeedType theType) override
	{
		return theGridX < 3;
	}
	void PickZombieWave(Board* theBoard, int theWave, MiniGameWave& theZombies) override
	{
		if (theWave == 4 || theWave == 9)
		{
			theZombies.Clear();
			theZombies.Add(ZOMBIE_FLAG);
			theZombies.Add((ZombieType)mZombieType, theWave == 4 ? 3 : 6);
		}
	}
	void OnWave(Board* theBoard, int theWave) override
	{
		if ((theWave == 4 || theWave == 9) && theBoard->mCoins.CanAlloc())
		{
			theBoard->AddCoin(200, 160, (CoinType)gNewCoinStartType, COIN_MOTION_COIN);
		}
	}
};

class MyConveyorGame : public INewMiniGame
{
public:
	MiniGameDefinition GetMiniGameDefinition() override
	{
		static const int aSeeds[] = { SEED_PEASHOOTER, SEED_SNOWPEA, SEED_WALLNUT, SEED_REPEATER, SEED_CHERRYBOMB };
		static const int aZombies[] = { ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE, ZOMBIE_PAIL };
		MiniGameDefinition aDef = {};
		aDef.mName = "夜间传送带";
		aDef.mIconIndex = 8;
		aDef.mBackground = BACKGROUND_2_NIGHT;
		aDef.mStartingSun = 0;
		aDef.mConveyorBelt = 1;
		aDef.mSeedTypes = aSeeds;
		aDef.mSeedCount = 5;
		aDef.mZombieTypes = aZombies;
		aDef.mZombieTypeCount = 3;
		aDef.mWaveCount = 15;
		aDef.mFlags = MINIGAME_NO_SUN;
		return aDef;
	}
	const char* GetLevelId() override { return "NightBelt"; }
	void GetLevelSettings(MiniGameSettings& theSettings) override
	{
		theSettings.mGraveStones = 0;
		theSettings.mMusicTune = 11;
	}
	SeedType PickConveyorSeed(Board* theBoard, SeedType theSeed, int& theNextDelay) override
	{
		theNextDelay = theBoard->mCurrentWave < 5 ? 2500 : 1600;
		return theSeed;
	}
};

class MySurvivalGame : public INewMiniGame, public IMiniGameSave
{
private:
	int mTicks = 0;
	int mZombieType;

public:
	explicit MySurvivalGame(int theZombieType) : mZombieType(theZombieType) {}
	MiniGameDefinition GetMiniGameDefinition() override
	{
		static const int aSeeds[] = { SEED_PEASHOOTER, SEED_SNOWPEA, SEED_CHOMPER, SEED_WALLNUT, SEED_SQUASH };
		MiniGameDefinition aDef = {};
		aDef.mName = "坚守六十秒";
		aDef.mIconIndex = 12;
		aDef.mBackground = BACKGROUND_1_DAY;
		aDef.mStartingSun = 1500;
		aDef.mConveyorBelt = 0;
		aDef.mSeedTypes = aSeeds;
		aDef.mSeedCount = 5;
		aDef.mFlags = MINIGAME_MANUAL_SPAWN | MINIGAME_NO_MOWERS;
		return aDef;
	}
	const char* GetLevelId() override { return "Hold60"; }
	IMiniGameSave* GetMiniGameSave() override { return this; }
	int GetSaveVersion() override { return 1; }

	//只存玩法进度。僵尸类型使用本次注册得到的 mZombieType。
	void SavingData(uint8_t*& theData, int& theSize, Board*, IExtraClass*) override
	{
		theSize = sizeof(mTicks);
		theData = new uint8_t[theSize];
		memcpy(theData, &mTicks, theSize);
	}
	void SavingDataFree(uint8_t* theData) override
	{
		delete[] theData;
	}
	void ReadingData(uint8_t* theData, int theSize, Board*, IExtraClass*) override
	{
		int aTicks = 0;
		if (theSize == sizeof(aTicks) && theData)
		{
			memcpy(&aTicks, theData, sizeof(aTicks));
		}
		mTicks = aTicks >= 0 && aTicks < 6000 ? aTicks : 0;
	}
	void OnLoaded(Board*) override
	{
		OutputDebugStringA("ModTemplete: Hold60 resumed.\\n");
	}
	void StartLevel(Board* theBoard) override { mTicks = 0; }
	MiniGameResult Update(Board* theBoard) override
	{
		mTicks++;
		if (mTicks >= 6000)
		{
			return MINIGAME_WIN;
		}
		if (mTicks % 300 == 0 && theBoard->mZombies.CanAlloc())
		{
			int aRow = (mTicks / 300 - 1) % 5;
			// 由上面的计时器控制出怪间隔，ZOMBIE_WAVE_DEBUG 仅标记这只僵尸的来源。
			theBoard->AddZombieInRow((ZombieType)mZombieType, aRow, Zombie::ZOMBIE_WAVE_DEBUG);
		}
		return MINIGAME_PLAYING;
	}
	void Draw(Board* theBoard, Sexy::Graphics* g) override
	{
		g->SetColor(Sexy::Color(20, 50, 60));
		g->FillRect(248, 567, 304, 12);
		g->SetColor(Sexy::Color(40, 230, 255));
		g->FillRect(250, 569, (6000 - mTicks) / 20, 8);
	}
};

// 方向键移动镜头。演示用原版植物、僵尸、出怪和结算，地图本身不创建另一套战斗对象。
class MyHillsGame : public INewMiniGame
{
	enum { COLS = 12, ROWS = 8, STONE = 1 };
	enum { VIEW_X = 40, VIEW_Y = 80, VIEW_WIDTH = 720, VIEW_HEIGHT = 500 };
	MiniGameTile mTiles[ROWS * COLS] = {};
	IMiniGameMap* mMap = nullptr;

public:
	const char* GetLevelId() override { return "RollingHills"; }
	MiniGameDefinition GetMiniGameDefinition() override
	{
		static const int aSeeds[] = { SEED_SUNFLOWER, SEED_PEASHOOTER, SEED_SNOWPEA, SEED_WALLNUT };
		static const int aZombies[] = { ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE, ZOMBIE_PAIL };
		MiniGameDefinition aDef;
		aDef.mName = "起伏的草坪";
		aDef.mIconIndex = 4;
		aDef.mBackground = BACKGROUND_1_DAY;
		aDef.mStartingSun = 3500;
		aDef.mSeedTypes = aSeeds;
		aDef.mSeedCount = _countof(aSeeds);
		aDef.mZombieTypes = aZombies;
		aDef.mZombieTypeCount = _countof(aZombies);
		aDef.mWaveCount = 10;
		return aDef;
	}

	void GetLevelSettings(MiniGameSettings& s) override
	{
		s.mFirstWaveDelay = 1500;
		s.mWavesPerFlag = 5;
	}

	bool GetMapDefinition(MiniGameMapDefinition& d) override
	{
		static const int aWidths[COLS] = { 80, 80, 84, 84, 88, 88, 80, 80, 76, 76, 80, 80 };
		static const int aHeights[ROWS] = { 104, 100, 94, 96, 96, 94, 100, 104 };
		static const int aHill[COLS + 1] = { 0, 0, 8, 18, 30, 34, 26, 16, 8, 0, 8, 16, 16 };
		mTiles[2 * COLS + 5] = { STONE, GRIDSQUARE_DIRT, false };
		mTiles[6 * COLS + 9] = { STONE, GRIDSQUARE_DIRT, false };
		d.mColumns = COLS;
		d.mRows = ROWS;
		d.mViewX = VIEW_X;
		d.mViewY = VIEW_Y;
		d.mViewWidth = VIEW_WIDTH;
		d.mViewHeight = VIEW_HEIGHT;
		d.mColumnWidths = aWidths;
		d.mRowHeights = aHeights;
		d.mElevation = aHill;
		d.mTiles = mTiles;
		d.mScrollStep = 0; // 本关在 Update 中连续移动，关闭框架的单次步进。
		return true;
	}

	void OnMapReady(Board*, IMiniGameMap* theMap, bool) override { mMap = theMap; }
	void EndLevel(Board*, bool) override { mMap = nullptr; }

	bool KeyDown(Board* theBoard, int theKey) override
	{
		// 方向键由本关处理，其余按键继续交给游戏。
		return mMap && !theBoard->mPaused && theKey >= Sexy::KEYCODE_LEFT && theKey <= Sexy::KEYCODE_DOWN;
	}

	MiniGameResult Update(Board* theBoard) override
	{
		auto aManager = theBoard->mApp->mWidgetManager;
		if (!mMap || theBoard->mPaused || !aManager || !aManager->mHasFocus)
			return MINIGAME_PLAYING;

		// 直接读取原版按键状态。相反方向抵消，斜向移动时降低每个轴的速度。
		const auto& aKeys = aManager->mKeyDown;
		int dx = aKeys[Sexy::KEYCODE_RIGHT] - aKeys[Sexy::KEYCODE_LEFT];
		int dy = aKeys[Sexy::KEYCODE_DOWN] - aKeys[Sexy::KEYCODE_UP];
		if (dx || dy)
		{
			int aSpeed = dx && dy ? 3 : 4;
			mMap->SetCamera(mMap->GetCameraX() + dx * aSpeed, mMap->GetCameraY() + dy * aSpeed);
		}
		return MINIGAME_PLAYING;
	}

	void DrawMap(Board*, IMiniGameMap* map, Sexy::Graphics* g) override
	{
		// DrawMap 已经平移到世界坐标。用小段矩形绘制相邻格共用的斜边。
		// 在地图尽头把最外侧草皮延伸到画面边缘，避免镜头移到顶部时露出原版栅栏。
		// 只补绘背景，格子的实际位置和可种植范围不变。
		int right = map->GetWidth() + (800 - VIEW_X - VIEW_WIDTH);
		int bottom = map->GetHeight() + (600 - VIEW_Y - VIEW_HEIGHT);
		g->SetColor(Sexy::Color(77, 119, 54));
		g->FillRect(-VIEW_X, -VIEW_Y, right + VIEW_X, bottom + VIEW_Y);
		for (int y = 0; y < ROWS; y++)
		{
			for (int x = 0; x < COLS; x++)
			{
				MiniGameCell c;
				if (!map->GetCell(x, y, c)) continue;
				bool stone = c.mTile.mType == STONE;
				g->SetColor(stone ? Sexy::Color(130, 107, 80) :
					(x + y) % 2 ? Sexy::Color(123, 177, 67) : Sexy::Color(141, 193, 76));
				for (int dx = 0; dx < c.mWidth; dx += 4)
				{
					int top = c.mY + (c.mRightY - c.mY) * dx / c.mWidth;
					int x1 = x == 0 && dx == 0 ? -VIEW_X : c.mX + dx;
					int x2 = x == COLS - 1 && dx + 4 >= c.mWidth ? right : c.mX + dx + 4;
					int y1 = y == 0 ? -VIEW_Y : top + 1;
					int y2 = y == ROWS - 1 ? bottom : top + c.mHeight - 1;
					g->FillRect(x1, y1, x2 - x1, y2 - y1);
				}
				if (stone)
				{
					g->SetColor(Sexy::Color(78, 75, 69));
					g->FillRect(c.mX + 17, c.mY + 35, 46, 30);
					g->SetColor(Sexy::Color(172, 161, 137));
					g->FillRect(c.mX + 20, c.mY + 30, 41, 26);
				}
			}
		}
	}

	// Draw 使用固定屏幕坐标。底部小图显示镜头所覆盖的范围。
	void Draw(Board*, Sexy::Graphics* g) override
	{
		if (!mMap) return;
		g->SetColor(Sexy::Color(38, 56, 25));
		g->FillRect(310, 582, 180, 14);
		g->SetColor(Sexy::Color(247, 218, 93));
		g->FillRect(310 + 180 * mMap->GetCameraX() / mMap->GetWidth(),
			582 + 14 * mMap->GetCameraY() / mMap->GetHeight(),
			180 * VIEW_WIDTH / mMap->GetWidth(), 14 * VIEW_HEIGHT / mMap->GetHeight());
	}
};

class MyZombieEvent : public IZombieEvent
{
private:
	int mType;

public:
	explicit MyZombieEvent(int theType) : mType(theType) {}
	int getZombieType() override { return mType; }
	void TakeDamage(Zombie* theZombie, IExtraClass* theExtra, int& theDamage, unsigned int& theFlags) override
	{
		//只在新增小游戏内给测试僵尸附加 5 点伤害。
		if (theDamage > 0 && theDamage < 1000 && gObjectRegistry->GetCurrentMiniGame(theZombie->mBoard) >= 0)
		{
			theDamage += 5;
		}
	}
};

namespace ExampleHooks
{
	IModResource* gModResource = nullptr;
	// ModInit 时只登记图片和背景定义，图片指针由加载器在资源加载后回填。
	class MyNewBackground : public INewBackground
	{
		const char* mTypeId;
		Sexy::Image* mImage = nullptr;
	public:
		MyNewBackground(IObjectRegistry* registry, const char* theId, const char* theFile) : mTypeId(theId)
		{
			registry->RegisterNewImageFromFilename(theFile, mImage);
		}
		const char* GetTypeId() override { return mTypeId; }
		Sexy::Image* GetImage() override { return mImage; }
	};

	class ExampleReanimationEvent : public IReanimationEvent
	{
	public:
		int getReanimationType() override
		{
			return (int)REANIM_PEASHOOTER;
		}
		void OverrideColor(Reanimation* theReanim, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) override
		{
			theColorOverride.mFilterEffect = FILTER_EFFECT_WASHED_OUT;
		}
	};

	// 豌豆射手只测试音效，背景由关卡定义指定。
	class ExamplePlantEvent : public IPlantEvent
	{
	public:
		int getPlantType() override
		{
			return (int)SEED_PEASHOOTER;
		}
		void UpdateAbilities(Plant* thePlant, IExtraClass* theIExtraClass) override
		{
			// Plays "sounds\example.ogg" once when the mod ships that file.
			static bool sSoundTried = false;
			if (sSoundTried || gModResource == nullptr)
			{
				return;
			}
			sSoundTried = true;
			int aSoundId = gModResource->LoadNewSound("sounds\\example.ogg");
			if (aSoundId >= 0)
			{
				gModResource->PlayNewSound(aSoundId);
			}
		}
	};

	bool Register(IObjectRegistry* registry)
	{
		gModResource = registry->getIModInformation()->getIModResource();

		// 测试包位于游戏的 mods\ModTemplete 下，复用游戏目录已有图片。
		// 两个背景只改变底图，均使用白天草地的地形规则。
		gNewBackgroundStartType = registry->getIModInformation()->getNewBackgroundStartType();
		static MyNewBackground aDay(registry, "Meadow", "..\\..\\images\\background1.jpg");
		static MyNewBackground aDusk(registry, "Dusk", "..\\..\\images\\background2.jpg");
		if (gNewBackgroundStartType < NUM_BACKGROUND_TYPES ||
			registry->RegisterBackground(&aDay) != gNewBackgroundStartType ||
			registry->RegisterBackground(&aDusk) != gNewBackgroundStartType + 1)
			return false;
		registry->RegisterReanimationEvent(new ExampleReanimationEvent());
		registry->RegisterPlantEvent(new ExamplePlantEvent());

		Sexy::Image* aCovers[] =
		{
			Sexy::IMAGE_ALMANAC_INDEXBUTTON,
			Sexy::IMAGE_ALMANAC_CLOSEBUTTON,
			Sexy::IMAGE_REANIM_ZOMBIE_CONE1,
			Sexy::IMAGE_REANIM_CORNPULT_BUTTER_SPLAT,
			Sexy::IMAGE_ZEN_NEXTGARDEN
		};
		for (int i = 0; i < 18; i++)
		{
			char aName[64];
			sprintf_s(aName, sizeof(aName), "Mod MiniGame %d", i + 1);
			MiniGameDefinition aDef = {};
			aDef.mName = aName;
			aDef.mIconIndex = i % 22;
			aDef.mBackground = i < 2 ? gNewBackgroundStartType + i : -1;
			aDef.mStartingSun = -1;
			aDef.mConveyorBelt = -1;
			aDef.mCoverImage = aCovers[i % 5];
			if (registry->RegisterMiniGame(aDef) < 0) return false;
		}
		return true;
	}
}
MOD_API bool ModInit(IObjectRegistry* registry)
{
	//MessageBoxA(nullptr, "ModInit", "ModInit", MB_OK);
	if (!registry || registry->GetVTableVersion() < 6 || registry->getIModInformation()->GetVTableVersion() < 2)
	{
		return false;
	}
	gObjectRegistry = registry;
	gIModInformation = registry->getIModInformation();
	// 每次加载都重新获取本 Mod 的起始类型。只注册一种时，起始类型就是该对象的类型。
	gNewProjectileStartType = gIModInformation->getNewProjectileStartType();
	gNewReaimationStartType = gIModInformation->getNewReanimationStartType();
	gNewPlantStartType = gIModInformation->getNewPlantStartType();
	registry->RegisterProjectile(new MyNewProjectile());
	registry->RegisterProjectileEvent(new MyProjectileEvent());
	registry->RegisterProjectileExtraClass(sizeof(MyProjectileExtraClass));
	registry->RegisterNewImage("IMAGE_XIAOHUI", IMAGE_XIAOHUI);
	registry->RegisterReanimation(new MyReanimation());
	registry->RegisterPlant(new MyPlant());
	//static_assert(TEST_ZOMBIE_COUNT > 0);
	for (int i = 1; i <= TEST_ZOMBIE_COUNT; i++)
	{
		registry->RegisterZombie(new MyNewZombie(i));
	}
	gNewLawnMowerStartType = gIModInformation->getNewLawnMowerStartType();
	gNewCoinStartType = gIModInformation->getNewCoinStartType();
	gNewGridItemStartType = gIModInformation->getNewGridItemStartType();
	registry->RegisterLawnMower(new MyNewLawnMower());
	registry->RegisterCoin(new MyNewCoin());
	registry->RegisterGridItem(new MyNewGridItem());
	registry->RegisterGridItemExtraClass(sizeof(MyGridItemExtraClass));
	registry->RegisterSpecialSeedCard(new MySpecialSeedCard());

	//registry->RegisterNewImageFromFilename("images\\xiaohui.jpg", IMAGE_XIAOHUI);

	//registry->RegistryHookBegin((LPVOID)0x004672CA, [](IRegister& reg) {
	//	Projectile* projectile = (Projectile*)reg.ecx;
	//	Board* board = projectile->mBoard;
	//	Projectile* aAddedProjectile = board->AddProjectile(projectile->mX, projectile->mY, projectile->mRenderOrder, projectile->mRow, (ProjectileType)gNewProjectileStartType);
	//	LawnApp* aApp = board->mApp;
	//	TodParticleSystem* aParticle = aApp->AddTodParticle(projectile->mX, projectile->mY, projectile->mRenderOrder, ParticleEffect::PARTICLE_BUTTER_SPLAT);
	//	aParticle->OverrideImage(nullptr, IMAGE_XIAOHUI);
	//	});
	// 注册序号从 0 开始，这里取上面循环中最后注册的僵尸。
	int aZombieType = gIModInformation->getNewZombieStartType() + TEST_ZOMBIE_COUNT - 1;
	registry->RegisterZombieEvent(new MyZombieEvent(aZombieType));
	if (registry->RegisterNewMiniGame(new MyMiniGame(aZombieType)) < 0 ||
		registry->RegisterNewMiniGame(new MyConveyorGame()) < 0 ||
		registry->RegisterNewMiniGame(new MySurvivalGame(aZombieType)) < 0 ||
		registry->RegisterNewMiniGame(new MyHillsGame()) < 0)
	{
		return false;
	}
	return ExampleHooks::Register(registry);
}