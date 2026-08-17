#pragma once
#include "Internal/ModInterface.h"
#include <stdint.h>
#include "IExtraClass.h"

template<typename T>
class IObjectSave : public ModInterface {
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 保存数据
	/// </summary>
	/// <param name="theSavingData">返回要保存的数据</param>
	/// <param name="theSize">返回保存的数据大小</param>
	/// <param name="theObject">要保存的对象</param>
	/// <param name="theIExtraClass">额外类虚表</param>
	virtual void SavingData(_Out_ uint8_t*& theSavingData, _Out_ int& theSize, T* theObject, IExtraClass* theIExtraClass) = 0;
	/// <summary>
	/// 释放保存时返回的数据
	/// </summary>
	/// <param name="theSavingData">保存时返回的数据</param>
	virtual void SavingDataFree(uint8_t* theSavingData) = 0;
	/// <summary>
	/// 读取数据 
	/// </summary>
	/// <param name="theReadingData">读取的数据</param>
	/// <param name="theSize">读取大小</param>
	/// <param name="theObject">要保存的对象</param>
	/// <param name="theIExtraClass">额外类虚表</param>
	virtual void ReadingData(uint8_t* theReadingData, int theSize, T* theObject, IExtraClass* theIExtraClass) = 0;
};