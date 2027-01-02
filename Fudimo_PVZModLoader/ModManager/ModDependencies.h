#pragma once
#include "ModInformation.h"
#include "ModApi.h"

namespace ModDependencies
{
	// 先精确匹配旧版 ModId，找不到时再拆分版本约束。
	ModInformation* Find(std::vector<ModInformation>& theMods, const char* theDependency, bool* theValid = nullptr);
	bool Resolve(std::vector<ModInformation>& theMods, std::vector<ModInformation*>& theOrder, std::string& theError);
}
