#pragma once
#include "../../PVZ/SexyAppFramework/Image.h"
#include "../../PVZ/SexyAppFramework/SexyVector.h"

/// <summary>
/// 定义特殊卡片的消耗、冷却时间、提示和卡面图像。
/// </summary>
class NewSpecialSeedCardDefinition
{
public:
	/// <summary>使用后重新可用所需的游戏更新帧数。</summary>
	int mRefreshTime = 0;
	/// <summary>使用一次所需的阳光数量。</summary>
	int mSunMoney = 0;
	/// <summary>卡片的显示名称。</summary>
	const char* mName = "";
	/// <summary>鼠标悬停时显示的说明文字。</summary>
	const char* mTooltip = "";
	/// <summary>绘制在卡面上的图片，使用期间需保持有效。</summary>
	Sexy::Image* mImage = nullptr;
	/// <summary>图片相对卡面绘制位置的水平和垂直偏移。</summary>
	Sexy::SexyVector2 mImageOffset;
	/// <summary>图片在水平和垂直方向的缩放倍数，默认均为 1。</summary>
	Sexy::SexyVector2 mImageScale{ 1.0f, 1.0f };
};