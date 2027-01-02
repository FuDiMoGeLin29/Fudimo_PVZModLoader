#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/Coin.h"

namespace Sexy
{
	class Graphics;
}

/// <summary>
/// 监听原版和新增掉落物的事件。
/// </summary>
/// <remarks>通过 IObjectRegistry::RegisterCoinEvent 登记。按类型筛选需要处理的实例。</remarks>
class ICoinEvent : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 2;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 2。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 指定此监听器关注的掉落物类型。
	/// </summary>
	/// <returns>要监听的运行时类型编号，返回 -1 监听所有类型。</returns>
	virtual int getCoinType() { return -1; }
	/// <summary>
	/// 在掉落物更新时处理本帧逻辑。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Update(Coin* theCoin, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在掉落物绘制时添加自定义内容。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(Coin* theCoin, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	/// <summary>
	/// 在掉落物被移除时处理实例清理。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Die(Coin* theCoin, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在掉落物初始化时设置实例状态。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Initialize(Coin* theCoin, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在开始收集掉落物时接收通知。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <remarks>此时掉落物可能仍在飞向收集目标。</remarks>
	virtual void Collect(Coin* theCoin, IExtraClass* theIExtraClass) {}

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 2;
	/// <summary>
	/// 在掉落物操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnCoinStage(Coin* theCoin, IExtraClass* theIExtraClass, const CoinEventContext& theEvent) { return false; }
};
