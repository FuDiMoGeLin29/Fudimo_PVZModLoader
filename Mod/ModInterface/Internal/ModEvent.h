#pragma once
#include "EventStages.h"
#include "ModInterface.h"
#include "ModType.h"

enum class ModEventKind
{
	Plant, Projectile, Zombie, Reanimation, LawnMower, Coin, GridItem, Board, SeedPacket, Custom, Count
};

enum class ModEventDecision
{
	Default, // 保持此前的决定
	Allow,   // 允许继续，包括撤销此前的取消
	Deny     // 取消本阶段剩余的原版操作
};

using ModEventToken = unsigned long long;

struct ModEventSubscription
{
	ModEventKind mKind = ModEventKind::Custom;
	int mStage = -1;                        // 对应 XxxEventStage。-1 订阅该类全部阶段
	int mType = -1;                         // -1 匹配全部类型。Board 和 Custom 没有类型编号
	const char* mName = nullptr;            // 自定义事件名
	int mMinVersion = 1;                    // 自定义数据的最低接口版本
	EventPriority mPriority = EventPriority::Normal;
	bool mReceiveCancelled = false;
	bool mObserveResult = false;            // 仅在本轮分发结束后接收 OnResult，不能改写决定
	bool mProfile = false;                  // 按订阅单独统计回调耗时
};

struct ModEventContext
{
	ModEventKind mKind;
	int mStage;
	int mType;
	void* mObject;                         // Custom 和无实例的卡牌查询中可能为空
	const void* mContext;                  // 仅在回调内有效
	const char* mName;
	ModInterface* mData;
	ModEventDecision mDecision = ModEventDecision::Default;

	bool IsCancelled() const { return mDecision == ModEventDecision::Deny; }
#define FUDIMO_EVENT_CONTEXT(Name) \
	const Name##EventContext* Get##Name##Context() const \
	{ return mKind == ModEventKind::Name ? static_cast<const Name##EventContext*>(mContext) : nullptr; }
	FUDIMO_EVENT_CONTEXT(Plant)
	FUDIMO_EVENT_CONTEXT(Projectile)
	FUDIMO_EVENT_CONTEXT(Zombie)
	FUDIMO_EVENT_CONTEXT(Reanimation)
	FUDIMO_EVENT_CONTEXT(LawnMower)
	FUDIMO_EVENT_CONTEXT(Coin)
	FUDIMO_EVENT_CONTEXT(GridItem)
	FUDIMO_EVENT_CONTEXT(Board)
	FUDIMO_EVENT_CONTEXT(SeedPacket)
#undef FUDIMO_EVENT_CONTEXT
};

struct ModEventStatistics
{
	unsigned long long mCalls = 0;
	unsigned long long mCancelled = 0;
	unsigned long long mTotalMicroseconds = 0;
	unsigned long long mMaxMicroseconds = 0;
};
