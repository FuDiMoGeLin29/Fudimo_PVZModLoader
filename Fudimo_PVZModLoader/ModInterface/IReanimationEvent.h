#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Reanimator.h"
#include "IExtraClass.h"

class IReanimationEvent : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//返回需要指定事件的动画类型
	virtual int getReanimationType() = 0;
	virtual void Initialize(Reanimation* theReanim, IExtraClass* theIExtraClass) {}
	virtual void Update(Reanimation* theReanim, IExtraClass* theIExtraClass) {}
};