#pragma once
#include "Internal/ColorOverrider.h"
#include "Internal/ModInterface.h"
#include "../PVZ/Reanimator.h"
#include "IExtraClass.h"

class INewReanimation : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual ReanimationParams GetReanimationParams() = 0;
	virtual void Initialize(Reanimation* theReanim, IExtraClass* theIExtraClass) {}
	virtual void Update(Reanimation* theReanim, IExtraClass* theIExtraClass) {}
};