#pragma once
#include "ModInformation.h"
#include "../PVZ/TodLib/TodStringFile.h"

namespace NewStringManager
{
	const char* Register(const char* theName, const char* theText, ModInformation* theMod);
	const char* Register(const TodStringListFormat& theFormat, ModInformation* theMod);
	void Load();
	bool Init();
}
