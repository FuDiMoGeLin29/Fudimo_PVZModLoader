#pragma once
#include "Internal/ModInterface.h"
#include "Internal/NewSpecialSeedCardDefinition.h"

class Board;

class INewSpecialSeedCard : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual NewSpecialSeedCardDefinition GetCardDef() = 0;
	virtual bool OnPlanting(Board* theBoard, int theGridX, int theGridY) { return false; };
	virtual bool IsShowInSeedPacket() { return true; };
	//同一个 Mod 的同类对象内保持唯一。未指定时沿用该类在 Mod 内的注册顺序。
	virtual const char* GetTypeId() { return nullptr; }
};
