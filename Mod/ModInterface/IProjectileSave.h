#pragma once
#include "Internal/ModInterface.h"
#include <stdint.h>
#include "../PVZ/Lawn/Projectile.h"
#include "IObjectSave.h"

/// <summary>
/// 为每个子弹实例提供存读档回调。
/// </summary>
/// <remarks>注册入口为 IObjectRegistry::RegisterProjectileSave。保存缓冲区由实现方在 SavingDataFree 中释放。</remarks>
typedef IObjectSave<Projectile> IProjectileSave;