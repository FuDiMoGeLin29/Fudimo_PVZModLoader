#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class FMOD_INSTANCE
{
public:

};
}

void CheckFModFunction(unsigned int theFunc, const char* theName);  // 0x5C9980

namespace Sexy { void LoadFModDLL(); }  // 0x5C9DA0

namespace Sexy { void FreeFModDLL(); }  // 0x5C9E00
