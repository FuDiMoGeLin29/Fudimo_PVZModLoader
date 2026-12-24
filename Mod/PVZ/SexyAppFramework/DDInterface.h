#pragma once
#include <ddraw.h>
#include "CritSect.h"
#include "NativeDisplay.h"
#include "../PVZForward.h"
#include "Ratio.h"
#include "Rect.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class DDInterface : public Sexy::NativeDisplay
{
public:
	Sexy::SexyAppBase* mApp;	// +0x2C
	Sexy::D3DInterface* mD3DInterface;	// +0x30
	Sexy::D3DTester* mD3DTester;	// +0x34
	bool mIs3D;	// +0x38
	Sexy::CritSect mCritSect;	// +0x3C
	bool mInRedraw;	// +0x54
	IDirectDraw* mDD;	// +0x58
	IDirectDraw7* mDD7;	// +0x5C
	IDirectDrawSurface* mPrimarySurface;	// +0x60
	IDirectDrawSurface* mSecondarySurface;	// +0x64
	IDirectDrawSurface* mDrawSurface;	// +0x68
	IDirectDrawSurface* mWindowScaleBuffers[4];	// +0x6C
	int mWidth;	// +0x7C
	int mHeight;	// +0x80
	Sexy::Ratio mAspect;	// +0x84
	int mDesktopWidth;	// +0x8C
	int mDesktopHeight;	// +0x90
	Sexy::Ratio mDesktopAspect;	// +0x94
	bool mIsWidescreen;	// +0x9C
	int mDisplayWidth;	// +0xA0
	int mDisplayHeight;	// +0xA4
	Sexy::Ratio mDisplayAspect;	// +0xA8
	Sexy::Rect mPresentationRect;	// +0xB0
	int mFullscreenBits;	// +0xC0
	unsigned long mRefreshRate;	// +0xC4
	unsigned long mMillisecondsPerFrame;	// +0xC8
	int mScanLineFailCount;	// +0xCC
	int* mRedAddTable;	// +0xD0
	int* mGreenAddTable;	// +0xD4
	int* mBlueAddTable;	// +0xD8
	unsigned long mRedConvTable[256];	// +0xDC
	unsigned long mGreenConvTable[256];	// +0x4DC
	unsigned long mBlueConvTable[256];	// +0x8DC
	bool mInitialized;	// +0xCDC
	HWND__* mHWnd;	// +0xCE0
	bool mIsWindowed;	// +0xCE4
	Sexy::DDImage* mScreenImage;	// +0xCE8
	Sexy::DDImage* mSecondarySurfaceImage;	// +0xCEC
	UnknownClass<0xC> mDDImageSet;	// +0xCF0
	bool mVideoOnlyDraw;	// +0xCFC
	unsigned long mInitCount;	// +0xD00
	int mCursorWidth;	// +0xD04
	int mCursorHeight;	// +0xD08
	int mNextCursorX;	// +0xD0C
	int mNextCursorY;	// +0xD10
	int mCursorX;	// +0xD14
	int mCursorY;	// +0xD18
	Sexy::Image* mCursorImage;	// +0xD1C
	bool mHasOldCursorArea;	// +0xD20
	IDirectDrawSurface* mOldCursorArea;	// +0xD24
	IDirectDrawSurface* mNewCursorArea;	// +0xD28
	Sexy::DDImage* mOldCursorAreaImage;	// +0xD2C
	Sexy::DDImage* mNewCursorAreaImage;	// +0xD30
	std_string_PVZ mErrorString;	// +0xD34
	enum
	{
		RESULT_OK = 0,
		RESULT_FAIL = 1,
		RESULT_DD_CREATE_FAIL = 2,
		RESULT_SURFACE_FAIL = 3,
		RESULT_EXCLUSIVE_FAIL = 4,
		RESULT_DISPCHANGE_FAIL = 5,
		RESULT_INVALID_COLORDEPTH = 6,
		RESULT_3D_FAIL = 7,
	};

	DDInterface(Sexy::SexyAppBase* theApp);  // 0x560F50
	virtual ~DDInterface();  // 0x561180
	static std_string_PVZ ResultToString(int theResult);  // 0x561270
	bool GotDXError(HRESULT theResult, const char* theMsg);  // 0x561330
	Sexy::DDImage* GetScreenImage();  // 0x561400
	HRESULT CreateSurface(DDSURFACEDESC2* theDesc, IDirectDrawSurface** theSurface);  // 0x561410
	static void ClearSurface(IDirectDrawSurface* theSurface);  // 0x561620
	bool Do3DTest(HWND theWindow);  // 0x5616B0
	int Init(HWND theWindow, bool IsWindowed);  // 0x561780
	void WindowResize(int theWidth, int theHeight);  // 0x5629B0
	void SetVideoOnlyDraw(bool videoOnlyDraw);  // 0x562B30
	void AddDDImage(Sexy::DDImage* theDDImage);  // 0x562CA0
	void RemoveDDImage(Sexy::DDImage* theDDImage);  // 0x562D10
	void Remove3DData(Sexy::MemoryImage* theImage);  // 0x562DC0
	void Cleanup();  // 0x562DD0
	bool Redraw(const Sexy::Rect* theClipRect);  // 0x562F60
	void RestoreOldCursorAreaFrom(IDirectDrawSurface* theSurface);  // 0x5636D0
	void DrawCursorTo(IDirectDrawSurface* theSurface, bool adjust);  // 0x5637F0
	void MoveCursorTo(IDirectDrawSurface* theSurface, int theNewCursorX, int theNewCursorY);  // 0x563C30
	bool SetCursorImage(Sexy::Image* theImage);  // 0x5642A0
	void SetCursorPos(int theCursorX, int theCursorY);  // 0x5642D0
};
}
