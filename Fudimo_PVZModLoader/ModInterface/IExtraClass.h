#pragma once
#include "Internal/ModInterface.h"

class IExtraClass : public ModInterface
{
private:
    //请不要随便修改此值！！！
    constexpr static int VTableVersion = 1;
public:
    virtual int GetVTableVersion() override { return VTableVersion; }
};

