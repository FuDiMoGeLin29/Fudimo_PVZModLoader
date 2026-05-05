// Mod.cpp : 定义 DLL 的导出函数。
//

#include "pch.h"
#include "framework.h"
#include "Mod.h"
#include "GameNewOperator.h"
#include"ModInterface/ModInterfaceIncludes.h"
#include "PVZ/PVZ.h"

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
	return "Example Mod";
}
MOD_API const char* ModDescription()
{
	return "This is a Example Mod";
}
MOD_API const char* ModAuthor()
{
	return "Johnson";
}
MOD_API const char* ModVersion()
{
	return "1.0.0";
}

MOD_API void DependModIds(const char*** outIds, int* outCount)
{
	//static const char* theDependModIds[] = {
	//	//"ModA","ModB","ModC"
	//};
	//*outIds = theDependModIds;
	*outCount = 0;
}

int gNewProjectileStartId;

class MyNewProjectile : public INewProjectile
{
public:
	ProjectileDefinition GetProjectileDef() override
	{
		return { (ProjectileType)gNewProjectileStartId,0,114514 };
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
	}
	void OverrideColor(Projectile* theProjectile, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) override
	{
		theColorOverride.mFilterEffect = FILTER_EFFECT_WASHED_OUT;
	}
};

MOD_API bool ModInit(IObjectRegistry* registry)
{
	gNewProjectileStartId = registry->getNewProjectileStartId();
	registry->RegisterProjectile(new MyNewProjectile());
	registry->RegistryHookBegin((LPVOID)0x004672CA, [](IRegister& reg) {
		Projectile* projectile = (Projectile*)reg.ecx;
		Board* board = projectile->mBoard;
		Projectile* aAddedProjectile = board->AddProjectile(projectile->mX, projectile->mY, projectile->mRenderOrder, projectile->mRow, (ProjectileType)gNewProjectileStartId);
		});
	return true;
}