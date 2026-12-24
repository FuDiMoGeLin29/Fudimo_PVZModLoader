#pragma once

// 同一次场地读档只询问一次，各类对象共用选择结果。
// 选“是”先清理，无法恢复才重开本关。选“否”保留文件并返回选择界面。
class HasWarning
{
	enum class Choice { Ask, Clean, Cancel };
	inline static Choice mChoice = Choice::Ask;
	static bool AskCleanup(bool theLoadFailed);
public:
	static void InitHook();
	static void Reset() { mChoice = Choice::Ask; }
	static bool Cleaning() { return mChoice == Choice::Clean; }
	static bool Cancelled() { return mChoice == Choice::Cancel; }
	static bool ConfirmCleanup(bool theLoadFailed = false)
	{
		if (mChoice == Choice::Ask) mChoice = AskCleanup(theLoadFailed) ? Choice::Clean : Choice::Cancel;
		return mChoice == Choice::Clean;
	}
};
