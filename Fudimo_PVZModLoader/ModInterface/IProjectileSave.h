#pragma once
#include "Internal/ModInterface.h"
#include <stdint.h>
#include "../PVZ/Projectile.h"
#include "IExtraClass.h"

class IProjectileSave : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 保存数据
	/// </summary>
	/// <param name="theSavingData">设置要保存的数据指针</param>
	/// <param name="theSize">设置保存大小</param>
	virtual void SavingData(uint8_t*& theSavingData, int& theSize, Projectile* theProjectile, IExtraClass* theIExtraClass) = 0;
	/// <summary>
	/// 释放保存时设置的数据指针
	/// </summary>
	/// <param name="theSavingData">保存时设置的数据指针</param>
	virtual void SavingDataFree(uint8_t* theSavingData) = 0;
	/// <summary>
	/// 读取数据 
	/// </summary>
	/// <param name="theReadingData">读取的数据</param>
	/// <param name="theSize">读取大小</param>
	virtual void ReadingData(uint8_t* theReadingData, int theSize, Projectile* theProjectile, IExtraClass* theIExtraClass) = 0;
};