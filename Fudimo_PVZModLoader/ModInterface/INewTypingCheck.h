#pragma once
#include "Internal/ModInterface.h"

class LawnApp;
class Board;

/// <summary>
/// 通过原版 TypingCheck 监听连续输入的口令。
/// </summary>
/// <remarks>匹配、停用或切换界面时清除已有输入。</remarks>
class INewTypingCheck : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 指定要监听的按键序列。
	/// </summary>
	/// <returns>由英文字母、数字和空格组成的字符串，注册时复制，忽略大小写。</returns>
	virtual const char* GetPhrase() = 0;
	/// <summary>
	/// 判断当前界面是否启用此口令。
	/// </summary>
	/// <param name="theBoard">当前关卡场地，在主菜单中为 nullptr。</param>
	/// <returns>返回 true 继续匹配，返回 false 停用并丢弃未完成的输入。</returns>
	virtual bool IsEnabled(Board* theBoard) { return true; }
	/// <summary>
	/// 在玩家完整输入口令后执行动作。
	/// </summary>
	/// <param name="theApp">当前游戏的 LawnApp 实例。</param>
	/// <param name="theBoard">当前关卡场地，在主菜单中为 nullptr。</param>
	/// <returns>返回 true 消费最后一次按键，返回 false 继续传递。</returns>
	/// <remarks>如果回调会退出或切换界面，请返回 true。</remarks>
	virtual bool OnMatch(LawnApp* theApp, Board* theBoard) = 0;
};
