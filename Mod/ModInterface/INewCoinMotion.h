#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Coin.h"

/// <summary>
/// 自定义掉落物的初始运动和下落行为。
/// </summary>
/// <remarks>可将注册类型传给 Board::AddCoin 或 Coin::CoinInitialize，拾取和奖励结算仍按掉落物流程处理。</remarks>
class INewCoinMotion : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此掉落物运动方式类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 在注册时选择原版的初始运动规则。
	/// </summary>
	/// <returns>用于计算初始速度、落点及落地行为的 CoinMotion。</returns>
	virtual CoinMotion GetBaseMotion() { return COIN_MOTION_COIN; }
	/// <summary>
	/// 在掉落物创建时调整运动初值。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	virtual void Initialize(Coin* theCoin) {}
	/// <summary>
	/// 处理掉落物本帧的下落。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <returns>返回 true 接管本帧下落，返回 false 继续原版移动、触地与消失计时。</returns>
	/// <remarks>只需调整速度时可先修改速度再返回 false。</remarks>
	virtual bool UpdateFall(Coin* theCoin) = 0;
};
