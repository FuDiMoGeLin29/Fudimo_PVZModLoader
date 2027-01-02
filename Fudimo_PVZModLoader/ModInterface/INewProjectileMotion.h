#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Projectile.h"

/// <summary>
/// 自定义子弹的运动方式。
/// </summary>
/// <remarks>可直接赋给原版或新增子弹的 mMotionType，无需另外登记子弹类型。</remarks>
class INewProjectileMotion : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此子弹弹道类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 更新子弹位置和弹道。
	/// </summary>
	/// <param name="theProjectile">触发回调的子弹。</param>
	/// <returns>返回 true 继续原版重力、碰撞和高地检查，返回 false 时由 Mod 自行处理本帧碰撞。</returns>
	/// <remarks>可修改 mPosX、mPosY 和 mPosZ。两种返回值都会保留帧动画、阴影与挂件同步。</remarks>
	virtual bool UpdateMotion(Projectile* theProjectile) = 0;
};
