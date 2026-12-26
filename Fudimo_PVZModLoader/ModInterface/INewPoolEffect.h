#pragma once
#include "Internal/ModInterface.h"
#include "Internal/SceneEffectTypes.h"
#include "../PVZ/Lawn/PoolEffect.h"

class Board;
namespace Sexy { class Graphics; }

// 通过 Board::SetPoolEffectType 启用。即使当前背景没有原版水池，也会收到绘制回调。
class INewPoolEffect : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual void Initialize(Board* theBoard, PoolEffect* thePool, bool theLoading) {}
	// 计数由游戏推进，冰冻水面、重新选卡和僵尸进家时停止。
	virtual void Update(Board* theBoard, PoolEffect* thePool) {}
	// 大地图使用世界坐标，可主动调用 PoolEffectDraw 重用原版水面。
	virtual void Draw(Board* theBoard, PoolEffect* thePool, Sexy::Graphics* g) = 0;
	virtual void Dispose(Board* theBoard, PoolEffect* thePool) {}
};
