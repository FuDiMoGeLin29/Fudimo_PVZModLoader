#pragma once

/// <summary>
/// 按 1051 版 SysFont 构造参数配置系统字体。
/// </summary>
struct SysFontSettings
{
	/// <summary>字号，单位为磅。</summary>
	int mPointSize = 12;
	/// <summary>是否使用粗体。</summary>
	bool mBold = false;
	/// <summary>是否使用斜体。</summary>
	bool mItalic = false;
	/// <summary>是否加下划线。</summary>
	bool mUnderline = false;
	/// <summary>是否绘制文字阴影。</summary>
	bool mShadow = false;
};
