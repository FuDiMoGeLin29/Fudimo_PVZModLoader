#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/TodCommon.h"

// 可传入 TodCurveEvaluate、TodAnimateCurve 或轨道节点。返回插值比例，由原版换算起止值。
// Clamped 系列在区间外直接取端点。资源加载时也可能求值，请勿在回调中依赖关卡或主线程。
class INewCurve : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual float Evaluate(float theTime) = 0;
};
