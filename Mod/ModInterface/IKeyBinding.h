#pragma once
#include "Internal/ModInterface.h"

class Board;

class IKeyBinding : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
	// 局内可操作时触发，返回 true 消费按键。theKey 为配置中实际绑定的键值。
	virtual bool KeyDown(Board* theBoard, int theKey) = 0;
};
