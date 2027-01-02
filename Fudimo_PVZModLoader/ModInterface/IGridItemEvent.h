#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/GridItem.h"

namespace Sexy
{
	class Graphics;
}

/// <summary>
/// 监听原版和新增场地物品的事件。
/// </summary>
/// <remarks>通过 IObjectRegistry::RegisterGridItemEvent 登记。按类型筛选需要处理的实例。</remarks>
class IGridItemEvent : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 3;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 3。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 指定此监听器关注的场地物品类型。
	/// </summary>
	/// <returns>要监听的运行时类型编号，返回 -1 监听所有类型。</returns>
	virtual int getGridItemType() { return -1; }
	/// <summary>
	/// 在场地物品更新时处理本帧逻辑。
	/// </summary>
	/// <param name="theGridItem">触发回调的场地物品。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Update(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在场地物品绘制时添加自定义内容。
	/// </summary>
	/// <param name="theGridItem">触发回调的场地物品。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(GridItem* theGridItem, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	/// <summary>
	/// 在场地物品被移除时处理实例清理。
	/// </summary>
	/// <param name="theGridItem">触发回调的场地物品。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Die(GridItem* theGridItem, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在场地物品初始化时设置实例状态。
	/// </summary>
	/// <param name="theGridItem">触发回调的场地物品。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Initialize(GridItem* theGridItem, IExtraClass* theIExtraClass) {}

	/// <summary>
	/// 调整场地物品阴影的位置、大小和宽高比。
	/// </summary>
	/// <param name="theGridItem">触发回调的场地物品。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theOffsetX">可改写的水平偏移，单位为像素。</param>
	/// <param name="theOffsetY">可改写的垂直偏移，单位为像素。</param>
	/// <param name="theScale">同时作用于宽度和高度的缩放倍数。</param>
	/// <param name="theStretch">仅作用于宽度的附加拉伸倍数。</param>
	/// <remarks>
	/// 偏移相对于罐子左上角或新增物品的 mPosX 和 mPosY。阴影宽度乘以 theScale × theStretch，高度乘以 theScale。新增场地物品默认缩放为 0。
	/// </remarks>
	virtual void OverrideShadowOffsetAndScaleAndStretch(GridItem* theGridItem, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 3;
	/// <summary>
	/// 在场地物品操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theGridItem">触发回调的场地物品。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnGridItemStage(GridItem* theGridItem, IExtraClass* theIExtraClass, const GridItemEventContext& theEvent) { return false; }
};
