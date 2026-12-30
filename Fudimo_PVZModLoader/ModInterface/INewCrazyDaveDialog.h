#pragma once
#include "Internal/ModInterface.h"
#include "Internal/CrazyDaveDialog.h"

class INewCrazyDaveDialog : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual int GetStepCount() = 0;
	// 进入步骤和恢复存档时读取。不要在这里发奖或创建对象。返回的文本须保持有效至本次读取完成。
	virtual CrazyDaveStep GetStep(Board* theBoard, int theStep) = 0;
	// 不兼容地修改步骤含义或顺序时递增。旧进度不会应用到新脚本上。
	virtual int GetSaveVersion() { return 1; }
	virtual void OnStepBegin(Board* theBoard, int theStep, bool theRestored) {}
	// 正常游戏每帧调用，菜单暂停时停止。返回 true 立即完成本步。
	virtual bool UpdateStep(Board* theBoard, int theStep, int theTicks) { return false; }
	virtual void OnStepEnd(Board* theBoard, int theStep) {}
	virtual void OnEnd(Board* theBoard, bool theCompleted) {}
};
