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

MOD_API const char* ModId()
{
	return "ExampleMod";
}
MOD_API const char* ModName()
{
	return "测试模组";
}
MOD_API const char* ModDescription()
{
	return "这是一个测试模组";
}
MOD_API const char* ModAuthor()
{
	return "Johnson";
}
MOD_API const char* ModVersion()
{
	return "114.514.1919.810";
}

MOD_API void DependModIds(const char*** outIds, int* outCount)
{
	//static const char* theDependModIds[] = {
	//	//"ModA","ModB","ModC"
	//};
	//*outIds = theDependModIds;
	*outCount = 0;
}

int gNewProjectileStartType = -1;

int gNewReaimationStartType = -1;

int gNewPlantStartType = -1;
int gNewLawnMowerStartType = -1;
int gNewCoinStartType = -1;
int gNewGridItemStartType = -1;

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
public:
	virtual int getProjectileType() override
	{
		return PROJECTILE_PEA;
	}

	virtual void Initialize(Projectile* theProjectile, IExtraClass* theIExtraClass) override
	{
		MyProjectileExtraClass* theExtraClass = (MyProjectileExtraClass*)theIExtraClass->getProjectileExtraClassPointer(theProjectile);
        theExtraClass->mDrawMoneyAngle = 0;
	}

	virtual void Update(Projectile* theProjectile, IExtraClass* theIExtraClass) override
	{
        MyProjectileExtraClass* theExtraClass = (MyProjectileExtraClass*)theIExtraClass->getProjectileExtraClassPointer(theProjectile);
        theExtraClass->mDrawMoneyAngle += 0.1f;
	}

	virtual void Draw(Projectile* theProjectile, IExtraClass* theIExtraClass, Sexy::Graphics* g)
	{
        MyProjectileExtraClass* theExtraClass = (MyProjectileExtraClass*)theIExtraClass->getProjectileExtraClassPointer(theProjectile);
		for (size_t i = 0; i < 3; i++)
		{
			float aX = theProjectile->mWidth * 0.25f + cos(theExtraClass->mDrawMoneyAngle + i * 2 * M_PI / 3) * 30;
			float aY = theProjectile->mHeight * 0.25f + -sin(theExtraClass->mDrawMoneyAngle + i * 2 * M_PI / 3) * 30;
			TodDrawImageScaledF(g, *(Sexy::Image**)0x6A77E4, aX, aY, 0.1f, 0.1f);
		}
	}
};

class MyReanimation :public INewReanimation
{
public:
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
		gObjectRegistry->AddCoin(theLawnMower->mBoard, (int)theLawnMower->mPosX + 10,
			(int)theLawnMower->mPosY, (CoinType)gNewCoinStartType, COIN_MOTION_COIN);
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
		LawnMower* aMower = gObjectRegistry->AddLawnMower(theBoard, theGridY, (LawnMowerType)gNewLawnMowerStartType);
		if (aMower == nullptr)
		{
			return false;
		}
		aMower->mPosX = (float)theBoard->GridToPixelX(theGridX, theGridY);
		gObjectRegistry->AddGridItem(theBoard, theGridX, theGridY, (GridItemType)gNewGridItemStartType);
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
		if (theWave == 4 || theWave == 9)
		{
			gObjectRegistry->AddCoin(theBoard, 200, 160, (CoinType)gNewCoinStartType, COIN_MOTION_COIN);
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
		theNextDelay = theBoard->mCurrentWave < 5 ? 250 : 160;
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
		if (mTicks % 300 == 0)
		{
			int aRow = (mTicks / 300 - 1) % 5;
			gObjectRegistry->AddZombieInRow(theBoard, (ZombieType)mZombieType, aRow, Zombie::ZOMBIE_WAVE_DEBUG);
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
	Sexy::Image* gBackground = nullptr;
	bool gBackgroundRegistered = false;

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

	// Applies a custom background and plays an optional sound on the first
	// peashooter, which verifies the background / sound registration APIs.
	class ExamplePlantEvent : public IPlantEvent
	{
	public:
		int getPlantType() override
		{
			return (int)SEED_PEASHOOTER;
		}
		void Initialize(Plant* thePlant, IExtraClass* theIExtraClass) override
		{
			if (gBackgroundRegistered || gBackground == nullptr ||
				thePlant == nullptr || thePlant->mBoard == nullptr)
			{
				return;
			}
			gBackgroundRegistered = true;
			int aBackgroundId = gObjectRegistry->RegisterNewBackground(gBackground, -220);
			if (aBackgroundId >= 0)
			{
				thePlant->mBoard->mBackground = (BackgroundType)aBackgroundId;
			}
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

	void Register(IObjectRegistry* registry)
	{
		gModResource = registry->getIModInformation()->getIModResource();

		// Reuse an existing vanilla image so no extra asset is required.
		registry->RegisterNewImageFromFilename("..\\images\\background1.jpg", gBackground);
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
			aDef.mBackground = -1;
			aDef.mStartingSun = -1;
			aDef.mConveyorBelt = -1;
			aDef.mCoverImage = aCovers[i % 5];
			registry->RegisterMiniGame(aDef);
		}
	}
}
MOD_API bool ModInit(IObjectRegistry* registry)
{
	//MessageBoxA(nullptr, "ModInit", "ModInit", MB_OK);
	if (!registry || registry->GetVTableVersion() < 4)
	{
		return false;
	}
	gObjectRegistry = registry;
	gIModInformation = registry->getIModInformation();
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
	int aZombieType = gIModInformation->getNewZombieStartType() + TEST_ZOMBIE_COUNT - 1;
	registry->RegisterZombieEvent(new MyZombieEvent(aZombieType));
	if (registry->RegisterNewMiniGame(new MyMiniGame(aZombieType)) < 0 ||
		registry->RegisterNewMiniGame(new MyConveyorGame()) < 0 ||
		registry->RegisterNewMiniGame(new MySurvivalGame(aZombieType)) < 0)
	{
		return false;
	}
	ExampleHooks::Register(registry);
	return true;
}