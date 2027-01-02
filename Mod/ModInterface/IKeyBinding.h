#pragma once
#include "Internal/ModInterface.h"

class Board;

/// <summary>
/// 处理关卡内可配置的按键操作。
/// </summary>
class IKeyBinding : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
	/// <summary>
	/// 在战斗可操作时处理已绑定的按键。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theKey">当前配置中实际生效的虚拟键码。</param>
	/// <returns>返回 true 消费输入，返回 false 继续传递。</returns>
	virtual bool KeyDown(Board* theBoard, int theKey) = 0;
};
