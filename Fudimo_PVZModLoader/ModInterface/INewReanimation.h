#pragma once
#include "Internal/ColorOverrider.h"
#include "Internal/ModInterface.h"


class INewReanimation : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
  
};