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
#include "FudimoLib/FudimoCommon.h"
#include "HighGround.inl"
#include "TerraceTerrain.inl"
#include "UIAudio.inl"
#include "MusicTest.inl"
#include "PtrAPI.h"
#include <Windows.h>
#pragma comment(lib, "user32.lib")
#include <algorithm>
#include "CursorExample.inl"
#include "ExampleEvents.inl"
#include "PeashooterExample.inl"
#include "ObjectExamples.inl"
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
		return { (ProjectileType)gNewProjectileStartType,0,2147483647 };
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
		if (!board || !board->mProjectiles.CanAlloc() || !board->mProjectiles.Reserve(board->mProjectiles.mSize + 1))
			return;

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
		return (MyProjectileExtraClass*)theIExtraClass->getProjectileExtraClassPointer(theProjectile);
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
			// 火炬树桩把冰豌豆变成普通豌豆时会保留弹道。散射出的子弹不能再次分裂，读档后也一样。
			if (theProjectile->mMotionType == MOTION_STAR) return;

			Board* board = theProjectile->mBoard;
			constexpr int aCount = 3;
			if (!board || !board->mProjectiles.CanAlloc() || !board->mProjectiles.Reserve(board->mProjectiles.mSize + aCount))
				return;

			for (int i = 0; i < aCount; i++)
			{
				Projectile* aProjectile = board->AddProjectile(theProjectile->mX, theProjectile->mY, theProjectile->mRenderOrder, theProjectile->mRow, PROJECTILE_SNOWPEA);
				if (!aProjectile) break;
				aProjectile->mDamageRangeFlags = 0xB;
				aProjectile->mMotionType = MOTION_STAR;
				double aAngle = aData->mDrawMoneyAngle + i * 2 * M_PI / aCount;
				aProjectile->mVelX = (float)(cos(aAngle) * 5.0);
				aProjectile->mVelY = (float)(sin(aAngle) * 5.0);
			}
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
			double aAngle = aData->mDrawMoneyAngle + i * 2 * M_PI / 3;
			float aX = (float)(theProjectile->mWidth * 0.25f + cos(aAngle) * 30);
			float aY = (float)(theProjectile->mHeight * 0.25f - sin(aAngle) * 30);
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

// 图鉴接口第 3 版。在原有推车动作上追加一枚跟随标记，不保存跨帧对象指针。
namespace MowerDemo
{
	void CreateMarker(AttachmentID& id, IAlmanacDemoFrame* frame, int)
	{
		// 只用本次回调新建的动画，不能拿推车已有的附件交给演示管理。
		auto coin = frame->GetBoard()->mApp->AddReanimation(0, 0, 0, REANIM_COIN_GOLD);
		if (!coin) return;
		coin->mLoopType = REANIM_LOOP;
		if (!AttachReanim(id, coin, -20, -22)) coin->ReanimationDie();
	}

	// 推车待机时部分车身在屏幕外，标记要留在画面内。
	float MarkerX(LawnMower* mower)
	{
		return (std::max)(26.0f, mower->mPosX + 40);
	}

	void Follow(IAlmanacDemoFrame* frame, int state)
	{
		if (frame->GetState() != state) return;
		AlmanacDemoActorInfo start;
		if (!frame->GetActorInfo(frame->FindActor("StartMower"), start)) return;
		if (frame->GetFrame() == 0)
		{
			char detail[64];
			sprintf_s(detail, "%d项 / %d帧  第%d帧发车", frame->GetActorCount(), frame->GetDuration(), start.mDelay);
			frame->SetHint(frame->GetStateName(), detail);
		}
		if (frame->GetFrame() == start.mDelay) frame->SetHint(nullptr);

		int marker = frame->FindActor("MowerMarker");
		if (!frame->GetAttachment(marker)) return;
		auto mower = frame->GetLawnMower(frame->FindActor("TestMower"));
		if (mower)
			frame->SetAttachmentPosition(marker, MarkerX(mower), mower->mPosY - mower->mAltitude - 50);
		else
			frame->SetAttachmentPosition(marker, -100, -100);
	}

	void DrawMarker(IAlmanacDemoFrame* frame, Sexy::Graphics* g, int)
	{
		if (!frame->GetAttachment(frame->FindActor("MowerMarker"))) return;
		auto mower = frame->GetLawnMower(frame->FindActor("TestMower"));
		if (!mower) return;
		double x = MarkerX(mower), y = mower->mPosY - mower->mAltitude - 15;
		Sexy::FPoint arrow[] = { { x - 9, y - 7 }, { x, y }, { x + 9, y - 7 } };
		Fudimo::GraphicsEx pen(*g);
		pen.DrawPolylineF(arrow, 3, Sexy::Color(255, 237, 108), 3);
	}

	void Configure(IAlmanacDemo* demo)
	{
		// 读取已经编排的动作，标记比它提前 60 帧出现。改动发车时间无需改两处。
		int state = demo->GetState();
		AlmanacDemoActorInfo start;
		if (!demo->GetStateName(state) || !demo->GetActorInfo(demo->FindActor("StartMower"), start) ||
			start.mKind != AlmanacDemoActorKind::Action || demo->FindActor("TestMower") < 0) return;
		if (demo->GetDuration() > start.mDelay + 320) demo->SetDuration(start.mDelay + 320);
		if (!demo->AddAttachment(CreateMarker, 1, 0) || !demo->SetActorName("MowerMarker")) return;
		demo->SetActorDelay((std::max)(0, start.mDelay - 60));
		demo->AddUpdate(Follow, state);
		demo->AddDraw(DrawMarker);
	}
}

class MyPlant : public INewPlant
{
public:
	const char* GetTypeId() override { return "TestPlant"; }
	void ConfigureAlmanacDemo(SeedType, IAlmanacDemo* demo) override
	{
		demo->SetStateCount(2);
		demo->SelectState(0, "单排射击");
		demo->SetMap(BACKGROUND_1_DAY, 2, 2, 900);
		demo->AddZombie(ZOMBIE_TRAFFIC_CONE, 0, 360);

		demo->SelectState(1, "夜间连射与三路目标");
		demo->SetMap(BACKGROUND_2_NIGHT, 2, 2, 1100);
		demo->SetPlantSetup([](Plant* p, IExtraClass*, int, int rate) {
			p->mLaunchRate = rate;
			p->mLaunchCounter = 10;
		}, 70);
		demo->AddZombie(ZOMBIE_NORMAL, -1, 340);
		// 命名后按角色找目标。在它前面增删其他对象，不需要重数编号。
		int aTarget = demo->GetVTableVersion() >= 2 ? demo->GetActorCount() : 2;
		if (demo->AddZombie((ZombieType)gIModInformation->getNewZombieType("WaveZombie"), 0, 380))
		{
			if (demo->GetVTableVersion() >= 3) demo->SetActorName("WaveTarget");
		}
		else aTarget = -1;
		demo->AddZombie(ZOMBIE_PAIL, 1, 430, 80);
		demo->SetUpdate([](IAlmanacDemoFrame* frame, int id) {
			if (frame->GetFrame() == 0) frame->SetHint("夜间连射", "观察中间一行的目标");
			if (frame->GetVTableVersion() >= 3) id = frame->FindActor("WaveTarget");
			auto target = frame->GetZombie(id);
			frame->SetMeter(target ? target->mBodyHealth : 0, target ? target->mBodyMaxHealth : 0, "目标生命");
		}, aTarget);

		// 第 2 版可以把其他场上对象编入同一时间线。旧加载器仍保留前两项演示。
		if (demo->GetVTableVersion() < 2) return;
		demo->AppendState("萤火虫与小推车");
		demo->SetMap(BACKGROUND_2_NIGHT, 2, 2, 700);
		demo->AddGridItem((GridItemType)gIModInformation->getType(ModType::GridItem, "TestGridItem"), 0, 0);
		demo->AddGameObject((GameObjectType)gIModInformation->getType(ModType::GameObject, "Firefly"), -1, 40, 20);
		demo->AddZombie(ZOMBIE_NORMAL, 1, 350);
		demo->AddZombie(ZOMBIE_TRAFFIC_CONE, 1, 460, 60);
		// 第 180 帧启动推车，沿用自身的 StartMower 掉落加号。第 2 版按旧编号查找。
		int aMower = demo->GetActorCount();
		if (demo->AddLawnMower((LawnMowerType)gIModInformation->getType(ModType::LawnMower, "TestMower"), 1))
		{
			if (demo->GetVTableVersion() >= 3) demo->SetActorName("TestMower");
			bool added = demo->AddAction(180, [](IAlmanacDemoFrame* frame, int id) {
				if (frame->GetVTableVersion() >= 3) id = frame->FindActor("TestMower");
				if (auto mower = frame->GetLawnMower(id)) mower->StartMower();
			}, aMower);
			if (added && demo->GetVTableVersion() >= 3 && demo->SetActorName("StartMower"))
				MowerDemo::Configure(demo);
		}
	}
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
	void ConfigureAlmanacDemo(ZombieType, IAlmanacDemo* demo) override
	{
		demo->SetStateCount(2);
		demo->SelectState(0, "穿过火力线");
		demo->SetMap(BACKGROUND_1_DAY, 6, 2, 1250);
		demo->AddPlant(SEED_PEASHOOTER, 0, -320);
		demo->AddPlant(SEED_WALLNUT, 0, -160);

		demo->SelectState(1, "强化生命对抗三线射手");
		demo->SetMap(BACKGROUND_2_NIGHT, 6, 2, 1400);
		demo->SetZombieSetup([](Zombie* z, IExtraClass*, int, int hp) {
			z->mBodyHealth = z->mBodyMaxHealth = hp;
		}, 1000);
		demo->AddPlant(SEED_THREEPEATER, -1, -400);
		demo->AddPlant(SEED_THREEPEATER, 1, -320, 100);
	}
	explicit MyNewZombie(int theNumber) : mNumber(theNumber)
	{
		sprintf_s(mName, "Test Zombie %03d", mNumber);
	}
	ZombieDefinition GetZombieDefinition() override
	{
		//只有最后一种参与原版出怪，其余用于测试图鉴和出怪表扩容。
		bool aCanSpawn = mNumber == TEST_ZOMBIE_COUNT;
		const ReanimationType animations[] = { REANIM_ZOMBIE, REANIM_ZOMBIE_NEWSPAPER, REANIM_ZOMBIE_FOOTBALL };
		ZombieDefinition aDef = {};
		aDef.mReanimationType = aCanSpawn ? REANIM_ZOMBIE : animations[(mNumber - 1) % 3];
		aDef.mZombieValue = 1;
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
	LawnMowerDefinition GetLawnMowerDefinition() override
	{
		LawnMowerDefinition aDef = ::GetLawnMowerDefinition(LAWNMOWER_LAWN);
		aDef.mStartTrack = "anim_normal";
		aDef.mAnimRate = 80.0f;
		aDef.mScale = 0.85f;
		aDef.mSpeed = 4.0f;
		aDef.mAttackRect = Sexy::Rect(0, 0, 55, 80);
		aDef.mAutoTrigger = false; // 由测试卡牌主动启动
		return aDef;
	}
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
	CoinDefinition GetCoinDefinition() override
	{
		CoinDefinition aDef = ::GetCoinDefinition(COIN_SUN);
		aDef.mReanimationType = REANIM_NONE; // 加号由 Draw 绘制
		return aDef;
	}
	void Draw(Coin* theCoin, IExtraClass* theIExtraClass, Sexy::Graphics* g) override
	{
		int x = (int)theCoin->mPosX + theCoin->mWidth / 2;
		int y = (int)theCoin->mPosY + theCoin->mHeight / 2;
		int aBox = (int)std::round(18 * theCoin->mScale);
		int aLength = (int)std::round(12 * theCoin->mScale);
		int aWidth = (int)std::round(4 * theCoin->mScale);
		g->SetColor(Sexy::Color(30, 90, 125));
		g->FillRect(x - aBox, y - aBox, aBox * 2, aBox * 2);
		g->SetColor(Sexy::Color(255, 225, 50));
		g->FillRect(x - aLength, y - aWidth, aLength * 2, aWidth * 2);
		g->FillRect(x - aWidth, y - aLength, aWidth * 2, aLength * 2);
	}
	void Collect(Coin* theCoin, IExtraClass* theIExtraClass) override
	{
		theCoin->mRenderOrder = RENDER_LAYER_ABOVE_UI + 2;
	}
	void GetCollectTarget(Coin* theCoin, IExtraClass* theIExtraClass, float& theX, float& theY) override
	{
		// 原版阳光槽的目标位置，沿用 INewCoin 默认的飞行和缩放。
		theX = 15.0f;
		theY = 0.0f;
	}
	void ScoreCoin(Coin* theCoin, IExtraClass* theIExtraClass) override
	{
		if (theCoin->mBoard) theCoin->mBoard->AddSunMoney(50);
	}
};

class MyNewGridItem : public INewGridItem
{
	static constexpr int LIFE_TIME = 600;
public:
	const char* GetTypeId() override { return "TestGridItem"; }
	GridItemDefinition GetGridItemDefinition() override
	{
		GridItemDefinition aDef = ::GetGridItemDefinition(GRIDITEM_NONE);
		aDef.mLifeTime = LIFE_TIME;
		aDef.mOffsetX = 10;
		aDef.mOffsetY = 68;
		aDef.mRenderLayer = RENDER_LAYER_PLANT;
		aDef.mLayerOffset = 800;
		return aDef;
	}
	void Draw(GridItem* theGridItem, IExtraClass* theIExtraClass, Sexy::Graphics* g) override
	{
		int x = (int)theGridItem->mPosX;
		int y = (int)theGridItem->mPosY;
		g->SetColor(Sexy::Color(20, 50, 60));
		g->FillRect(x - 2, y - 2, 64, 10);
		g->SetColor(Sexy::Color(80, 255, 100));
		g->FillRect(x, y, 60 * theGridItem->mGridItemCounter / LIFE_TIME, 6);
	}
};

class MyPlantEvent : public IPlantEvent
{
public:
	int getPlantType() override { return SEED_PEASHOOTER; }

	void ConfigureAlmanacDemo(SeedType, IAlmanacDemo* demo) override
	{
		// MyProjectileEvent 让普通豌豆向周围发射寒冰豌豆。沿用原版地图和目标。
		if (demo->GetStateCount() != 1 || demo->GetActorCount() != 2) return;
		demo->SelectState(0, "普通豌豆在飞行时会散射寒冰豌豆");
		auto aHint = [](IAlmanacDemoFrame* frame, int) {
			if (!frame->GetFrame())
				frame->SetHint("寒冰豌豆", "沿途向周围散射", Sexy::IMAGE_PROJECTILESNOWPEA);
			if (frame->GetFrame() == 480) frame->SetHint(nullptr);
		};
		// 只追加提示，让原有演示和其他 Mod 的更新继续执行。
		if (demo->GetVTableVersion() >= 3) demo->AddUpdate(aHint);
		else demo->SetUpdate(aHint);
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
		aReturn.mTooltip = "启动测试小推车，加号飞到阳光槽后获得50阳光";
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
		aMower->mPosY = theBoard->GetPosYBasedOnRow(aMower->mPosX + 40, theGridY) + 23;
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
		theSettings.mMusicTune = UIAudio::gTune;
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

	bool GetMapDefinition(LawnMapDefinition& d) override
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

	bool MapMouseWheel(Board*, IMiniGameMap* map, int x, int y, int delta) override
	{
		// 每格滚轮改变 10 个百分点。最小倍率显示整张草坪，放大时仍以鼠标为中心。
		float fit = (std::min)((float)VIEW_WIDTH / map->GetWidth(), (float)VIEW_HEIGHT / map->GetHeight());
		float ticks = map->GetZoom() * 10;
		float next = delta > 0 ? std::floor(ticks + 0.001f) : std::ceil(ticks - 0.001f);
		map->SetZoom((std::max)(fit, (std::min)(2.0f, (next + delta) / 10)), x, y);
		return true;
	}

	bool KeyDown(Board* theBoard, int theKey) override
	{
		if (mMap && !theBoard->mPaused && theKey == Sexy::KEYCODE_F6)
		{
			bool holding = theBoard->mCursorObject->mCursorType == CursorExample::gRuler;
			return gObjectRegistry->SetCursorType(theBoard, holding ? CURSOR_TYPE_NORMAL : CursorExample::gRuler);
		}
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
			int aSpeed = (int)std::round((dx && dy ? 3 : 4) / mMap->GetZoom());
			mMap->SetCamera(mMap->GetCameraX() + dx * aSpeed, mMap->GetCameraY() + dy * aSpeed);
		}
		return MINIGAME_PLAYING;
	}

	bool DrawMapBackdrop(Board*, IMiniGameMap* map, Sexy::Graphics* g) override
	{
		// DrawMapBackdrop 已经平移到世界坐标。用小段矩形绘制相邻格共用的斜边。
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
		return true;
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
			180 * mMap->GetVisibleWidth() / mMap->GetWidth(), 14 * mMap->GetVisibleHeight() / mMap->GetHeight());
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
		BackgroundType mTerrain;
		Sexy::Image* mImage = nullptr;
	public:
		MyNewBackground(IObjectRegistry* registry, const char* theId, BackgroundType theTerrain, const char* theFile) :
			mTypeId(theId), mTerrain(theTerrain)
		{
			registry->RegisterNewImageFromFilename(theFile, mImage);
		}
		const char* GetTypeId() override { return mTypeId; }
		Sexy::Image* GetImage() override { return mImage; }
		void GetBackgroundSettings(BackgroundSettings& s) override
		{
			s.mTerrain = mTerrain;
			if (mTerrain == BACKGROUND_2_NIGHT)
			{
				s.mStartingSun = 150;
				s.mGraveStones = 1;
			}
			if (mTerrain == BACKGROUND_4_FOG) s.mFogBlownCountDown = 800;
		}
	};

	// 该背景同时供两个关卡使用。第 2、4 行为水路，坡度独立于屋顶规则。
	class MoonStreamBackground : public INewBackground
	{
	public:
		const char* GetTypeId() override { return "MoonStream"; }
		Sexy::Image* GetImage() override { return nullptr; } // 底图使用原版夜间草地

		void GetBackgroundSettings(BackgroundSettings& s) override
		{
			s.mTerrain = BACKGROUND_CUSTOM;
			s.mIsNight = true;
			s.mStartingSun = 500;
		}

		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			static const PlantRowType aRows[] = {
				PLANTROW_NORMAL, PLANTROW_POOL, PLANTROW_NORMAL, PLANTROW_POOL, PLANTROW_NORMAL
			};
			static const int aHeights[] = { 96, 92, 100, 92, 96 };
			static const int aHill[] = { 0, 0, 6, 16, 24, 24, 16, 8, 0, 0 };
			d.mRows = _countof(aRows);
			d.mColumns = _countof(aHill) - 1;
			d.mPlantRows = aRows;
			d.mRowHeights = aHeights;
			d.mElevation = aHill;
			return true;
		}

		void DrawMap(Board* b, IMiniGameMap* map, Sexy::Graphics* g) override
		{
			// 按格子的真实斜边画河岸和水纹，避免原版泳池特效仍画在中间两行。
			for (int y = 0; y < map->GetRows(); ++y)
			{
				for (int x = 0; x < map->GetColumns(); ++x)
				{
					MiniGameCell c;
					if (!map->GetCell(x, y, c)) continue;
					bool water = c.mTile.mGround == GRIDSQUARE_POOL;
					Sexy::Color color = water ? Sexy::Color(31, 92, 133) :
						(x + y) % 2 ? Sexy::Color(47, 93, 81) : Sexy::Color(55, 106, 86);
					for (int dx = 0; dx < c.mWidth; dx += 4)
					{
						int left = c.mX + dx;
						int top = c.mY + (c.mRightY - c.mY) * dx / c.mWidth;
						g->SetColor(color);
						g->FillRect(left, top, 4, c.mHeight);
						if (!water) continue;
						g->SetColor(Sexy::Color(79, 154, 169));
						g->FillRect(left, top, 4, 3);
						g->FillRect(left, top + c.mHeight - 3, 4, 3);
					}
					if (!water) continue;
					g->SetColor(Sexy::Color(105, 185, 201));
					for (int i = 0; i < 3; ++i)
					{
						int dx = (b->mMainCounter / 5 + 19 * x + 31 * i) % 60;
						int top = c.mY + (c.mRightY - c.mY) * dx / c.mWidth;
						g->FillRect(c.mX + dx, top + 20 + i * 22, 12, 2);
					}
				}
			}
		}
	};

	// 沿用起伏草坪的方向键、镜头小图与出怪规则。
	class TerraceGame : public MyHillsGame
	{
		TerraceTerrain mTerrain;
	public:
		Sexy::Image* mImage = nullptr;

		const char* GetLevelId() override { return "TerraceHeights"; }
		MiniGameDefinition GetMiniGameDefinition() override
		{
			auto d = MyHillsGame::GetMiniGameDefinition();
			static const int seeds[] = { SEED_PEASHOOTER, SEED_SUNFLOWER, SEED_SNOWPEA, SEED_WALLNUT, SEED_CABBAGEPULT };
			d.mName = "层峦草坪";
			d.mSeedTypes = seeds;
			d.mSeedCount = _countof(seeds);
			return d;
		}

		bool GetMapDefinition(LawnMapDefinition& d) override
		{
			mTerrain.GetMapDefinition(d);
			return true;
		}

		bool DrawMapBackdrop(Board*, IMiniGameMap*, Sexy::Graphics* g) override
		{
			if (!mImage) return false;
			g->DrawImage(mImage, -260, -80);
			return true;
		}

		void StartLevel(Board* b) override
		{
			// 地面、第一层和第二层各一株，分别受下一个台阶阻挡。
			for (int row = 0; row < 3; ++row)
				b->AddPlant(1 + row * 3, row, SEED_PEASHOOTER);
			b->AddPlant(1, 3, SEED_CABBAGEPULT);
			b->AddPlant(1, 4, SEED_PEASHOOTER);
			b->AddPlant(1, 7, SEED_PEASHOOTER);
			for (int row : { 0, 1, 2, 3, 4, 7 })
				b->AddZombieInRow(ZOMBIE_NORMAL, row, Zombie::ZOMBIE_WAVE_DEBUG);
		}
	};

	// 只提供关卡定义，沿用背景的 9×5 地图和地形规则。
	class MoonStreamGame : public INewMiniGame
	{
		int mBackground;
	public:
		explicit MoonStreamGame(int theBackground) : mBackground(theBackground) {}
		// 旧版以关卡名保存进度，保留这个标识以便续关。
		const char* GetLevelId() override { return "月下溪谷"; }
		MiniGameDefinition GetMiniGameDefinition() override
		{
			static const int aSeeds[] = { SEED_SUNFLOWER, SEED_PEASHOOTER, SEED_LILYPAD, SEED_SNOWPEA, SEED_WALLNUT };
			MiniGameDefinition d;
			d.mName = "月下溪谷";
			d.mIconIndex = 4;
			d.mBackground = mBackground;
			d.mSeedTypes = aSeeds;
			d.mSeedCount = _countof(aSeeds);
			d.mWaveCount = 10;
			return d;
		}
	};

	// 继承 MyHillsGame 的 GetMapDefinition 和 DrawMapBackdrop，覆盖同一背景的整套地形。
	class MoonHillsGame : public MyHillsGame
	{
		int mBackground;
	public:
		explicit MoonHillsGame(int theBackground) : mBackground(theBackground) {}
		const char* GetLevelId() override { return "MoonHills"; }
		MiniGameDefinition GetMiniGameDefinition() override
		{
			auto d = MyHillsGame::GetMiniGameDefinition();
			d.mName = "月下山坡";
			d.mBackground = mBackground;
			return d;
		}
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
			// 旧接口仍支持运行时加载。可放入 sounds\example.ogg 测试首次种植时的音效。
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
		// 分别注册六种地形的背景，保留背景类型顺序。
		gNewBackgroundStartType = registry->getIModInformation()->getNewBackgroundStartType();
		static MyNewBackground aBackgrounds[] =
		{
			{ registry, "Meadow", BACKGROUND_1_DAY, "images\\background1.jpg" },
			{ registry, "Dusk", BACKGROUND_2_NIGHT, "images\\background2.jpg" },
			{ registry, "Pool", BACKGROUND_3_POOL, "images\\background3.jpg" },
			{ registry, "Fog", BACKGROUND_4_FOG, "images\\background4.jpg" },
			{ registry, "Roof", BACKGROUND_5_ROOF, "images\\background5.jpg" },
			{ registry, "NightRoof", BACKGROUND_6_BOSS, "images\\background6boss.jpg" }
		};
		if (gNewBackgroundStartType < NUM_BACKGROUND_TYPES) return false;
		for (int i = 0; i < _countof(aBackgrounds); ++i)
		{
			if (registry->RegisterBackground(&aBackgrounds[i]) != gNewBackgroundStartType + i) return false;
		}
		registry->RegisterReanimationEvent(new ExampleReanimationEvent());
		registry->RegisterPlantEvent(new ExamplePlantEvent());

		static MoonStreamBackground aStream;
		int aStreamType = registry->RegisterBackground(&aStream);
		if (aStreamType < 0) return false;
		if (registry->RegisterNewMiniGame(new MoonStreamGame(aStreamType)) < 0 ||
			registry->RegisterNewMiniGame(new MoonHillsGame(aStreamType)) < 0) return false;

		// 预制图不可用时，沿用白天背景的草坪资源。
		static HighGroundBackground aHighGround(aBackgrounds[0]);
		registry->RegisterNewImage("IMAGE_FUDIMO_HIGH_GROUND", aHighGround.mImage);
		int aHighGroundType = registry->RegisterBackground(&aHighGround);
		if (aHighGroundType < 0 || registry->RegisterNewMiniGame(new HighGroundGame(aHighGroundType)) < 0) return false;
		registry->RegisterLawnMowerEvent(new HighGroundMowerEvent(aHighGroundType));

		auto terraces = new TerraceGame();
		registry->RegisterNewImage("IMAGE_FUDIMO_TERRACES", terraces->mImage);
		return registry->RegisterNewMiniGame(terraces) >= 0;
	}
}

#include "BoardApiTest.inl"

MOD_API bool ModInit(IObjectRegistry* registry)
{
	//MessageBoxA(nullptr, "ModInit", "ModInit", MB_OK);
	if (!registry || registry->GetVTableVersion() < 9) return false;
	auto aModInfo = registry->getIModInformation();
	if (!aModInfo || !aModInfo->hasStateExtensions() || !aModInfo->hasAlmanacDemos())
	{
		return false;
	}
	if (!UIAudio::Register(registry) || !CursorExample::Register(registry)) return false;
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
	if (PeashooterExample::Enable && !PeashooterExample::Register(registry)) return false;
	registry->RegisterPlantEvent(new MyPlantEvent());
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
	// 按稳定标识查找本次运行的实际编号，调整注册顺序也能找到出怪用的僵尸。
	int aZombieType = gIModInformation->getNewZombieType("WaveZombie");
	if (aZombieType < NUM_ZOMBIE_TYPES) return false;
	registry->RegisterZombieEvent(new MyZombieEvent(aZombieType));
	if (registry->RegisterNewMiniGame(new MyMiniGame(aZombieType)) < 0 ||
		registry->RegisterNewMiniGame(new MyConveyorGame()) < 0 ||
		registry->RegisterNewMiniGame(new MySurvivalGame(aZombieType)) < 0 ||
		registry->RegisterNewMiniGame(new MyHillsGame()) < 0)
	{
		return false;
	}
	// 在现有关卡后追加，保持前面各关在选关页的位置。
	if (!ExampleHooks::Register(registry)) return false;
	auto aResource = aModInfo->getIModResource();
	if (!aResource || aResource->GetVTableVersion() < 2) return false;
	bool canResumeMusic = aModInfo->isModLoaded("pvz:ModAPI>=6");
	if (registry->RegisterNewMiniGame(new MusicTestGame(aResource, UIAudio::gTune, canResumeMusic)) < 0) return false;
	return ObjectExamples::Register(registry) && ExampleEvents::Register(registry) && BoardApiTest::Register(registry);
}