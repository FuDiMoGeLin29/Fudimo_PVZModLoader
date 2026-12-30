#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "../PVZ/Lawn/SeedPacket.h"

class Board;
namespace Sexy { class Graphics; }

// 卡槽事件。传入的卡片属于当前 SeedBank，传送带移动、重新选卡或读档后不要保留其地址。
class ISeedPacketEvent : public ModInterface
{
private:
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }

	// 数值按优先级依次传递。这里可能每帧多次查询，请勿在查询时扣费、计数或再次查询同一值。
	// 阳光在 Plant::GetCost 之后、生存无尽升级卡加价前修改。冷却单位与 PlantDefinition 相同。
	virtual void GetPlantCost(Board* theBoard, SeedType theType, SeedType theImitater, int& theCost) {}
	virtual void GetRefreshTime(SeedType theType, SeedType theImitater, int& theTime) {}

	// 原版检查和直接点击均会先询问。false 禁止拿起，true 仍需通过原版检查。
	virtual bool CanPickUp(SeedPacket* thePacket) { return true; }
	// 返回 true 接管本次点击、绘制或冷却完成闪光，停止后续分发及原处理。
	virtual bool MouseDown(SeedPacket* thePacket) { return false; }
	virtual bool Draw(SeedPacket* thePacket, Sexy::Graphics* g) { return false; }
	virtual bool FlashIfReady(SeedPacket* thePacket) { return false; }

	virtual void Update(SeedPacket* thePacket) {}
	// 已成功使用，在原版开始冷却或移除传送带卡片之前调用。
	virtual void WasPlanted(SeedPacket* thePacket) {}

	// v2。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 2;
	virtual bool OnSeedPacketStage(SeedPacket* theSeedPacket, const SeedPacketEventContext& theEvent) { return false; }
};
