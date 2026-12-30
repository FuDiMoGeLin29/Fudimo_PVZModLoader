#pragma once
#include "Internal/ColorOverrider.h"
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "../PVZ/TodLib/Reanimator.h"
#include "IExtraClass.h"

class INewReanimation : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 3;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual ReanimationParams GetReanimationParams() = 0;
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
	//默认以动画文件名识别。同一 Mod 多次注册同一文件时，可分别指定稳定的标识。
	// 读档时按 Mod ID 和动画标识查找当前类型。自定义标识应在本 Mod 内唯一，且不随加载顺序或版本改变。
	virtual const char* GetReanimationId() { return nullptr; }

	// v3。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 3;
	virtual bool OnReanimationStage(Reanimation* theReanimation, IExtraClass* theIExtraClass, const ReanimationEventContext& theEvent) { return false; }
};
