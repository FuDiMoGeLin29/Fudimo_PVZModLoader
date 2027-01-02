#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ZombieLoot.h"

class Zombie;

/// <summary>
/// 在原版确认可以掉落后调整僵尸的掉落列表。
/// </summary>
class ILootModifier : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
	/// <summary>
	/// 检查或修改僵尸的额外掉落物。
	/// </summary>
	/// <param name="theZombie">触发回调的僵尸。</param>
	/// <param name="theLoot">可写的掉落列表。mSkipOriginal 仅跳过后续原版随机掉落。</param>
	/// <remarks>关卡奖励和击败记录仍按原流程处理。</remarks>
	virtual void ModifyLoot(Zombie* theZombie, ZombieLoot& theLoot) = 0;
};
