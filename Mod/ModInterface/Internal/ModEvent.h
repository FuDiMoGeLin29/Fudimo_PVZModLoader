#pragma once
#include "EventStages.h"
#include "ModInterface.h"
#include "ModType.h"

/// <summary>
/// 事件分发和订阅时使用的类别。
/// </summary>
enum class ModEventKind
{
	/// <summary>植物事件。</summary>
	Plant,
	/// <summary>子弹事件。</summary>
	Projectile,
	/// <summary>僵尸事件。</summary>
	Zombie,
	/// <summary>动画事件。</summary>
	Reanimation,
	/// <summary>小推车事件。</summary>
	LawnMower,
	/// <summary>掉落物事件。</summary>
	Coin,
	/// <summary>场地物品事件。</summary>
	GridItem,
	/// <summary>场地事件。</summary>
	Board,
	/// <summary>卡片事件。</summary>
	SeedPacket,
	/// <summary>按名称分发的自定义事件。</summary>
	Custom,
	/// <summary>事件类别总数，不可订阅。</summary>
	Count
};

/// <summary>
/// 监听器对当前事件阶段作出的决定。
/// </summary>
enum class ModEventDecision
{
	/// <summary>保留此前的决定。</summary>
	Default,
	/// <summary>允许继续执行，也可撤销此前的取消决定。</summary>
	Allow,
	/// <summary>取消当前阶段剩余的原版操作。</summary>
	Deny
};

/// <summary>标识一次事件订阅，供退订和查询统计使用。0 表示订阅失败。</summary>
typedef unsigned long long ModEventToken;

/// <summary>
/// 配置事件筛选、监听顺序和统计选项。
/// </summary>
struct ModEventSubscription
{
	/// <summary>要订阅的事件类别，默认是自定义事件。</summary>
	ModEventKind mKind = ModEventKind::Custom;
	/// <summary>对应类别的 XxxEventStage 数值，-1 匹配全部阶段。自定义事件必须为 -1。</summary>
	int mStage = -1;
	/// <summary>要匹配的对象类型编号，-1 匹配全部。Board 和 Custom 必须为 -1。</summary>
	int mType = -1;
	/// <summary>自定义事件名称。订阅内置事件时保持 nullptr。</summary>
	const char* mName = nullptr;
	/// <summary>自定义事件携带的数据接口必须满足的最低版本，至少为 1。</summary>
	int mMinVersion = 1;
	/// <summary>回调优先级，同优先级按注册顺序执行。</summary>
	EventPriority mPriority = EventPriority::Normal;
	/// <summary>事件已被取消时是否仍接收 OnEvent，以便观察或撤销取消。</summary>
	bool mReceiveCancelled = false;
	/// <summary>仅在本轮分发结束时接收 OnResult，不参与决定。</summary>
	bool mObserveResult = false;
	/// <summary>是否为此订阅单独统计回调次数和耗时。</summary>
	bool mProfile = false;
};

/// <summary>
/// 监听器收到的事件信息和当前决定。
/// </summary>
/// <remarks>对象、阶段上下文和自定义数据仅供本次回调使用。</remarks>
struct ModEventContext
{
	/// <summary>本次事件的类别，决定应调用哪个 Get…Context 方法。</summary>
	ModEventKind mKind;
	/// <summary>当前阶段在对应事件阶段枚举中的值。</summary>
	int mStage;
	/// <summary>触发事件的对象类型编号，无类型编号时为 -1。</summary>
	int mType;
	/// <summary>当前对象。自定义事件和无实例的卡片查询中可能为 nullptr。</summary>
	void* mObject;
	/// <summary>本次回调的阶段上下文，优先使用对应类型的访问函数读取。</summary>
	const void* mContext;
	/// <summary>自定义事件的名称。</summary>
	const char* mName;
	/// <summary>自定义事件携带的数据接口。</summary>
	ModInterface* mData;
	/// <summary>到当前监听器为止已经生效的决定。</summary>
	ModEventDecision mDecision = ModEventDecision::Default;

	/// <summary>
	/// 检查当前阶段是否处于取消状态。
	/// </summary>
	/// <returns>当前决定为 Deny 时返回 true，后续监听器仍可用 Allow 撤销取消。</returns>
	bool IsCancelled() const { return mDecision == ModEventDecision::Deny; }
#define FUDIMO_EVENT_CONTEXT(Name) \
	const Name##EventContext* Get##Name##Context() const \
	{ return mKind == ModEventKind::Name ? static_cast<const Name##EventContext*>(mContext) : nullptr; }
	/// <summary>
	/// 读取植物事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 Plant 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(Plant)
	/// <summary>
	/// 读取子弹事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 Projectile 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(Projectile)
	/// <summary>
	/// 读取僵尸事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 Zombie 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(Zombie)
	/// <summary>
	/// 读取动画事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 Reanimation 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(Reanimation)
	/// <summary>
	/// 读取小推车事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 LawnMower 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(LawnMower)
	/// <summary>
	/// 读取掉落物事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 Coin 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(Coin)
	/// <summary>
	/// 读取场地物品事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 GridItem 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(GridItem)
	/// <summary>
	/// 读取场地事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 Board 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(Board)
	/// <summary>
	/// 读取卡片事件的阶段上下文。
	/// </summary>
	/// <returns>本次回调中有效的只读上下文。事件类别与 SeedPacket 不匹配或缺少上下文时返回 nullptr。</returns>
	FUDIMO_EVENT_CONTEXT(SeedPacket)
#undef FUDIMO_EVENT_CONTEXT
};

/// <summary>
/// 启用 mProfile 后按单个订阅累计的执行统计。
/// </summary>
struct ModEventStatistics
{
	/// <summary>实际调用监听器的次数。</summary>
	unsigned long long mCalls = 0;
	/// <summary>监听器回调结束时事件处于取消状态的次数。</summary>
	unsigned long long mCancelled = 0;
	/// <summary>该订阅所有回调的累计耗时，单位为微秒。</summary>
	unsigned long long mTotalMicroseconds = 0;
	/// <summary>该订阅单次回调的最长耗时，单位为微秒。</summary>
	unsigned long long mMaxMicroseconds = 0;
};
