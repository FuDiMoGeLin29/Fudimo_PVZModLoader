#pragma once
#include <ddraw.h>
#include "MemoryImage.h"
#include "../PVZForward.h"

namespace Sexy
{
class DDImage : public Sexy::MemoryImage
{
public:
	Sexy::DDInterface* mDDInterface;	// +0x6C
	IDirectDrawSurface* mSurface;	// +0x70
	bool mSurfaceSet;	// +0x74
	bool mNoLock;	// +0x75
	bool mVideoMemory;	// +0x76
	bool mFirstPixelTrans;	// +0x77
	bool mWantDDSurface;	// +0x78
	bool mDrawToBits;	// +0x79
	int mLockCount;	// +0x7C
	UnknownClass<0x6C> mLockedSurfaceDesc;	// +0x80

	DDImage(Sexy::DDInterface* theDDInterface);  // 0x56B890
	DDImage();  // 0x56B910
	virtual void SetVideoMemory(bool wantVideoMemory);  // 0x56C5F0
	virtual void RehupFirstPixelTrans();  // 0x56C610
	virtual void NormalFillRect(const Sexy::Rect& theRect, const Sexy::Color& theColor);  // 0x5714F0
	virtual void AdditiveFillRect(const Sexy::Rect& theRect, const Sexy::Color& theColor);  // 0x571970
	virtual void NormalBlt(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor);  // 0x571D90
	virtual void AdditiveBlt(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor);  // 0x577BF0
	virtual void NormalDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor);  // 0x56C850
	virtual void AdditiveDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor);  // 0x56DA40
	virtual void NormalDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor);  // 0x56E8C0
	virtual void AdditiveDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor);  // vftable + 0xB0
	virtual void NormalBltMirror(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRectOrig, const Sexy::Color& theColor);  // 0x575830
	virtual void AdditiveBltMirror(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRectOrig, const Sexy::Color& theColor);  // 0x578E50
	virtual bool LockSurface();  // 0x56BA70
	virtual bool UnlockSurface();  // 0x56BAD0
	virtual void SetSurface(IDirectDrawSurface* theSurface);  // 0x56BB00
	virtual void WriteToCache(const std_string_PVZ& theFilePath, const std_string_PVZ& theCacheName);  // 0x586230
	virtual ~DDImage();  // 0x56B980
	virtual bool PolyFill3D(const Sexy::Point* theVertices, int theNumVertices, const Sexy::Rect* theClipRect, const Sexy::Color& theColor, int theDrawMode, int tx, int ty, bool convex) override;  // 0x56C740
	virtual void FillRect(const Sexy::Rect& theRect, const Sexy::Color& theColor, int theDrawMode) override;  // 0x56C790
	virtual void DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor, int theDrawMode) override;  // 0x56E6A0
	virtual void DrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor, int theDrawMode) override;  // 0x571010
	virtual void FillScanLinesWithCoverage(Sexy::Span* theSpans, int theSpanCount, const Sexy::Color& theColor, int theDrawMode, const unsigned char* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight) override;  // 0x585B40
	virtual void Blt(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor, int theDrawMode) override;  // 0x57A160
	virtual void BltF(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode) override;  // 0x57A490
	virtual void BltRotated(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY) override;  // 0x57A610
	virtual void StretchBlt(Sexy::Image* theImage, const Sexy::Rect& theDestRectOrig, const Sexy::Rect& theSrcRectOrig, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, bool fastStretch) override;  // 0x581930
	virtual void BltMatrix(Sexy::Image* theImage, float x, float y, const Sexy::SexyMatrix3& theMatrix, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, const Sexy::Rect& theSrcRect, bool blend) override;  // 0x5858C0
	virtual void BltTrianglesTex(Sexy::Image* theTexture, const Sexy::TriVertex* theVertices, int theNumTriangles, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, float tx, float ty, bool blend) override;  // 0x5859F0
	virtual void BltMirror(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor, int theDrawMode) override;  // 0x57A3D0
	virtual void StretchBltMirror(Sexy::Image* theImage, const Sexy::Rect& theDestRectOrig, const Sexy::Rect& theSrcRectOrig, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, bool fastStretch) override;  // 0x583AF0
	virtual void PurgeBits() override;  // 0x56C4E0
	virtual void DeleteExtraBuffers() override;  // 0x56C5D0
	virtual void ReInit() override;  // 0x56C4C0
	virtual void BitsChanged() override;  // 0x571280
	virtual void CommitBits() override;  // 0x571230
	virtual void DeleteNativeData() override;  // 0x56C5B0
	virtual void Create(int theWidth, int theHeight) override;  // 0x571240
	virtual unsigned long* GetBits() override;  // 0x5712A0
	virtual bool Palletize() override;  // 0x585B20
	void Init();  // 0x56B9F0
	static bool Check3D(Sexy::Image* theImage);  // 0x56BA20
	static bool Check3D(Sexy::DDImage* theImage);  // 0x56BA50
	bool GenerateDDSurface();  // 0x56BB70
	void DeleteDDSurface();  // 0x56C480
	void DeleteAllNonSurfaceData();  // 0x56C560
	IDirectDrawSurface* GetSurface();  // 0x56C720
	static Sexy::DDImage* ReadFromCache(const std_string_PVZ& theFilePath, const std_string_PVZ& theCacheName);  // 0x586050
};
}
