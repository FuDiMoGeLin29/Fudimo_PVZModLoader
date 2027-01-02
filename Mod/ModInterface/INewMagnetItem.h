#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Plant.h"

/// <summary>
/// 定义被磁力菇吸走的物品外观和行为。
/// </summary>
/// <remarks>物品存在 Plant::mMagnetItems 中，飞行和充能完毕后的清理由原版处理。</remarks>
class INewMagnetItem : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此磁力菇吸附物类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 吸附物进入磁力菇的物品槽时设置初始状态。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theItem">磁力菇当前持有的吸附物。</param>
	/// <param name="theSource">被吸走装备的僵尸。</param>
	virtual void Initialize(Plant* thePlant, MagnetItem* theItem, Zombie* theSource) {}
	/// <summary>
	/// 更新已被磁力菇吸走的物品。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theItem">磁力菇当前持有的吸附物。</param>
	virtual void Update(Plant* thePlant, MagnetItem* theItem) {}
	/// <summary>
	/// 在磁力菇附近绘制吸附物。
	/// </summary>
	/// <param name="thePlant">触发回调的植物。</param>
	/// <param name="theItem">磁力菇当前持有的吸附物。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>画布原点位于植物，物品的 mPosX 和 mPosY 使用场地坐标。</remarks>
	virtual void Draw(Plant* thePlant, MagnetItem* theItem, Sexy::Graphics* g) = 0;
};
