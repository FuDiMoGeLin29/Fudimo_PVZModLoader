#pragma once
#include "Internal/ModInterface.h"
#include <stdint.h>
#include "IExtraClass.h"

/// <summary>
/// 在保存和读取时转换对象的自定义数据。
/// </summary>
/// <typeparam name="T">承载自定义数据的游戏对象或扩展状态类型。</typeparam>
/// <remarks>只写入可跨会话恢复的内容。由提供数据的 Mod 负责释放保存缓冲区，读取时请勿保留临时数据地址。</remarks>
template<typename T>
class IObjectSave : public ModInterface {
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 将对象状态写入供框架保存的缓冲区。
	/// </summary>
	/// <param name="theSavingData">输出由 Mod 持有的数据首地址，无数据时设为 nullptr。</param>
	/// <param name="theSize">输出实际写出的字节数，无数据时设为 0。</param>
	/// <param name="theObject">本次要保存的对象。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <remarks>返回的缓冲区应在 SavingDataFree 被调用前保持有效。</remarks>
	virtual void SavingData(_Out_ uint8_t*& theSavingData, _Out_ int& theSize, T* theObject, IExtraClass* theIExtraClass) = 0;
	/// <summary>
	/// 在框架使用完保存数据后释放对应缓冲区。
	/// </summary>
	/// <param name="theSavingData">SavingData 返回的非空数据地址，须按分配方式释放。</param>
	virtual void SavingDataFree(uint8_t* theSavingData) = 0;
	/// <summary>
	/// 将读取到的数据恢复到当前对象。
	/// </summary>
	/// <param name="theReadingData">由框架提供的临时读取缓冲区，不能释放或长期保留。</param>
	/// <param name="theSize">可用数据的字节数，解析前请检查长度。</param>
	/// <param name="theObject">接收已保存状态的对象。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	virtual void ReadingData(uint8_t* theReadingData, int theSize, T* theObject, IExtraClass* theIExtraClass) = 0;
};