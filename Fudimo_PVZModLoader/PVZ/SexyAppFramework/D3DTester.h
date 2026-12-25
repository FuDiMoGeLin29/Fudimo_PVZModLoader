#pragma once
#include <ddraw.h>
#include "../PVZForward.h"
#include "../std_string_PVZ.h"

namespace Sexy
{
class D3DTestImage
{
public:
	unsigned long* mBits;	// +0x4
	int mWidth;	// +0x8
	int mHeight;	// +0xC

	D3DTestImage();  // 0x568EF0
	virtual ~D3DTestImage();  // 0x568F60
	void Create(int theWidth, int theHeight);  // 0x568F70
	void FreeImage();  // 0x568FC0
	void FillRect(int x, int theWidth, int theHeight, unsigned long theColor);  // 0x568FE0
	void MakeVerticalBands();  // 0x569020
	void CopyToTexture8888(IDirectDrawSurface7* theTexture, int offx, int offy);  // 0x569060
	void CopyToTexture4444(IDirectDrawSurface7* theTexture, int offx, int offy);  // 0x569180
	void DrawPieceToDevice(IDirect3DDevice7* theDevice, IDirectDrawSurface7* theTexture, float x, float y, int offx, int offy, unsigned long theColor);  // 0x5692F0
	void DrawToDevice(IDirect3DDevice7* theDevice, IDirectDrawSurface7* theTexture, int x, int y, unsigned long theColor);  // 0x569490
	static int ColorDistance(unsigned long c1, unsigned long c2);  // 0x569530
	bool IsUniformColor(unsigned long theColor, int& theNumMistakes);  // 0x569580
	int CheckUniformBands();  // 0x569600
};
}

namespace Sexy
{
class D3DTester
{
public:
	IDirectDraw7* mDD7;	// +0x4
	IDirectDrawSurface7* mPrimarySurface;	// +0x8
	IDirectDrawSurface7* mTextureSurface;	// +0xC
	IDirectDrawSurface7* mTextureSurface2;	// +0x10
	void* mD3D7;	// +0x14
	void* mD3DDevice7;	// +0x18
	void* mRegKey;	// +0x1C
	UnknownClass<0x10> mDisplayGUID;	// +0x20
	std_string_PVZ mDisplayDriver;	// +0x30
	std_string_PVZ mDisplayDescription;	// +0x4C
	Sexy::D3DTestImage mTestImage;	// +0x68
	std_string_PVZ mFailureReason;	// +0x78
	std_string_PVZ mWarning;	// +0x94
	unsigned long mMinVidMemory;	// +0xB0
	unsigned long mRecommendedVidMemory;	// +0xB4
	bool mCheckRegistry;	// +0xB8
	bool mShouldWriteToRegistry;	// +0xB9
	bool mResultsChanged;	// +0xBA
	int mDriverYear;	// +0xBC

	D3DTester();  // 0x569690
	virtual ~D3DTester();  // 0x569750
	bool CheckRegistry();  // 0x569840
	void WriteToRegistry();  // 0x569AB0
	static bool FileContains(FILE* theFile, const char* theString);  // 0x569BA0
	bool IsSupportedCard(const char* theDisplayDesc);  // 0x569D10
	bool Init(HWND theHWND, IDirectDraw7* theDDraw);  // 0x569DD0
	static int PixelFormatsCallback(DDPIXELFORMAT* theFormat, void* lpContext);  // 0x56A770
	void Cleanup();  // 0x56A790
	bool Fail(const std_string_PVZ& theStr);  // 0x56A820
	bool Warn(const std_string_PVZ& theStr);  // 0x56A830
	static void CheckDXError(HRESULT theResult, const char* theMsg);  // 0x56A850
	void CopyPrimaryToTestImage();  // 0x56A9D0
	bool TestAlphaBlend();  // 0x56AB30
	bool TestAdditiveBlend();  // 0x56ADC0
	bool TestAlphaAddBlend();  // 0x56B050
	bool TestAlphaModulate();  // 0x56B2E0
	bool TestClipProblem();  // 0x56B590
	bool DoTest();  // 0x56B780
	void SetVidMemoryConstraints(unsigned long theMin, unsigned long theRecommended);  // 0x56B7C0
	void TestD3D(HWND theHWND, IDirectDraw7* theDDraw);  // 0x56B7D0
};
}

namespace Sexy
{
class TestException
{
public:
	std_string_PVZ mMsg;	// +0x0

};
}

int D3DTestHighBit(unsigned long theMask);  // 0x569670
