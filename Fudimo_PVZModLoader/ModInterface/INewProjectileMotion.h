#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Projectile.h"

// 可直接赋给原版或新增子弹的 mMotionType。无需另外注册子弹类型。
class INewProjectileMotion : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 修改 mPosX、mPosY、mPosZ 等。返回 true 继续原版重力、碰撞和高地检查。
	// 返回 false 表示本帧自行处理碰撞。两种方式都保留帧动画、影子和挂件同步。
	virtual bool UpdateMotion(Projectile* theProjectile) = 0;
};
