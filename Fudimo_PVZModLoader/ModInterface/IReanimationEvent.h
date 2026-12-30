#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "../PVZ/TodLib/Reanimator.h"
#include "IExtraClass.h"
#include "Internal/ColorOverrider.h"

class IReanimationEvent : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回需要指定事件的动画类型
	virtual int getReanimationType() = 0;
	virtual void Initialize(Reanimation* theReanim, IExtraClass* theIExtraClass) {}
	virtual void Update(Reanimation* theReanim, IExtraClass* theIExtraClass) {}
	/// <summary>
	/// 绘制前修改动画颜色
	/// </summary>
	virtual void OverrideColor(Reanimation* theReanim, IExtraClass* theIExtraClass, ColorOverrider& theColorOverride) {}
	/// <summary>
	/// 绘制前修改动画变换矩阵
	/// </summary>
	virtual void OverrideMatrix(Reanimation* theReanim, IExtraClass* theIExtraClass, Sexy::SexyTransform2D& theMatrix) {}

	// v2。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 2;
	virtual bool OnReanimationStage(Reanimation* theReanimation, IExtraClass* theIExtraClass, const ReanimationEventContext& theEvent) { return false; }
};