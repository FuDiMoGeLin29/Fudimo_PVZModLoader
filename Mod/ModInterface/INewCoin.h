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

class INewCoin : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 4;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual void Update(Coin* theCoin, IExtraClass* theIExtraClass) {}
	virtual void Draw(Coin* theCoin, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	virtual void Die(Coin* theCoin, IExtraClass* theIExtraClass) {}
	virtual void Initialize(Coin* theCoin, IExtraClass* theIExtraClass) {}
	//开始拾取时调用一次。mCollectX/Y 为屏幕上的起点，奖励放在 ScoreCoin 中发放。
	virtual void Collect(Coin* theCoin, IExtraClass* theIExtraClass) {}
	//同一个 Mod 的同类对象内保持唯一。未指定时沿用该类在 Mod 内的注册顺序。
	virtual const char* GetTypeId() { return nullptr; }

	//每帧给出 mPosX/Y 的目标（800×600 游戏画面坐标）。默认在拾取位置结算。
	virtual void GetCollectTarget(Coin* theCoin, IExtraClass* theIExtraClass, float& theX, float& theY)
	{
		theX = theCoin->mCollectX;
		theY = theCoin->mCollectY;
	}
	//默认使用原版阳光的飞行和缩放。重写时可根据 mDisappearCounter（从 1 开始）
	//更新位置和 mScale，返回 true 表示到达。自定义 Draw 需要自行应用 mScale。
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
	//到达或原版结束关卡提前结算时调用一次。与原版相同，此时已执行 Die。
	virtual void ScoreCoin(Coin* theCoin, IExtraClass* theIExtraClass) {}
	// 类型参数，返回的轨道名应在 Mod 运行期间保持有效。
	virtual CoinDefinition GetCoinDefinition() { return {}; }

	// v4。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 4;
	virtual bool OnCoinStage(Coin* theCoin, IExtraClass* theIExtraClass, const CoinEventContext& theEvent) { return false; }
};
