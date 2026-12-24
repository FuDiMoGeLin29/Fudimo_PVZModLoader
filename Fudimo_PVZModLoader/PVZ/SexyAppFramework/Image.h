#pragma once
#include "../PVZForward.h"
#include "../std_string_PVZ.h"
#include "Rect.h"
#include "Color.h"

namespace Sexy
{
	struct Span
	{
		int						mY;
		int						mX;
		int						mWidth;
	};
	class TriVertex;

}

namespace Sexy
{
enum AnimType
{
	AnimType_None,
	AnimType_Once,
	AnimType_PingPong,
	AnimType_Loop,
};
}

namespace Sexy
{
class AnimInfo
{
public:
	Sexy::AnimType mAnimType;	// +0x0
	int mFrameDelay;	// +0x4
	int mNumCels;	// +0x8
	UnknownClass<0x10> mPerFrameDelay;	// +0xC
	UnknownClass<0x10> mFrameMap;	// +0x1C
	int mTotalAnimTime;	// +0x2C

	AnimInfo(const Sexy::AnimInfo& __that);  // 0x588900
	AnimInfo();  // 0x588A50
	void SetPerFrameDelay(int theFrame, int theTime);  // 0x588AB0
	void Compute(int theNumCels, int theBeginFrameTime, int theEndFrameTime);  // 0x588B00
};
}

namespace Sexy
{
class Image
{
public:
	bool mDrawn;	// +0x4
	std_string_PVZ mFilePath;	// +0x8
	int mWidth;	// +0x24
	int mHeight;	// +0x28
	int mNumRows;	// +0x2C
	int mNumCols;	// +0x30
	Sexy::AnimInfo* mAnimInfo;	// +0x34
	int GetWidth();
	int GetHeight();
	int GetCelWidth();
	int GetCelHeight();

	Image();  // 0x588800
	Image(const Sexy::Image& theImage);  // 0x588850
	virtual ~Image();  // 0x588980
	virtual bool PolyFill3D(const Sexy::Point* theVertices, int theNumVertices, const Sexy::Rect* theClipRect, const Sexy::Color& theColor, int theDrawMode, int tx, int ty, bool convex);  // 0x588EE0
	virtual void FillRect(const Sexy::Rect& theRect, const Sexy::Color& theColor, int theDrawMode);  // vftable + 0x8
	virtual void DrawRect(const Sexy::Rect& theRect, const Sexy::Color& theColor, int theDrawMode);  // 0x588D60
	virtual void ClearRect(const Sexy::Rect& theRect);  // vftable + 0x10
	virtual void DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor, int theDrawMode);  // 0x588E60
	virtual void DrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor, int theDrawMode);  // vftable + 0x18
	virtual void FillScanLines(Sexy::Span* theSpans, int theSpanCount, const Sexy::Color& theColor, int theDrawMode);  // 0x588E70
	virtual void FillScanLinesWithCoverage(Sexy::Span* theSpans, int theSpanCount, const Sexy::Color& theColor, int theDrawMode, const unsigned char* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight);  // vftable + 0x20
	virtual void Blt(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor, int theDrawMode);  // vftable + 0x24
	virtual void BltF(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode);  // vftable + 0x28
	virtual void BltRotated(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY);  // 0x588EF0
	virtual void StretchBlt(Sexy::Image* theImage, const Sexy::Rect& theDestRectOrig, const Sexy::Rect& theSrcRectOrig, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, bool fastStretch);  // 0x588F00
	virtual void BltMatrix(Sexy::Image* theImage, float x, float y, const Sexy::SexyMatrix3& theMatrix, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, const Sexy::Rect& theSrcRect, bool blend);  // 0x588F10
	virtual void BltTrianglesTex(Sexy::Image* theTexture, const Sexy::TriVertex* theVertices, int theNumTriangles, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, float tx, float ty, bool blend);  // vftable + 0x38
	virtual void BltMirror(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor, int theDrawMode);  // vftable + 0x3C
	virtual void StretchBltMirror(Sexy::Image* theImage, const Sexy::Rect& theDestRect, const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, bool fastStretch);  // vftable + 0x40
	void CopyAttributes(Sexy::Image* from);  // 0x588CC0
};
}
