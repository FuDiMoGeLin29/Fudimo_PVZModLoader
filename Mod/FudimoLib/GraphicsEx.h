#pragma once
#include "../PVZ/SexyAppFramework/Graphics.h"

namespace Fudimo
{
	// 可从 Draw 回调的 Graphics 复制绘图状态，避免把原版对象强制转换成派生类。
	class GraphicsEx : public Sexy::Graphics
	{
	public:
		GraphicsEx() = default;
		explicit GraphicsEx(Sexy::Image* theDestImage) : Sexy::Graphics(theDestImage) {}
		explicit GraphicsEx(const Sexy::Graphics& g) : Sexy::Graphics(g) {}

		// 多边形自动闭合。填充支持无自交的简单多边形，顶点可按任一方向排列。
		void DrawPolygonFilledF(Sexy::FPoint thePoints[], int theNumPoints, const Sexy::Color& theColor);
		void DrawPolygonF(Sexy::FPoint thePoints[], int theNumPoints, const Sexy::Color& theColor, float thickness);
		void DrawPolylineF(Sexy::FPoint thePoints[], int theNumPoints, const Sexy::Color& theColor, float thickness);
		void DrawLineF(Sexy::FPoint p1, Sexy::FPoint p2, const Sexy::Color& theColor, float thickness);
		// 兼容原来的 float 参数。小数段数向下取整，少于 3 段或半径非正时不绘制。
		void DrawCircleF(Sexy::FPoint theCenter, float theRadius, const Sexy::Color& theColor, float thickness, float theNumSegments = 32);
		void DrawCircleFilledF(Sexy::FPoint theCenter, float theRadius, const Sexy::Color& theColor, float theNumSegments = 32);
	};
}
