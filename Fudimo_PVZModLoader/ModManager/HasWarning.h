#pragma once

// 同一次场地读档只询问一次，各类对象共用选择结果。
// 选“是”清理本次读入的数据，下次保存才写入存档。选“否”取消读档，保留原文件。
class HasWarning
{
	enum class Choice { Ask, Clean, Cancel };
	inline static Choice mChoice = Choice::Ask;
	static bool AskCleanup();
public:
	static void InitHook();
	static void Reset() { mChoice = Choice::Ask; }
	static bool Cleaning() { return mChoice == Choice::Clean; }
	static bool Cancelled() { return mChoice == Choice::Cancel; }
	static bool ConfirmCleanup()
	{
		if (mChoice == Choice::Ask) mChoice = AskCleanup() ? Choice::Clean : Choice::Cancel;
		return mChoice == Choice::Clean;
	}
};
