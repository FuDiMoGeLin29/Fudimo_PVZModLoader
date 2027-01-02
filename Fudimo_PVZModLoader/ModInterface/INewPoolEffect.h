#pragma once
#include "Internal/ModInterface.h"
#include "Internal/SceneEffectTypes.h"
#include "../PVZ/Lawn/PoolEffect.h"

class Board;
namespace Sexy { class Graphics; }

/// <summary>
/// 定义场地的水面效果。
/// </summary>
/// <remarks>用 Board::SetPoolEffectType 启用，即使背景没有原版水池也会收到绘制回调。</remarks>
class INewPoolEffect : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此水面效果类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 为当前场地准备水面效果。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="thePool">游戏管理的水面效果实例。</param>
	/// <param name="theLoading">从存档恢复时为 true。</param>
	virtual void Initialize(Board* theBoard, PoolEffect* thePool, bool theLoading) {}
	/// <summary>
	/// 更新水面效果。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="thePool">游戏管理的水面效果实例。</param>
	/// <remarks>原版负责推进计数，在水面冰冻、重新选卡和僵尸进家时暂停。</remarks>
	virtual void Update(Board* theBoard, PoolEffect* thePool) {}
	/// <summary>
	/// 在场地上绘制水面。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="thePool">游戏管理的水面效果实例。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>大地图使用世界坐标。如需原版水面，可在此调用 PoolEffectDraw。</remarks>
	virtual void Draw(Board* theBoard, PoolEffect* thePool, Sexy::Graphics* g) = 0;
	/// <summary>
	/// 结束当前水面效果并释放 Mod 为它分配的资源。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="thePool">游戏管理的水面效果实例。</param>
	virtual void Dispose(Board* theBoard, PoolEffect* thePool) {}
};
