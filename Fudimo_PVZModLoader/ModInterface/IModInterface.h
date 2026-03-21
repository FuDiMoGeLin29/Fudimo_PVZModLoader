#pragma once
#include "Internal/ModInterface.h"

class ModInformation;

class IModInterface : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual int getModCount() = 0;
	virtual ModInformation* getModInformation(int index) = 0;
	virtual ModInformation* getModInformation(const char* theModId) = 0;
};

