#pragma once

// 与 1051 的 SysFont 构造参数相同，字号使用磅值。
struct SysFontSettings
{
	int mPointSize = 12;
	bool mBold = false;
	bool mItalic = false;
	bool mUnderline = false;
	bool mShadow = false;
};
