#include "GraphicsEx.h"
#include "../PVZ/SexyAppFramework/TriVertex.h"
#include "../PVZ/SexyAppFramework/MemoryImage.h"
#include "../PVZ/Lawn/ReanimationLawn.h"
#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <corecrt_math_defines.h>
#include <memory>
#include <vector>

using namespace Fudimo;

//bool GraphicsEx::DrawPolyline3D(Sexy::Point thePoints[], int theNumPoints, const Sexy::Color& theColor, float thickness)
//{
//	if (!this->mIs3D)
//	{
//		return false;
//	}
//	if (theNumPoints < 2)
//	{
//		return false;
//	}
//	else if (theNumPoints == 2)
//	{
//		Sexy::Point theVertices[4];
//		Sexy::SexyVector2 theDirection = Sexy::SexyVector2(thePoints[1].mX - thePoints[0].mX, thePoints[1].mY - thePoints[0].mY);
//		Sexy::SexyVector2 theDirectionNormalize = (theDirection.Normalize());
//		Sexy::SexyVector2 thePoint1 = Sexy::SexyVector2(thePoints[0].mX, thePoints[0].mY);
//		Sexy::SexyVector2 thePoint2 = Sexy::SexyVector2(thePoints[1].mX, thePoints[1].mY);
//		Sexy::SexyVector2 temp;
//		temp = theDirectionNormalize.Perp() * (thickness / 2) + thePoint1;
//		theVertices[0] = Sexy::Point(temp.x, temp.y);
//		temp = -theDirectionNormalize.Perp() * (thickness / 2) + thePoint1;
//		theVertices[1] = Sexy::Point(temp.x, temp.y);
//		temp = -theDirectionNormalize.Perp() * (thickness / 2) + thePoint2;
//		theVertices[2] = Sexy::Point(temp.x, temp.y);
//		temp = theDirectionNormalize.Perp() * (thickness / 2) + thePoint2;
//		theVertices[3] = Sexy::Point(temp.x, temp.y);
//		return this->mDestImage->PolyFill3D(theVertices, 4, &this->mClipRect, theColor, this->mDrawMode, this->mTransX, this->mTransY, false);
//	}
//	else
//	{
//		if (this->mIs3D)
//		{
//			bool isSuccess = true;
//			Sexy::SexyVector2 theVec1;
//			Sexy::SexyVector2 theVec2;
//			Sexy::SexyVector2 theVec1Normalize;
//			Sexy::SexyVector2 theVec2Normalize;
//			Sexy::SexyVector2 theAngularBisectorDirection;
//			float theSinTheta;
//			float theDistance;
//			Sexy::SexyVector2 thePoint1;
//			Sexy::SexyVector2 thePoint2;
//			Sexy::Point theVertices[4];
//			Sexy::SexyVector2 temp;
//			float theDistanceAbs;
//			float theMinMagnitude;
//
//			theVec1 = Sexy::SexyVector2(thePoints[1].mX - thePoints[0].mX, thePoints[1].mY - thePoints[0].mY);
//			theVec2 = Sexy::SexyVector2(thePoints[2].mX - thePoints[1].mX, thePoints[2].mY - thePoints[1].mY);
//			theVec1Normalize = theVec1.Normalize();
//			theVec2Normalize = theVec2.Normalize();
//			theAngularBisectorDirection = (-theVec1Normalize + theVec2Normalize).Normalize();
//			theSinTheta = ((-theVec1Normalize).Perp()).Dot(theAngularBisectorDirection) / (((-theVec1Normalize).Perp()).Magnitude() * theAngularBisectorDirection.Magnitude());
//			theDistance = thickness / theSinTheta;
//			theDistanceAbs = abs(theDistance);
//			theMinMagnitude = min(theVec1.Magnitude(), theVec2.Magnitude());
//
//			thePoint1 = Sexy::SexyVector2(thePoints[0].mX, thePoints[0].mY);
//			thePoint2 = Sexy::SexyVector2(thePoints[1].mX, thePoints[1].mY);
//			temp = -theAngularBisectorDirection * ((theDistanceAbs / 2.0f) <= theMinMagnitude ? (theDistance / 2.0f) : theMinMagnitude) + thePoint2;
//			theVertices[0] = Sexy::Point(temp.x, temp.y);
//			temp = theVec1Normalize.Perp() * (thickness / 2.0f) + thePoint1;
//			theVertices[1] = Sexy::Point(temp.x, temp.y);
//			temp = -theVec1Normalize.Perp() * (thickness / 2.0f) + thePoint1;
//			theVertices[2] = Sexy::Point(temp.x, temp.y);
//			temp = theAngularBisectorDirection * ((theDistanceAbs / 2.0f) <= theMinMagnitude ? (theDistance / 2.0f) : theMinMagnitude) + thePoint2;
//			theVertices[3] = Sexy::Point(temp.x, temp.y);
//			isSuccess &= this->mDestImage->PolyFill3D(theVertices, 4, &this->mClipRect, theColor, this->mDrawMode, this->mTransX, this->mTransY, false);
//			for (int i = 0; i < theNumPoints - 3; i++)
//			{
//				theVec1 = Sexy::SexyVector2(thePoints[i + 1].mX - thePoints[i + 0].mX, thePoints[i + 1].mY - thePoints[i + 0].mY);
//				theVec2 = Sexy::SexyVector2(thePoints[i + 2].mX - thePoints[i + 1].mX, thePoints[i + 2].mY - thePoints[i + 1].mY);
//				theVec1Normalize = theVec1.Normalize();
//				theVec2Normalize = theVec2.Normalize();
//				Sexy::SexyVector2 theAngularBisectorDirection1 = (-theVec1Normalize + theVec2Normalize).Normalize();
//				float theSinTheta1 = ((-theVec1Normalize).Perp()).Dot(theAngularBisectorDirection1) / (((-theVec1Normalize).Perp()).Magnitude() * theAngularBisectorDirection1.Magnitude());
//				float theDistance1 = thickness / theSinTheta1;
//				float theDistance1Abs = abs(theDistance1);
//				float theMinMagnitude1 = min(theVec1.Magnitude(), theVec2.Magnitude());
//
//				theVec1 = Sexy::SexyVector2(thePoints[i + 2].mX - thePoints[i + 1].mX, thePoints[i + 2].mY - thePoints[i + 1].mY);
//				theVec2 = Sexy::SexyVector2(thePoints[i + 3].mX - thePoints[i + 2].mX, thePoints[i + 3].mY - thePoints[i + 2].mY);
//				theVec1Normalize = theVec1.Normalize();
//				theVec2Normalize = theVec2.Normalize();
//				Sexy::SexyVector2 theAngularBisectorDirection2 = (-theVec1Normalize + theVec2Normalize).Normalize();
//				float theSinTheta2 = ((-theVec1Normalize).Perp()).Dot(theAngularBisectorDirection2) / (((-theVec1Normalize).Perp()).Magnitude() * theAngularBisectorDirection2.Magnitude());
//				float theDistance2 = thickness / theSinTheta2;
//				float theDistance2Abs = abs(theDistance2);
//				float theMinMagnitude2 = min(theVec1.Magnitude(), theVec2.Magnitude());
//
//
//				thePoint1 = Sexy::SexyVector2(thePoints[i + 1].mX, thePoints[i + 1].mY);
//				thePoint2 = Sexy::SexyVector2(thePoints[i + 2].mX, thePoints[i + 2].mY);
//				temp = -theAngularBisectorDirection1 * ((theDistance1Abs / 2.0f) <= theMinMagnitude1 ? (theDistance1 / 2.0f) : theMinMagnitude1) + thePoint1;
//				theVertices[0] = Sexy::Point(temp.x, temp.y);
//				temp = theAngularBisectorDirection1 * ((theDistance1Abs / 2.0f) <= theMinMagnitude1 ? (theDistance1 / 2.0f) : theMinMagnitude1) + thePoint1;
//				theVertices[1] = Sexy::Point(temp.x, temp.y);
//				temp = theAngularBisectorDirection2 * ((theDistance2Abs / 2.0f) <= theMinMagnitude2 ? (theDistance2 / 2.0f) : theMinMagnitude2) + thePoint2;
//				theVertices[2] = Sexy::Point(temp.x, temp.y);
//				temp = -theAngularBisectorDirection2 * ((theDistance2Abs / 2.0f) <= theMinMagnitude2 ? (theDistance2 / 2.0f) : theMinMagnitude2) + thePoint2;
//				theVertices[3] = Sexy::Point(temp.x, temp.y);
//				isSuccess &= this->mDestImage->PolyFill3D(theVertices, 4, &this->mClipRect, theColor, this->mDrawMode, this->mTransX, this->mTransY, false);
//			}
//			theVec1 = Sexy::SexyVector2(thePoints[theNumPoints - 1 - 1].mX - thePoints[theNumPoints - 1 - 0].mX, thePoints[theNumPoints - 1 - 1].mY - thePoints[theNumPoints - 1 - 0].mY);
//			theVec2 = Sexy::SexyVector2(thePoints[theNumPoints - 1 - 2].mX - thePoints[theNumPoints - 1 - 1].mX, thePoints[theNumPoints - 1 - 2].mY - thePoints[theNumPoints - 1 - 1].mY);
//			theVec1Normalize = theVec1.Normalize();
//			theVec2Normalize = theVec2.Normalize();
//			theAngularBisectorDirection = (-theVec1Normalize + theVec2Normalize).Normalize();
//			theSinTheta = ((-theVec1Normalize).Perp()).Dot(theAngularBisectorDirection) / (((-theVec1Normalize).Perp()).Magnitude() * theAngularBisectorDirection.Magnitude());
//			theDistance = thickness / theSinTheta;
//			theDistanceAbs = abs(theDistance);
//			theMinMagnitude = min(theVec1.Magnitude(), theVec2.Magnitude());
//
//			thePoint1 = Sexy::SexyVector2(thePoints[theNumPoints - 1 - 0].mX, thePoints[theNumPoints - 1 - 0].mY);
//			thePoint2 = Sexy::SexyVector2(thePoints[theNumPoints - 1 - 1].mX, thePoints[theNumPoints - 1 - 1].mY);
//			temp = -theAngularBisectorDirection * ((theDistanceAbs / 2.0f) <= theMinMagnitude ? (theDistance / 2.0f) : theMinMagnitude) + thePoint2;
//			theVertices[0] = Sexy::Point(temp.x, temp.y);
//			temp = theVec1Normalize.Perp() * (thickness / 2.0f) + thePoint1;
//			theVertices[1] = Sexy::Point(temp.x, temp.y);
//			temp = -theVec1Normalize.Perp() * (thickness / 2.0f) + thePoint1;
//			theVertices[2] = Sexy::Point(temp.x, temp.y);
//			temp = theAngularBisectorDirection * ((theDistanceAbs / 2.0f) <= theMinMagnitude ? (theDistance / 2.0f) : theMinMagnitude) + thePoint2;
//			theVertices[3] = Sexy::Point(temp.x, temp.y);
//			isSuccess &= this->mDestImage->PolyFill3D(theVertices, 4, &this->mClipRect, theColor, this->mDrawMode, this->mTransX, this->mTransY, false);
//			return isSuccess;
//		}
//		return false;
//	}
//}

namespace
{
	using Sexy::FPoint;
	using Sexy::TriVertex;
	using Triangle = TriVertex[3];

	Sexy::MemoryImage* gTriangleWhiteTexture = nullptr;
	// 每条边最多两个三角形，1051 传入的顶点数量与分配长度不能溢出。
	constexpr int MAX_PATH_POINTS = INT_MAX / (2 * sizeof(Triangle));

	bool IsValidPoint(const FPoint& p)
	{
		return std::abs(p.mX) <= FLT_MAX && std::abs(p.mY) <= FLT_MAX;
	}

	bool IsLength(float value)
	{
		return value > 0 && std::isfinite(value);
	}

	TriVertex Vertex(const FPoint& p, DWORD color)
	{
		return TriVertex(static_cast<float>(p.mX), static_cast<float>(p.mY), 0, 0, color);
	}

	void DrawTriangles(Sexy::Graphics& g, const Triangle* triangles, int count)
	{
		if (!count) return;
		if (!gTriangleWhiteTexture)
		{
			auto image = ReanimatorCache::MakeBlankMemoryImage(1, 1);
			if (!image) return;
			unsigned long white = 0xFFFFFFFF;
			image->SetBits(&white, 1, 1, true);
			gTriangleWhiteTexture = image;
		}
		g.DrawTrianglesTex(gTriangleWhiteTexture, triangles, count);
	}

	// 合并相邻重复点。闭合轮廓允许调用方再写一次起点。
	std::vector<FPoint> GetPath(const FPoint* points, int count, bool closed)
	{
		std::vector<FPoint> path;
		if (!points || count < (closed ? 3 : 2) || count > MAX_PATH_POINTS) return path;
		path.reserve(count);
		for (int i = 0; i < count; ++i)
		{
			if (!IsValidPoint(points[i])) return {};
			if (path.empty() || path.back() != points[i]) path.push_back(points[i]);
		}
		if (closed && path.size() > 1 && path.back() == path.front()) path.pop_back();
		return path;
	}

	FPoint Normal(const FPoint& from, const FPoint& to)
	{
		auto d = to - from;
		double length = std::hypot(d.mX, d.mY);
		return length > 0 ? FPoint(-d.mY / length, d.mX / length) : FPoint();
	}

	// 相邻边共用斜接点。完全折返时各自收口，锐角处最多延长到四倍半宽。
	FPoint JoinOffset(const FPoint& normal, const FPoint& adjacent, double half)
	{
		auto sum = normal + adjacent;
		double length = std::hypot(sum.mX, sum.mY);
		if (length < 1e-6) return normal * half;
		return (sum / length) * (half * (std::min)(2.0 / length, 4.0));
	}

	bool MakeStrip(Triangle* triangles, const FPoint& a, const FPoint& b,
		const FPoint& offsetA, const FPoint& offsetB, DWORD color)
	{
		auto p = a + offsetA, q = a - offsetA, r = b - offsetB, s = b + offsetB;
		if (!IsValidPoint(p) || !IsValidPoint(q) || !IsValidPoint(r) || !IsValidPoint(s)) return false;
		triangles[0][0] = triangles[1][0] = Vertex(p, color);
		triangles[0][1] = Vertex(q, color);
		triangles[0][2] = triangles[1][1] = Vertex(r, color);
		triangles[1][2] = Vertex(s, color);
		return true;
	}

	void DrawPath(Sexy::Graphics& g, const FPoint* points, int count, const Sexy::Color& color, float thickness, bool closed)
	{
		if (!IsLength(thickness) || color.mAlpha <= 0) return;
		auto path = GetPath(points, count, closed);
		int n = static_cast<int>(path.size());
		if (n < (closed ? 3 : 2)) return;
		int edges = closed ? n : n - 1;
		double half = thickness * 0.5;
		std::unique_ptr<Triangle[]> triangles(new Triangle[edges * 2]);
		auto normal = Normal(path[0], path[1]);
		auto prev = closed ? Normal(path.back(), path.front()) : normal;
		for (int i = 0; i < edges; ++i)
		{
			auto next = !closed && i == edges - 1 ? normal : Normal(path[(i + 1) % n], path[(i + 2) % n]);
			if (!MakeStrip(&triangles[2 * i], path[i], path[(i + 1) % n],
				JoinOffset(normal, prev, half), JoinOffset(normal, next, half), color.ToInt())) return;
			prev = normal;
			normal = next;
		}
		DrawTriangles(g, triangles.get(), edges * 2);
	}

	double Cross(const FPoint& a, const FPoint& b, const FPoint& c)
	{
		return (b.mX - a.mX) * (c.mY - a.mY) - (b.mY - a.mY) * (c.mX - a.mX);
	}

	void FillTriangle(Triangle& t, const FPoint& a, const FPoint& b, const FPoint& c, DWORD color)
	{
		t[0] = Vertex(a, color);
		t[1] = Vertex(b, color);
		t[2] = Vertex(c, color);
	}

	// 凸多边形保持扇形绘制。凹多边形按轮廓剪耳，避免三角形覆盖凹口或重复混色。
	int Triangulate(std::vector<FPoint>& path, Triangle* triangles, DWORD color)
	{
		int n = static_cast<int>(path.size());
		double area = 0;
		for (int i = 1; i + 1 < n; ++i) area += Cross(path[0], path[i], path[i + 1]);
		if (!area) return 0;
		const int sign = area > 0 ? 1 : -1;
		bool convex = true;
		for (int i = 0; i < n; ++i)
			if (sign * Cross(path[i], path[(i + 1) % n], path[(i + 2) % n]) < 0)
			{
				convex = false;
				break;
			}

		int count = 0;
		if (convex)
		{
			for (int i = 1; i + 1 < n; ++i)
				if (Cross(path[0], path[i], path[i + 1]) != 0)
					FillTriangle(triangles[count++], path[0], path[i], path[i + 1], color);
			return count;
		}
		while (n > 3)
		{
			bool removed = false;
			for (int i = 0; i < n; ++i)
			{
				int prev = (i + n - 1) % n, next = (i + 1) % n;
				auto& a = path[prev];
				auto& b = path[i];
				auto& c = path[next];
				double turn = sign * Cross(a, b, c);
				if (turn < 0) continue;
				if (turn > 0)
				{
					bool occupied = false;
					for (int j = 0; j < n; ++j)
					{
						if (j == prev || j == i || j == next) continue;
						if (sign * Cross(a, b, path[j]) >= 0 && sign * Cross(b, c, path[j]) >= 0 &&
							sign * Cross(c, a, path[j]) >= 0)
						{
							occupied = true;
							break;
						}
					}
					if (occupied) continue;
					FillTriangle(triangles[count++], a, b, c, color);
				}
				path.erase(path.begin() + i);
				--n;
				removed = true;
				break;
			}
			if (!removed) return 0;
		}
		if (sign * Cross(path[0], path[1], path[2]) > 0)
			FillTriangle(triangles[count++], path[0], path[1], path[2], color);
		return count;
	}

	std::vector<FPoint> CirclePoints(FPoint center, float radius, float segments)
	{
		// 旧接口使用 float 段数。分配、循环及绘制必须使用同一个整数。
		if (!IsValidPoint(center) || !IsLength(radius) || !(segments >= 3 && segments <= MAX_PATH_POINTS))
			return {};
		int n = static_cast<int>(segments);
		std::vector<FPoint> points;
		points.reserve(n);
		double step = 2 * M_PI / n;
		for (int i = 0; i < n; ++i)
		{
			FPoint p(center.mX + std::cos(step * i) * radius, center.mY + std::sin(step * i) * radius);
			if (!IsValidPoint(p)) return {};
			points.push_back(p);
		}
		return points;
	}
}

void GraphicsEx::DrawLineF(Sexy::FPoint p1, Sexy::FPoint p2, const Sexy::Color& theColor, float thickness)
{
	if (p1 == p2 || !IsValidPoint(p1) || !IsValidPoint(p2) || theColor.mAlpha <= 0 || !IsLength(thickness)) return;
	auto offset = Normal(p1, p2) * (thickness * 0.5);
	Triangle triangles[2];
	if (MakeStrip(triangles, p1, p2, offset, offset, theColor.ToInt()))
		DrawTriangles(*this, triangles, 2);
}

void GraphicsEx::DrawPolylineF(Sexy::FPoint thePoints[], int theNumPoints, const Sexy::Color& theColor, float thickness)
{
	if (thePoints && theNumPoints == 2)
		DrawLineF(thePoints[0], thePoints[1], theColor, thickness);
	else
		DrawPath(*this, thePoints, theNumPoints, theColor, thickness, false);
}

void GraphicsEx::DrawPolygonF(Sexy::FPoint thePoints[], int theNumPoints, const Sexy::Color& theColor, float thickness)
{
	DrawPath(*this, thePoints, theNumPoints, theColor, thickness, true);
}

void GraphicsEx::DrawPolygonFilledF(Sexy::FPoint thePoints[], int theNumPoints, const Sexy::Color& theColor)
{
	if (theColor.mAlpha <= 0) return;
	auto path = GetPath(thePoints, theNumPoints, true);
	if (path.size() < 3) return;
	std::unique_ptr<Triangle[]> triangles(new Triangle[path.size() - 2]);
	int count = Triangulate(path, triangles.get(), theColor.ToInt());
	DrawTriangles(*this, triangles.get(), count);
}

void GraphicsEx::DrawCircleF(Sexy::FPoint theCenter, float theRadius, const Sexy::Color& theColor, float thickness, float theNumSegments)
{
	if (theColor.mAlpha <= 0 || !IsLength(thickness)) return;
	auto path = CirclePoints(theCenter, theRadius, theNumSegments);
	DrawPolygonF(path.data(), static_cast<int>(path.size()), theColor, thickness);
}

void GraphicsEx::DrawCircleFilledF(Sexy::FPoint theCenter, float theRadius, const Sexy::Color& theColor, float theNumSegments)
{
	if (theColor.mAlpha <= 0) return;
	auto path = CirclePoints(theCenter, theRadius, theNumSegments);
	if (path.empty()) return;
	int n = static_cast<int>(path.size());
	std::unique_ptr<Triangle[]> triangles(new Triangle[n]);
	for (int i = 0; i < n; ++i)
		FillTriangle(triangles[i], theCenter, path[i], path[(i + 1) % n], theColor.ToInt());
	DrawTriangles(*this, triangles.get(), n);
}
