#pragma once
#include "../PVZForward.h"

bool GetD3D8AdapterInfo2(GUID& theGUID, std_string_PVZ& theDriver, std_string_PVZ& theDescription);  // 0x59A9B0

namespace Sexy { bool GetD3D8AdapterInfo(GUID& theGUID, std_string_PVZ& theDriver, std_string_PVZ& theDescription); }  // 0x59AAB0
