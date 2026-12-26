#pragma once
#include <vector>
#include "../PVZ/Zombie.h"

class Board;
class ZombieAllowedLevels;
struct ZombiePicker;

class NewZombieManager
{
public:
	static void InitNewZombie();
	static ZombieAllowedLevels* GetAllowedLevels(int theType);
	static int* GetPickerCount(const ZombiePicker* thePicker, int theType, bool theAllWaves);
	static ZombieType GetBaseType(ZombieType theType);
	static int GetRegisteredCount();
	static int GetRegisteredType(int theIndex);
	static int GetRegisteredBaseType(int theIndex);
	//Board 内只保存前 100 种的出怪许可，超出部分按场地保存。
	static std::vector<unsigned char>& GetExtraZombieAllowed(Board* theBoard);
	static void FreeExtraZombieAllowed(Board* theBoard);
};
