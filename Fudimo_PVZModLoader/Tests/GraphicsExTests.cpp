#include "PVZ/TodLib/EffectSystem.h"
#include "PVZ/SexyAppFramework/TriVertex.h"
#include "PVZ/SexyAppFramework/Graphics.h"
#include "PVZ/SexyAppFramework/Color.cpp"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cfloat>

// The offline test only passes the texture token to DrawTrianglesTex.
// Keep the real MemoryImage and its vtable inside the game.
#include "FudimoLib/GraphicsEx.cpp"
#include "FudimoLib/FudimoCommon.h"

#define CHECK(x) do { if (!(x)) { std::printf("FAIL %d: %s\n", __LINE__, #x); return 1; } } while (false)

using namespace Sexy;
static_assert(sizeof(TriVertex) == 20 && sizeof(TodTriangleGroup) == 0x3C0C, "1051 triangle layout");
static int draws, triangles, failedTextures;
static bool valid;
static double area;
static float minX, minY, maxX, maxY;
static unsigned long color;

Graphics::Graphics(Image*) {}
Graphics::Graphics(const Graphics&) {}
Graphics::~Graphics() {}
MemoryImage* ReanimatorCache::MakeBlankMemoryImage(int, int)
{
	++failedTextures;
	return nullptr;
}
void Graphics::DrawTrianglesTex(Image* image, const TriVertex vertices[][3], int count)
{
	++draws;
	triangles = count;
	minX = minY = FLT_MAX;
	maxX = maxY = -FLT_MAX;
	valid = image && count > 0;
	area = 0;
	for (int i = 0; i < count; ++i)
	{
		auto v = vertices[i];
		for (int j = 0; j < 3; ++j)
		{
			valid &= std::isfinite(v[j].x) && std::isfinite(v[j].y) && v[j].color == color;
			minX = (std::min)(minX, v[j].x);
			minY = (std::min)(minY, v[j].y);
			maxX = (std::max)(maxX, v[j].x);
			maxY = (std::max)(maxY, v[j].y);
		}
		area += std::abs((v[1].x-v[0].x)*(v[2].y-v[0].y)-(v[2].x-v[0].x)*(v[1].y-v[0].y)) * 0.5;
	}
}

int main()
{
	const RectEx rectA(Rect(16777217, -3, 5, 7));
	CHECK(rectA.getCenter() == Point(16777220, 1));
	CHECK(rectA.getRightCenter() == Point(16777222, 1));
	CHECK(RectEx(Rect(3, 0, -5, -3)).getCenter() == Point(0, -2));
	const RectEx rectB(Rect(16777217, 16777217, 3, 1));
	CHECK(rectB.getTopCenter() == Point(16777219, 16777217));
	GraphicsEx g;
	alignas(MemoryImage) static unsigned char token[sizeof(MemoryImage)];
	gTriangleWhiteTexture = reinterpret_cast<MemoryImage*>(token);
	Color ink(11, 55, 90, 192);
	color = ink.ToInt();
	g.DrawLineF({1,3}, {13,3}, ink, 4);
	CHECK(draws == 1 && valid && triangles == 2 && area == 48);
	CHECK(minX == 1 && maxX == 13 && minY == 1 && maxY == 5);
	g.DrawLineF({10,13}, {10,4}, ink, 3);
	CHECK(draws == 2 && valid && triangles == 2 && area == 27 && minX == 8.5 && maxX == 11.5);
	FPoint line[] = {{0,0},{0,0},{10,0},{10,0},{10,10}};
	g.DrawPolylineF(line, 5, ink, 2);
	CHECK(draws == 3 && valid && triangles == 4 && area == 40);
	FPoint reversal[] = {{0,0},{10,0},{0,0},{0,8}};
	g.DrawPolylineF(reversal, 4, ink, 2);
	CHECK(draws == 4 && valid && triangles == 6 && minX >= -1 && maxX <= 11);
	FPoint rect[] = {{0,0},{10,0},{10,8},{0,8},{0,0}};
	g.DrawPolygonF(rect, 5, ink, 2);
	CHECK(draws == 5 && valid && triangles == 8 && area == 72);
	g.DrawPolygonFilledF(rect, 5, ink);
	CHECK(draws == 6 && valid && triangles == 2 && area == 80);
	g.DrawCircleF({0,0}, 16, ink, 2, 8.75f);
	CHECK(draws == 7 && valid && triangles == 16 && minX < -16 && maxY > 16);
	g.DrawCircleFilledF({10,10}, 5, ink, 4.5f);
	CHECK(draws == 8 && valid && triangles == 4 && std::abs(area - 50) < 0.001);
	puts("PASS: line, joined path, reversal, duplicate points, closed outline and fractional circle segments");

	for (auto invalid : { -1.f, 0.f, 2.5f, INFINITY, NAN, FLT_MAX })
	{
		g.DrawCircleF({0,0}, 7, ink, 1, invalid);
		g.DrawCircleFilledF({0,0}, 7, ink, invalid);
	}
	g.DrawPolylineF(nullptr, 3, ink, 1);
	g.DrawPolygonF(nullptr, 3, ink, 1);
	g.DrawPolygonFilledF(nullptr, 3, ink);
	g.DrawLineF({0,0}, {0,0}, ink, 2);
	g.DrawLineF({0,0}, {10,10}, ink, 0);
	g.DrawLineF({0,0}, {10,10}, ink, NAN);
	g.DrawLineF({0,0}, {10,10}, Color(0,0,0,0), 1);
	g.DrawCircleFilledF({0,0}, 0, ink, 8);
	g.DrawCircleF({0,0}, NAN, ink, 2, 8);
	g.DrawCircleF({INFINITY,0}, 7, ink, 2, 8);
	g.DrawPolygonFilledF(line, 2, ink);
	line[2].mX = NAN;
	g.DrawPolylineF(line, 5, ink, 2);
	g.DrawPolygonFilledF(line, 5, ink);
	CHECK(draws == 8 && failedTextures == 0);

	FPoint notch[] = {{0,0},{8,0},{8,10},{4,4},{0,10}};
	for (int order = 0; order < 2; ++order)
	{
		g.DrawPolygonFilledF(notch, 5, ink);
		CHECK(draws == 9 + order && valid && triangles == 3 && area == 56);
		std::reverse(notch, notch + 5);
	}
	puts("PASS: concave polygon area for clockwise and counterclockwise paths");
	gTriangleWhiteTexture = nullptr;
	g.DrawLineF({0,0}, {1,0}, ink, 1);
	CHECK(draws == 10 && failedTextures == 1);
	puts("PASS: unrenderable paths, invalid circle inputs, transparent colors and unavailable texture");
	return 0;
}
