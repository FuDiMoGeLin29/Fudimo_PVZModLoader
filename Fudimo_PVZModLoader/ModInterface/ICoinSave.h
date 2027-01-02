#pragma once
#include "Internal/ModInterface.h"
#include <stdint.h>
#include "../PVZ/Lawn/Coin.h"
#include "IObjectSave.h"

/// <summary>
/// 为每个掉落物实例提供存读档回调。
/// </summary>
/// <remarks>注册入口为 IObjectRegistry::RegisterCoinSave。保存缓冲区由实现方在 SavingDataFree 中释放。</remarks>
typedef IObjectSave<Coin> ICoinSave;