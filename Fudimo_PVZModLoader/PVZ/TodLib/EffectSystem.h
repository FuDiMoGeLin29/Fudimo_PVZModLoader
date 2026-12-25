#pragma once
#include "../PVZForward.h"
#include <Windows.h>

#define MAX_TRIANGLES 256

namespace Sexy
{
	class Image;
}

namespace Sexy
{

	///////////////////////////////////////////////////////////////////////////////
	///////////////////////////////////////////////////////////////////////////////
	class TriVertex
	{
	public:
		float x, y, u, v;
		DWORD color; //ARGB (0 = use color specified in function call)

	public:
		//TriVertex() { color = 0; }
		//TriVertex(float theX, float theY) : x(theX), y(theY) { color = 0; }
		//TriVertex(float theX, float theY, float theU, float theV) : x(theX), y(theY), u(theU), v(theV) { color = 0; }
		//TriVertex(float theX, float theY, float theU, float theV, DWORD theColor) : x(theX), y(theY), u(theU), v(theV), color(theColor) { }
	};

} // namespace Sexy

class TodTriVertex
{
public:
	float						x;
	float						y;
	float						u;
	float						v;
	unsigned long				color;
};

class TodTriangleGroup
{
public:
	Sexy::Image* mImage;
	Sexy::TriVertex				mVertArray[MAX_TRIANGLES][3];
	int							mTriangleCount;
	int							mDrawMode;

	//TodTriangleGroup();
	//void						DrawGroup(Sexy::Graphics* g);
	//void						AddTriangle(Sexy::Graphics* g, Sexy::Image* theImage, const Sexy::SexyMatrix3& theMatrix, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, const Sexy::Rect& theSrcRect);

public:
	TodTriangleGroup();  // 0x4461B0
	void DrawGroup(Sexy::Graphics* g);  // 0x4461F0
	void AddTriangle(Sexy::Graphics* g, Sexy::Image* theImage, const Sexy::SexyMatrix3& theMatrix, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, const Sexy::Rect& theSrcRect);  // 0x446300
};

class TodParticleHolder;
class TrailHolder;
class ReanimationHolder;
class AttachmentHolder;
class EffectSystem
{
public:
	TodParticleHolder* mParticleHolder = nullptr;
	TrailHolder* mTrailHolder = nullptr;
	ReanimationHolder* mReanimationHolder = nullptr;
	AttachmentHolder* mAttachmentHolder = nullptr;

	//void						EffectSystemInitialize();
	//void						EffectSystemDispose();
	//void						EffectSystemFreeAll();
	//void						ProcessDeleteQueue();
	//void						Update();

public:
	void EffectSystemInitialize();  // 0x445330
	void EffectSystemDispose();  // 0x445490
	void EffectSystemFreeAll();  // 0x4455E0
	void ProcessDeleteQueue();  // 0x445680
	void Update();  // 0x445890
};

unsigned int Tod_leClip(Sexy::TriVertex** src, Sexy::TriVertex** dst, const float edge);  // 0x445D00

unsigned int Tod_reClip(Sexy::TriVertex** src, Sexy::TriVertex** dst, const float edge);  // 0x445E00

unsigned int Tod_teClip(Sexy::TriVertex** src, Sexy::TriVertex** dst, const float edge);  // 0x445F00

unsigned int Tod_beClip(Sexy::TriVertex** src, Sexy::TriVertex** dst, const float edge);  // 0x446000

unsigned int Tod_clipShape(Sexy::TriVertex** dst, Sexy::TriVertex* src, const float left, const float right, const float top, const float bottom);  // 0x446100

// The game changes this pointer when it creates and tears down the effect system.
extern EffectSystem* const& gEffectSystem;
