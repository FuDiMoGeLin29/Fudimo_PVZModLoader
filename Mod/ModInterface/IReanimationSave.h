#pragma once
#include "Internal/ModInterface.h"
#include <stdint.h>
#include "../PVZ/TodLib/Reanimator.h"
#include "IObjectSave.h"

// 读档时先恢复动画定义和轨道，再对仍然存在的动画调用 ReadingData。
using IReanimationSave = IObjectSave<Reanimation>;