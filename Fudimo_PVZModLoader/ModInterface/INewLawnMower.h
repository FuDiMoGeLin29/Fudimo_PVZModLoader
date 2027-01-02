#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/LawnMowerDefinition.h"
#include "IExtraClass.h"
#include "../PVZ/Lawn/LawnMower.h"

namespace Sexy
{
	class Graphics;
	class Image;
}

/// <summary>
/// 定义新增小推车的数据和运行时行为。
/// </summary>
/// <remarks>通过 IObjectRegistry::RegisterNewLawnMower 注册，每个接口实例对应一种类型。</remarks>
class INewLawnMower : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 6;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 6。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 在小推车更新时处理本帧逻辑。
	/// </summary>
	/// <param name="theLawnMower">触发回调的小推车。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Update(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在小推车被移除时处理实例清理。
	/// </summary>
	/// <param name="theLawnMower">触发回调的小推车。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Die(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在小推车初始化时设置实例状态。
	/// </summary>
	/// <param name="theLawnMower">触发回调的小推车。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Initialize(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 绘制此类型的小推车。
	/// </summary>
	/// <param name="theLawnMower">触发回调的小推车。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(LawnMower* theLawnMower, IExtraClass* theIExtraClass, Sexy::Graphics* g) {}
	/// <summary>
	/// 在小推车启动时处理状态切换。
	/// </summary>
	/// <param name="theLawnMower">触发回调的小推车。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void StartMower(LawnMower* theLawnMower, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 提供此小推车类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，返回 nullptr 时按同类对象的注册顺序识别。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() { return nullptr; }
	/// <summary>
	/// 为加载器提供小推车定义表的初始数据。
	/// </summary>
	/// <returns>小推车的类型参数，类型编号由加载器在建表时写入。</returns>
	/// <remarks>定义中引用的动画轨道名称须在 Mod 运行期间保持有效。</remarks>
	virtual LawnMowerDefinition GetLawnMowerDefinition() { return {}; }

	/// <summary>
	/// 首次生成小推车缓存帧时提供自定义图片。
	/// </summary>
	/// <param name="theType">要缓存的小推车类型。</param>
	/// <returns>由 Mod 或资源管理器持有的图片，返回 nullptr 使用默认绘制。</returns>
	/// <remarks>框架复制一帧到游戏缓存。默认画布 90×100。</remarks>
	virtual Sexy::Image* GetCachedImage(LawnMowerType theType) { return nullptr; }

	/// <summary>
	/// 调整小推车阴影的位置、大小和宽高比。
	/// </summary>
	/// <param name="theLawnMower">触发回调的小推车。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theOffsetX">可改写的水平偏移，单位为像素。</param>
	/// <param name="theOffsetY">可改写的垂直偏移，单位为像素。</param>
	/// <param name="theScale">同时作用于宽度和高度的缩放倍数。</param>
	/// <param name="theStretch">仅作用于宽度的附加拉伸倍数。</param>
	/// <remarks>偏移相对于小推车的 mPosX 和 mPosY。阴影宽度乘以 theScale × theStretch，高度乘以 theScale。</remarks>
	virtual void OverrideShadowOffsetAndScaleAndStretch(LawnMower* theLawnMower, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 6;
	/// <summary>
	/// 在小推车操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theLawnMower">触发回调的小推车。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnLawnMowerStage(LawnMower* theLawnMower, IExtraClass* theIExtraClass, const LawnMowerEventContext& theEvent) { return false; }
};
