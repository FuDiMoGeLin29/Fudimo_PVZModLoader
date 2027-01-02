#pragma once
#include "Internal/ColorOverrider.h"
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "../PVZ/TodLib/Reanimator.h"
#include "IExtraClass.h"

/// <summary>
/// 定义新增动画的数据和运行时行为。
/// </summary>
/// <remarks>通过 IObjectRegistry::RegisterNewReanimation 注册，每个接口实例对应一种类型。</remarks>
class INewReanimation : public ModInterface {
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
	/// 提供新增动画的加载参数。
	/// </summary>
	/// <returns>包含动画文件名和加载标志的 ReanimationParams。</returns>
	virtual ReanimationParams GetReanimationParams() = 0;
	/// <summary>
	/// 在动画初始化时设置实例状态。
	/// </summary>
	/// <param name="theReanim">当前动画实例。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Initialize(Reanimation* theReanim, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 在动画更新时处理本帧逻辑。
	/// </summary>
	/// <param name="theReanim">当前动画实例。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void Update(Reanimation* theReanim, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 绘制前调整动画的颜色、叠加效果和滤镜。
	/// </summary>
	/// <param name="theReanim">当前动画实例。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theColorOverride">用于设置颜色、叠加色等绘制选项的对象。</param>
	virtual void OverrideColor(Reanimation* theReanim, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) {}
	/// <summary>
	/// 绘制前调整动画的变换矩阵。
	/// </summary>
	/// <param name="theReanim">当前动画实例。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theMatrix">供本次绘制读写的变换矩阵。</param>
	virtual void OverrideMatrix(Reanimation* theReanim, IExtraClass* theIExtraClass, Sexy::SexyTransform2D& theMatrix) {}
	/// <summary>
	/// 为读档时的动画类型匹配提供固定名称。
	/// </summary>
	/// <returns>本 Mod 内唯一的动画标识，返回 nullptr 时使用动画文件名。</returns>
	/// <remarks>同一文件多次注册时应分别指定标识。读档按 ModId 和此标识匹配，请勿随版本或加载顺序改变。</remarks>
	virtual const char* GetReanimationId() { return nullptr; }

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 3;
	/// <summary>
	/// 在动画操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theReanimation">触发回调的动画实例。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnReanimationStage(Reanimation* theReanimation, IExtraClass* theIExtraClass, const ReanimationEventContext& theEvent) { return false; }
};
