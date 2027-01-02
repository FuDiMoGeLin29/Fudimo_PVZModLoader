#pragma once
#include "../../PVZ/SexyAppFramework/Color.h"
#include "../../PVZ/TodLib/FilterEffect.h"

/// <summary>
/// 为本次绘制指定基础色、附加颜色和滤镜。
/// </summary>
class ColorOverrider
{
public:
	/// <summary>用于替换原绘制颜色的基础色，初始为白色。</summary>
	Sexy::Color mColorOverride;
	/// <summary>启用额外加色绘制时使用的颜色。</summary>
	Sexy::Color mExtraAdditiveColor;
	/// <summary>是否额外进行一次加色绘制。</summary>
	bool mEnableExtraAdditiveDraw;
	/// <summary>启用额外覆盖绘制时使用的颜色。</summary>
	Sexy::Color mExtraOverlayColor;
	/// <summary>是否额外进行一次覆盖绘制。</summary>
	bool mEnableExtraOverlayDraw;
	/// <summary>应用于绘制内容的滤镜，默认不使用滤镜。</summary>
	FilterEffect mFilterEffect;
	/// <summary>
	/// 将各颜色设为白色，并关闭加色、覆盖绘制和滤镜。
	/// </summary>
	ColorOverrider()
	{
		mColorOverride = Sexy::Color::White;
		mExtraAdditiveColor = Sexy::Color::White;
		mEnableExtraAdditiveDraw = false;
		mExtraOverlayColor = Sexy::Color::White;
		mEnableExtraOverlayDraw = false;
		mFilterEffect = FilterEffect::FILTER_EFFECT_NONE;
	}
};