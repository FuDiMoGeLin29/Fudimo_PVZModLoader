#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Board.h"

// 只在 Collect 调用期间有效。每次 Add 添加一项，按原版 mZPos 参加全场排序。
class IRenderQueue : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual void Add(int theRenderOrder, unsigned int theValue = 0) = 0;
};

// 适用于同一对象的阴影、前景、攻击范围或独立界面层。渲染项仅存活到本次绘制结束。
class INewRenderItem : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 注册时读取一次。默认使用世界坐标，界面层返回 true 可避免摄像机平移、缩放。
	virtual bool IsScreenSpace() { return false; }
	virtual void Collect(Board* theBoard, IRenderQueue* theQueue) = 0;
	// theItem.mModValue 即 Add 的第二个参数。传递对象 ID 时应在此处重新检查对象是否存活。
	virtual void Draw(Board* theBoard, Sexy::Graphics* g, const RenderItem& theItem) = 0;
};
