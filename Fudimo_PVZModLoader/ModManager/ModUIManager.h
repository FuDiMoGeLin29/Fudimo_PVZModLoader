#pragma once
#include "../ModInterface/IUIExtension.h"

class ModInformation;

namespace ModUIManager
{
	bool Register(UIScreen theType, IUIExtension* theExtension, ModInformation* theMod);
	bool Init();
}
