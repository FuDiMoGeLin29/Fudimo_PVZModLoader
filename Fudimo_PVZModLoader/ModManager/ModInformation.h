#pragma once
#include <string>
#include <vector>
#include <Windows.h>

class ModInformation
{
public:
	std::string mModId;
    std::string mModName;
    std::string mModDescription;
    std::string mModAuthor;
    std::string mModVersion;
    HMODULE mModuleHandle;
    std::string mDllName;
    std::vector<std::string> mDependModIds;
    int mNewProjectileStartId;
};

