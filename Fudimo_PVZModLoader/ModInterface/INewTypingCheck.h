#pragma once
#include "Internal/ModInterface.h"

class LawnApp;
class Board;

// 复用 1051 TypingCheck，按下连续按键时检查，匹配成功后自动清空已输入内容。
class INewTypingCheck : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	// 支持英文字母、数字和空格，不区分大小写。注册时复制字符串。
	virtual const char* GetPhrase() = 0;
	// 主菜单传入 nullptr。停用或切换界面时丢弃上次尚未输完的口令。
	virtual bool IsEnabled(Board* theBoard) { return true; }
	// 返回 true 时消费最后一次按键。退出或切换界面的回调应返回 true。
	virtual bool OnMatch(LawnApp* theApp, Board* theBoard) = 0;
};
