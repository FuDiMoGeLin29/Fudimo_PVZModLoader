#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class SWDiffuse
{
public:
	unsigned int a;	// +0x0
	unsigned int r;	// +0x4
	unsigned int g;	// +0x8
	unsigned int b;	// +0xC

};
}

namespace Sexy
{
class SWHelper
{
public:
	unsigned char mReserved0[0x1];

	static void SWDrawShape(Sexy::XYZStruct* theVerts, int theNumVerts, Sexy::MemoryImage* theImage, const Sexy::Color& theColor, const Sexy::Rect& theClipRect, void* theSurface, int thePitch, int thePixelFormat, bool blend, bool vertexColor);  // 0x5D7640
	static void SWDrawTriangle(bool textured, bool talpha, bool mod_argb, bool global_argb, Sexy::SWVertex* pVerts, unsigned int* pFrameBuffer, unsigned int bytepitch, Sexy::SWTextureInfo* textureInfo, Sexy::SWDiffuse& globalDiffuse, int thePixelFormat, bool blend);  // 0x5D7A60
};
}

namespace Sexy
{
class SWTextureInfo
{
public:
	const unsigned int* pTexture;	// +0x0
	unsigned int vShift;	// +0x4
	unsigned int uMask;	// +0x8
	unsigned int vMask;	// +0xC
	int pitch;	// +0x10
	unsigned int endpos;	// +0x14
	int height;	// +0x18

};
}

namespace Sexy
{
class SWVertex
{
public:
	int x;	// +0x0
	int y;	// +0x4
	int a;	// +0x8
	int r;	// +0xC
	int g;	// +0x10
	int b;	// +0x14
	int u;	// +0x18
	int v;	// +0x1C

};
}

namespace Sexy
{
class XYZStruct
{
public:
	float mX;	// +0x0
	float mY;	// +0x4
	float mU;	// +0x8
	float mV;	// +0xC
	long mDiffuse;	// +0x10

};
}

void lClip(Sexy::XYZStruct& dst, const Sexy::XYZStruct& on, const Sexy::XYZStruct& off, const float edge);  // 0x5D6F30

void rClip(Sexy::XYZStruct& dst, const Sexy::XYZStruct& on, const Sexy::XYZStruct& off, const float edge);  // 0x5D6F30

void tClip(Sexy::XYZStruct& dst, const Sexy::XYZStruct& on, const Sexy::XYZStruct& off, const float edge);  // 0x5D7060

void bClip(Sexy::XYZStruct& dst, const Sexy::XYZStruct& on, const Sexy::XYZStruct& off, const float edge);  // 0x5D7060

unsigned int leClip(Sexy::XYZStruct** src, Sexy::XYZStruct** dst, const float edge);  // 0x5D7190

unsigned int reClip(Sexy::XYZStruct** src, Sexy::XYZStruct** dst, const float edge);  // 0x5D7290

unsigned int teClip(Sexy::XYZStruct** src, Sexy::XYZStruct** dst, const float edge);  // 0x5D7390

unsigned int beClip(Sexy::XYZStruct** src, Sexy::XYZStruct** dst, const float edge);  // 0x5D7490

unsigned int clipShape(Sexy::XYZStruct** dst, Sexy::XYZStruct** src, const float left, const float right, const float top, const float bottom);  // 0x5D7590
