// Mod.cpp : 定义 DLL 的导出函数。
//

#include "pch.h"
#include "framework.h"
#include "Mod.h"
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

IObjectRegistry* gObjectRegistry = nullptr;

Sexy::Image* IMAGE_XIAOHUI = nullptr;

IModInformation* gIModInformation = nullptr;

class MyNewProjectile : public INewProjectile
{
public:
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
	ReanimationParams GetReanimationParams() override
	{
		return { (ReanimationType)gNewReaimationStartType,"reanim\\test.reanim",0 };
	}
};

class MyPlant : public INewPlant
{
public:
	PlantDefinition GetPlantDef() override
	{
		return { (SeedType)gNewPlantStartType,nullptr, (ReanimationType)gNewReaimationStartType,0,100,750,PlantSubClass::SUBCLASS_SHOOTER,150,"TEST" };
	}
	ProjectileType GetFireProjectileType(Plant* thePlant, IExtraClass* theIExtraClass) override
	{
        return PROJECTILE_COBBIG;
	}
};

class MySpecialSeedCard : public INewSpecialSeedCard
{
public:
	NewSpecialSeedCardDefinition GetCardDef() override
	{
		LawnApp* aLawnApp = ReadPtr(LawnApp*, 0x6A9EC0);
		NewSpecialSeedCardDefinition aReturn;
		aReturn.mRefreshTime = 0;
		aReturn.mSunMoney = 1000;
		aReturn.mName = "小推车";
		aReturn.mTooltip = "可以碾压僵尸";
		if (aLawnApp->mReanimatorCache->mLawnMowers[LawnMowerType::LAWNMOWER_LAWN] == nullptr)
		{
			aLawnApp->mReanimatorCache->mLawnMowers[LawnMowerType::LAWNMOWER_LAWN] = ReanimatorCache::MakeCachedMowerFrame(LawnMowerType::LAWNMOWER_LAWN);
		}
		aReturn.mImage = aLawnApp->mReanimatorCache->mLawnMowers[LawnMowerType::LAWNMOWER_LAWN];
		aReturn.mImageOffset = Sexy::SexyVector2(-14, 42);
		aReturn.mImageScale = Sexy::SexyVector2(1, 1);
		return aReturn;
	}
	virtual bool OnPlanting(Board* theBoard, int theGridX, int theGridY)
	{
		LawnMower* theLawnMower = theBoard->mLawnMowers.DataArrayAlloc();
		theLawnMower->LawnMowerInitialize(theGridY);
		theLawnMower->mPosX = theBoard->GridToPixelX(theGridX, theGridY);
		return true;
	}
};


MOD_API bool ModInit(IObjectRegistry* registry)
{
	//MessageBoxA(nullptr, "ModInit", "ModInit", MB_OK);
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
	return true;
}