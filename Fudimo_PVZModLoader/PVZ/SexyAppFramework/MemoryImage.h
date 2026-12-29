#pragma once
#include "Image.h"
#include "../PVZForward.h"

// Only SDK pixel access needs to restore and pin the buffers. The loader uses the native fields.
#if defined(_MSC_VER) && !defined(MODLOADOR_EXPORTS)
#include "../../ModInterface/Internal/PVZArray.h"
#define PVZ_IMAGE_BUFFER(T, name) \
	T* name##Storage; \
	T*& Read_##name() { PinPixels(); return name##Storage; } \
	T* const& Read_##name() const { PinPixels(); return name##Storage; } \
	void Write_##name(T* value) { PinPixels(); name##Storage = value; } \
	__declspec(property(get=Read_##name, put=Write_##name)) T* name
#else
#define PVZ_IMAGE_BUFFER(T, name) T* name
#endif

namespace Sexy
{
class MemoryImage : public Sexy::Image
{
public:
	PVZ_IMAGE_BUFFER(unsigned long, mBits);	// +0x38
	int mBitsChangedCount;	// +0x3C
	void* mD3DData;	// +0x40
	unsigned long mD3DFlags;	// +0x44
	PVZ_IMAGE_BUFFER(unsigned long, mColorTable);	// +0x48
	PVZ_IMAGE_BUFFER(unsigned char, mColorIndices);	// +0x4C
	bool mForcedMode;	// +0x50
	bool mHasTrans;	// +0x51
	bool mHasAlpha;	// +0x52
	bool mIsVolatile;	// +0x53
	bool mPurgeBits;	// +0x54
	bool mWantPal;	// +0x55
	PVZ_IMAGE_BUFFER(unsigned long, mNativeAlphaData);	// +0x58
	PVZ_IMAGE_BUFFER(unsigned char, mRLAlphaData);	// +0x5C
	PVZ_IMAGE_BUFFER(unsigned char, mRLAdditiveData);	// +0x60
	bool mBitsChanged;	// +0x64
	Sexy::SexyAppBase* mApp;	// +0x68

#undef PVZ_IMAGE_BUFFER
#if defined(_MSC_VER) && !defined(MODLOADOR_EXPORTS)
private:
	void PinPixels() const
	{
		PVZArray::ResolvePVZArray(&mBitsStorage, PVZArray::Member::ImagePixels, 0, 0, nullptr);
	}
public:
#endif
	MemoryImage();  // 0x5900F0
	MemoryImage(Sexy::SexyAppBase* theApp);  // 0x590170
	MemoryImage(const Sexy::MemoryImage& theMemoryImage);  // 0x5901D0
	virtual void* GetNativeAlphaData(Sexy::NativeDisplay* theDisplay);  // 0x5925E0
	virtual unsigned char* GetRLAlphaData();  // 0x592810
	virtual unsigned char* GetRLAdditiveData(Sexy::NativeDisplay* theDisplay);  // 0x592A70
	virtual void PurgeBits();  // 0x592CA0
	virtual void DeleteSWBuffers();  // 0x592D20
	virtual void Delete3DBuffers();  // 0x592D70
	virtual void DeleteExtraBuffers();  // 0x592D80
	virtual void ReInit();  // 0x592DA0
	virtual void BitsChanged();  // 0x590510
	virtual void CommitBits();  // 0x5924D0
	virtual void DeleteNativeData();  // 0x592DD0
	virtual void Clear();  // 0x593350
	virtual void SetBits(unsigned long* theBits, int theWidth, int theHeight, bool commitBits);  // 0x592E10
	virtual void Create(int theWidth, int theHeight);  // 0x592EE0
	virtual unsigned long* GetBits();  // 0x592F20
	virtual void SetImageMode(bool hasTrans, bool hasAlpha);  // 0x5925B0
	virtual void SetVolatile(bool isVolatile);  // 0x5925D0
	virtual bool Palletize();  // 0x599B80
	virtual ~MemoryImage();  // 0x590430
	virtual void FillRect(const Sexy::Rect& theRect, const Sexy::Color& theColor, int theDrawMode) override;  // 0x593100
	virtual void ClearRect(const Sexy::Rect& theRect) override;  // 0x5932E0
	virtual void DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor, int theDrawMode) override;  // 0x591330
	virtual void DrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor, int theDrawMode) override;  // 0x592360
	virtual void FillScanLinesWithCoverage(Sexy::Span* theSpans, int theSpanCount, const Sexy::Color& theColor, int theDrawMode, const unsigned char* theCoverage, int theCoverX, int theCoverY, int theCoverWidth, int theCoverHeight) override;  // 0x599970
	virtual void Blt(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor, int theDrawMode) override;  // 0x594CF0
	virtual void BltF(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode) override;  // 0x594D60
	virtual void BltRotated(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY) override;  // 0x595360
	virtual void StretchBlt(Sexy::Image* theImage, const Sexy::Rect& theDestRectOrig, const Sexy::Rect& theSrcRectOrig, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, bool fastStretch) override;  // 0x599520
	virtual void BltMatrix(Sexy::Image* theImage, float x, float y, const Sexy::SexyMatrix3& theMatrix, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, const Sexy::Rect& theSrcRect, bool blend) override;  // 0x5997E0
	virtual void BltTrianglesTex(Sexy::Image* theTexture, const Sexy::TriVertex* theVertices, int theNumTriangles, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, float tx, float ty, bool blend) override;  // 0x599B00
	void Init();  // 0x5904D0
	void NormalDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor);  // 0x590560
	void AdditiveDrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor);  // 0x590E10
	void NormalDrawLineAA(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor);  // 0x5914D0
	void AdditiveBlt(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor);  // 0x5933A0
	void NormalBlt(Sexy::Image* theImage, int theX, int theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor);  // 0x593E70
	static bool BltRotatedClipHelper(float& theX, float& theY, const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, double theRot, Sexy::FRect& theDestRect, float theRotCenterX, float theRotCenterY);  // 0x594DB0
	static bool StretchBltClipHelper(const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Rect& theDestRect, Sexy::FRect& theSrcRectOut, Sexy::Rect& theDestRectOut);  // 0x595160
	static bool StretchBltMirrorClipHelper(const Sexy::Rect& theSrcRect, const Sexy::Rect& theClipRect, const Sexy::Rect& theDestRect, Sexy::FRect& theSrcRectOut, Sexy::Rect& theDestRectOut);  // 0x595260
	void SlowStretchBlt(Sexy::Image* theImage, const Sexy::Rect& theDestRect, const Sexy::FRect& theSrcRect);  // 0x597EA0
	void FastStretchBlt(Sexy::Image* theImage, const Sexy::Rect& theDestRect, const Sexy::FRect& theSrcRect, const Sexy::Color& theColor);  // 0x599310
	static void BltMatrixHelper(Sexy::Image* theImage, float x, float y, const Sexy::SexyMatrix3& theMatrix, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, const Sexy::Rect& theSrcRect, void* theSurface, int theBytePitch, int thePixelFormat, bool blend);  // 0x5995C0
	static void BltTrianglesTexHelper(Sexy::Image* theTexture, const Sexy::TriVertex* theVertices, int theNumTriangles, const Sexy::Color& theColor, int theDrawMode, void* theSurface, int theBytePitch, int thePixelFormat, float tx, float ty, bool blend);  // 0x599860
};
}
