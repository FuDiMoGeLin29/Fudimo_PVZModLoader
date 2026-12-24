#pragma once
#include <ddraw.h>
#include "../PVZForward.h"

namespace Sexy
{
enum D3DImageFlags
{
	D3DImageFlag_MinimizeNumSubdivisions	=			0x0001,
	D3DImageFlag_Use64By64Subdivisions		=			0x0002,
	D3DImageFlag_UseA4R4G4B4				=			0x0004,
	D3DImageFlag_UseA8R8G8B8				=			0x0008,
};
}

namespace Sexy
{
enum PixelFormat
{
	PixelFormat_Unknown				=			0x0000,
	PixelFormat_A8R8G8B8			=			0x0001,
	PixelFormat_A4R4G4B4			=			0x0002,
	PixelFormat_R5G6B5				=			0x0004,
	PixelFormat_Palette8			=			0x0008,
};
}

namespace Sexy
{
class D3DInterface
{
public:
	HWND__* mHWnd;	// +0x4
	int mWidth;	// +0x8
	int mHeight;	// +0xC
	IDirectDraw7* mDD;	// +0x10
	IDirectDrawSurface7* mDDSDrawSurface;	// +0x14
	IDirectDrawSurface7* mZBuffer;	// +0x18
	void* mD3D;	// +0x1C
	void* mD3DDevice;	// +0x20
	UnknownClass<0x18> mD3DViewport;	// +0x24
	bool mSceneBegun;	// +0x3C
	bool mIsWindowed;	// +0x3D
	UnknownClass<0xC> mImageSet;	// +0x40
	UnknownClass<0xC> mTransformStack;	// +0x4C

	D3DInterface();  // 0x564650
	virtual ~D3DInterface();  // 0x564730
	static bool CheckDXError(HRESULT theError, const char* theMsg);  // 0x5644E0
	static void MakeDDPixelFormat(Sexy::PixelFormat theFormatType, DDPIXELFORMAT* theFormat);  // 0x5647B0
	static Sexy::PixelFormat GetDDPixelFormat(DDPIXELFORMAT* theFormat);  // 0x564890
	static int PixelFormatsCallback(DDPIXELFORMAT* theFormat, void* lpContext);  // 0x564940
	void UpdateViewport();  // 0x564960
	static HRESULT EnumZBufferCallback(DDPIXELFORMAT* pddpf, void* pddpfDesired);  // 0x5649F0
	bool InitD3D();  // 0x564A20
	bool InitFromDDInterface(Sexy::DDInterface* theInterface);  // 0x564C30
	bool PreDraw();  // 0x564CA0
	bool CreateImageTexture(Sexy::MemoryImage* theImage);  // 0x567CF0
	static bool RecoverBits(Sexy::MemoryImage* theImage);  // 0x567DE0
	void RemoveMemoryImage(Sexy::MemoryImage* theImage);  // 0x567FE0
	void Cleanup();  // 0x568080
	void SetupDrawMode(int theDrawMode);  // 0x5681A0
	void Blt(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor, int theDrawMode, bool linearFilter);  // 0x5681F0
	void BltMirror(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor, int theDrawMode);  // 0x568290
	void BltClipF(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Rect* theClipRect, const Sexy::Color& theColor, int theDrawMode);  // 0x568330
	void StretchBlt(Sexy::Image* theImage, const Sexy::Rect& theDestRect, const Sexy::Rect& theSrcRect, const Sexy::Rect* theClipRect, const Sexy::Color& theColor, int theDrawMode, bool fastStretch, bool mirror);  // 0x5683A0
	void BltRotated(Sexy::Image* theImage, float theX, float theY, const Sexy::Rect* theClipRect, const Sexy::Color& theColor, int theDrawMode, double theRot, float theRotCenterX, float theRotCenterY, const Sexy::Rect& theSrcRect);  // 0x568470
	void BltTransformed(Sexy::Image* theImage, const Sexy::Rect* theClipRect, const Sexy::Color& theColor, int theDrawMode, const Sexy::Rect& theSrcRect, const Sexy::SexyMatrix3& theTransform, bool linearFilter, float theX, float theY, bool center);  // 0x568520
	void DrawLine(double theStartX, double theStartY, double theEndX, double theEndY, const Sexy::Color& theColor, int theDrawMode);  // 0x568730
	void FillRect(const Sexy::Rect& theRect, const Sexy::Color& theColor, int theDrawMode);  // 0x568960
	void FillPoly(const Sexy::Point* theVertices, int theNumVertices, const Sexy::Rect* theClipRect, const Sexy::Color& theColor, int theDrawMode, int tx, int ty);  // 0x568BE0
	void DrawTrianglesTex(const Sexy::TriVertex* theVertices, int theNumTriangles, const Sexy::Color& theColor, int theDrawMode, Sexy::Image* theTexture, float tx, float ty, bool blend, const Sexy::Rect* theClipRect);  // 0x568E30
	void Flush();  // 0x568EC0
};
}

namespace Sexy
{
class TextureData
{
public:
	UnknownClass<0x10> mTextures;	// +0x0
	IDirectDrawPalette* mPalette;	// +0x10
	int mWidth;	// +0x14
	int mHeight;	// +0x18
	int mTexVecWidth;	// +0x1C
	int mTexVecHeight;	// +0x20
	int mTexPieceWidth;	// +0x24
	int mTexPieceHeight;	// +0x28
	int mBitsChangedCount;	// +0x2C
	int mTexMemSize;	// +0x30
	float mMaxTotalU;	// +0x34
	float mMaxTotalV;	// +0x38
	Sexy::PixelFormat mPixelFormat;	// +0x3C
	unsigned long mImageFlags;	// +0x40

	TextureData();  // 0x565970
	~TextureData();  // 0x5659B0
	void ReleaseTextures();  // 0x565A10
	void CreateTextureDimensions(Sexy::MemoryImage* theImage);  // 0x565AA0
	void CreateTextures(Sexy::MemoryImage* theImage, IDirect3DDevice7* theDevice, IDirectDraw7* theDraw);  // 0x565D60
	void CheckCreateTextures(Sexy::MemoryImage* theImage, IDirect3DDevice7* theDevice, IDirectDraw7* theDraw);  // 0x566080
	IDirectDrawSurface7* GetTexture(int x, int y, int& width, int& height, float& u1, float& v1, float& u2, float& v2);  // 0x5660C0
	void Blt(IDirect3DDevice7* theDevice, float theX, float theY, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor);  // 0x566230
	void BltTransformed(IDirect3DDevice7* theDevice, const Sexy::SexyMatrix3& theTrans, const Sexy::Rect& theSrcRect, const Sexy::Color& theColor, const Sexy::Rect* theClipRect, float theX, float theY, bool center);  // 0x566C50
	void BltTriangles(IDirect3DDevice7* theDevice, const Sexy::TriVertex* theVertices, int theNumTriangles, unsigned long theColor, float tx, float ty, const Sexy::Rect* theClipRect);  // 0x5671F0
};
}

namespace Sexy
{
class TextureDataPiece
{
public:
	IDirectDrawSurface7* mTexture;	// +0x0
	int mWidth;	// +0x4
	int mHeight;	// +0x8

};
}

IDirectDrawSurface7* CreateTextureSurface(IDirect3DDevice7* theDevice, IDirectDraw7* theDraw, int theWidth, int theHeight, Sexy::PixelFormat theFormat);  // 0x564E00

void CopyImageToTexture8888(void* theDest, unsigned long theDestPitch, Sexy::MemoryImage* theImage, int offx, int offy, int theWidth, int theHeight, bool rightPad);  // 0x564F20

void CopyTexture8888ToImage(void* theDest, unsigned long theDestPitch, Sexy::MemoryImage* theImage, int offx, int offy, int theWidth, int theHeight);  // 0x565010

void CopyImageToTexture4444(void* theDest, unsigned long theDestPitch, Sexy::MemoryImage* theImage, int offx, int offy, int theWidth, int theHeight, bool rightPad);  // 0x565080

void CopyTexture4444ToImage(void* theDest, unsigned long theDestPitch, Sexy::MemoryImage* theImage, int offx, int offy, int theWidth, int theHeight);  // 0x565200

void CopyImageToTexture565(void* theDest, unsigned long theDestPitch, Sexy::MemoryImage* theImage, int offx, int offy, int theWidth, int theHeight, bool rightPad);  // 0x5652B0

void CopyTexture565ToImage(void* theDest, unsigned long theDestPitch, Sexy::MemoryImage* theImage, int offx, int offy, int theWidth, int theHeight);  // 0x565410

void CopyImageToTexturePalette8(void* theDest, unsigned long theDestPitch, Sexy::MemoryImage* theImage, int offx, int offy, int theWidth, int theHeight, bool rightPad);  // 0x5654D0

void CopyTexturePalette8ToImage(void* theDest, unsigned long theDestPitch, Sexy::MemoryImage* theImage, int offx, int offy, int theWidth, int theHeight);  // 0x565540

void CopyImageToTexture(IDirectDrawSurface7* theTexture, Sexy::MemoryImage* theImage, int offx, int offy, int texWidth, int texHeight, Sexy::PixelFormat theFormat);  // 0x565620

int GetClosestPowerOf2Above(int theNum);  // 0x5657E0

bool IsPowerOf2(int theNum);  // 0x565800

void GetBestTextureDimensions(int& theWidth, int& theHeight, bool isEdge, unsigned long theImageFlags);  // 0x565820

void SetLinearFilter(IDirect3DDevice7* theDevice, bool linear);  // 0x5661B0
