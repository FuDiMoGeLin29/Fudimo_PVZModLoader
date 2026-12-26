#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/TodLib/Trail.h"

// 可作为独立拖尾加入场地绘制队列，也可通过 AttachTrail 交给原版附件系统。
class INewTrail : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	int GetVTableVersion() override { return VTableVersion; }
	virtual const char* GetTypeId() = 0;
	// 提供相对路径，或返回 { TRAIL_ICE, nullptr } 从原版冰迹生成独立定义。
	virtual TrailParams GetTrailParams() = 0;
	virtual void InitializeDefinition(TrailDefinition* theDefinition) {}
	virtual void Update(Trail* theTrail) {}
	virtual bool Draw(Trail* theTrail, Sexy::Graphics* g) { return false; }
	virtual void OnLoaded(Trail* theTrail) {}
};
