#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "../PVZ/Lawn/SeedPacket.h"

class Board;
namespace Sexy { class Graphics; }

/// <summary>
/// 监听选卡和战斗时的卡片费用、冷却、拾取及绘制。
/// </summary>
/// <remarks>卡片属于当前 SeedBank。传送带移动、重新选卡或读档后须重新取得指针。</remarks>
class ISeedPacketEvent : public ModInterface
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

	/// <summary>
	/// 调整本次查询的阳光费用。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theType">卡片类型。</param>
	/// <param name="theImitater">模仿者所模仿的类型，普通卡片为 SEED_NONE。</param>
	/// <param name="theCost">可改写的阳光花费。</param>
	/// <remarks>在 Plant::GetCost 之后、生存无尽升级卡加价之前调用。每帧可能反复查询，请勿在此扣费、计数或递归查询同一值。</remarks>
	virtual void GetPlantCost(Board* theBoard, SeedType theType, SeedType theImitater, int& theCost) {}
	/// <summary>
	/// 调整本次查询的卡片冷却时间。
	/// </summary>
	/// <param name="theType">卡片类型。</param>
	/// <param name="theImitater">模仿者所模仿的类型，普通卡片为 SEED_NONE。</param>
	/// <param name="theTime">可改写的冷却时长，单位与 PlantDefinition 相同。</param>
	/// <remarks>按监听器优先级依次传递修改后的时间。每帧可能反复查询，请勿在此扣费、计数或递归查询同一值。</remarks>
	virtual void GetRefreshTime(SeedType theType, SeedType theImitater, int& theTime) {}

	/// <summary>
	/// 在原版拿卡检查和直接点击时判断是否允许拾取。
	/// </summary>
	/// <param name="thePacket">当前卡槽中的卡片，传送带移动或换卡后须重新获取。</param>
	/// <returns>返回 false 禁止拿起，返回 true 继续原版检查。</returns>
	virtual bool CanPickUp(SeedPacket* thePacket) { return true; }
	/// <summary>
	/// 处理卡片点击。
	/// </summary>
	/// <param name="thePacket">当前卡槽中的卡片，传送带移动或换卡后须重新获取。</param>
	/// <returns>返回 true 停止后续分发和原版点击处理，返回 false 继续。</returns>
	virtual bool MouseDown(SeedPacket* thePacket) { return false; }
	/// <summary>
	/// 在原版绘制前处理卡片外观。
	/// </summary>
	/// <param name="thePacket">当前卡槽中的卡片，传送带移动或换卡后须重新获取。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 表示已接管绘制，返回 false 继续后续分发和原版绘制。</returns>
	virtual bool Draw(SeedPacket* thePacket, Sexy::Graphics* g) { return false; }
	/// <summary>
	/// 处理卡片冷却完成时的闪光。
	/// </summary>
	/// <param name="thePacket">当前卡槽中的卡片，传送带移动或换卡后须重新获取。</param>
	/// <returns>返回 true 接管闪光效果，返回 false 继续后续分发和原版处理。</returns>
	virtual bool FlashIfReady(SeedPacket* thePacket) { return false; }

	/// <summary>
	/// 在卡片更新时执行本帧逻辑。
	/// </summary>
	/// <param name="thePacket">当前卡槽中的卡片，传送带移动或换卡后须重新获取。</param>
	virtual void Update(SeedPacket* thePacket) {}
	/// <summary>
	/// 在卡片已使用、原版开始冷却或移除传送带卡片之前执行。
	/// </summary>
	/// <param name="thePacket">当前卡槽中的卡片，传送带移动或换卡后须重新获取。</param>
	virtual void WasPlanted(SeedPacket* thePacket) {}

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 2;
	/// <summary>
	/// 在卡片操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theSeedPacket">当前卡片，仅查询花费或冷却等数值时可能为 nullptr。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnSeedPacketStage(SeedPacket* theSeedPacket, const SeedPacketEventContext& theEvent) { return false; }
};
