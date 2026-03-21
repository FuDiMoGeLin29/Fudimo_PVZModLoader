#pragma once
#include "ModInformation.h"

class ModManager
{
private:
    std::vector<ModInformation> mMods;
public:
    void LoadMods();
    std::vector<ModInformation>* GetMods();
};

