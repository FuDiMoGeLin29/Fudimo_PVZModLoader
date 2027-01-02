#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/CoinDefinition.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/Coin.h"
#include <cmath>

namespace Sexy
{
	class Graphics;
}

/// <summary>
/// 定义新增掉落物的数据和运行时行为。
/// </summary>
/// <remarks>通过 IObjectRegistry::RegisterNewCoin 注册，每个接口实例对应一种类型。</remarks>
class INewCoin : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 4;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 4。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 在掉落物更新时处理本帧逻辑。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Update(Coin* theCoin, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 绘制此类型的掉落物。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>自定义绘制时需自行应用 mScale，拾取时该值会随飞行动画变化。</remarks>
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
	/// 开始拾取时记录状态或启动收集效果。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <remarks>每次拾取只调用一次，mCollectX 和 mCollectY 记录屏幕起点。请在 ScoreCoin 中发放奖励。</remarks>
	virtual void Collect(Coin* theCoin, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 提供此掉落物类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，返回 nullptr 时按同类对象的注册顺序识别。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() { return nullptr; }

	/// <summary>
	/// 每帧指定收集飞行的终点。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theX">接收 mPosX 的目标横坐标。</param>
	/// <param name="theY">接收 mPosY 的目标纵坐标。</param>
	/// <remarks>使用 800×600 游戏画面坐标。默认在拾取位置结算。</remarks>
	virtual void GetCollectTarget(Coin* theCoin, IExtraClass* theIExtraClass, float& theX, float& theY)
	{
		theX = theCoin->mCollectX;
		theY = theCoin->mCollectY;
	}
	/// <summary>
	/// 更新正在收集的掉落物的位置与缩放。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theTargetX">目标的屏幕横坐标。</param>
	/// <param name="theTargetY">目标的屏幕纵坐标。</param>
	/// <returns>返回 true 表示到达目标并准备结算，返回 false 继续飞行。</returns>
	/// <remarks>默认使用阳光的飞行和缩放方式。可用从 1 开始的 mDisappearCounter 计算进度，更新位置和 mScale。</remarks>
	virtual bool UpdateCollected(Coin* theCoin, IExtraClass* theIExtraClass, float theTargetX, float theTargetY)
	{
		float aDeltaX = theTargetX - theCoin->mPosX;
		float aDeltaY = theTargetY - theCoin->mPosY;
		theCoin->mPosX += aDeltaX / 21.0f;
		theCoin->mPosY += aDeltaY / 21.0f;
		theCoin->mCollectionDistance = std::sqrt(aDeltaX * aDeltaX + aDeltaY * aDeltaY);
		float aScale = theCoin->mCollectionDistance * 0.05f;
		theCoin->mScale = ::GetCoinDefinition(theCoin->mType).mScale *
			(aScale < 0.5f ? 0.5f : (aScale > 1.0f ? 1.0f : aScale));
		return theCoin->mCollectionDistance < 8.0f;
	}
	/// <summary>
	/// 发放已收集掉落物的奖励。
	/// </summary>
	/// <param name="theCoin">触发回调的掉落物。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <remarks>到达目标或关卡结束提前结算时调用一次。此时已经执行 Die。</remarks>
	virtual void ScoreCoin(Coin* theCoin, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 为加载器提供掉落物定义表的初始数据。
	/// </summary>
	/// <returns>掉落物的类型参数，类型编号由加载器在建表时写入。</returns>
	/// <remarks>定义中引用的动画轨道名称须在 Mod 运行期间保持有效。</remarks>
	virtual CoinDefinition GetCoinDefinition() { return {}; }

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 4;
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
