#pragma once
#include "DataArray.h"
#include "../SexyAppFramework/Color.h"
#include "Definition.h"
#include "../PVZForward.h"
#include "../SexyAppFramework/SexyVector.h"

enum TrailFlags
{
	TRAIL_FLAG_LOOPS,
};

enum TrailTracks
{
	TRACK_WIDTH_OVER_LENGTH,
	TRACK_WIDTH_OVER_TIME,
	TRACK_ALPHA_OVER_LENGTH,
	TRACK_ALPHA_OVER_TIME,
	NUM_TRAIL_TRACKS,
};

enum TrailID : unsigned int { TRAILID_NULL };

enum TrailType
{
	TRAIL_NONE = -1,
	TRAIL_ICE,
	NUM_TRAILS,
};

class TrailDefinition
{
public:
	Sexy::Image* mImage;	// +0x0
	int mMaxPoints;	// +0x4
	float mMinPointDistance;	// +0x8
	int mTrailFlags;	// +0xC
	FloatParameterTrack mTrailDuration;	// +0x10
	FloatParameterTrack mWidthOverLength;	// +0x18
	FloatParameterTrack mWidthOverTime;	// +0x20
	FloatParameterTrack mAlphaOverLength;	// +0x28
	FloatParameterTrack mAlphaOverTime;	// +0x30

	TrailDefinition();  // 0x51B7C0
};

class TrailHolder
{
public:
	DataArray<Trail> mTrails;	// +0x0
	Trail* AllocTrail(int theRenderOrder, TrailType theTrailType);
	Trail* AllocTrailFromDef(int theRenderOrder, TrailDefinition* theDefinition);

};

class TrailParams
{
public:
	TrailType mTrailType;	// +0x0
	const char* mTrailFileName;	// +0x4

};

class TrailPoint
{
public:
	Sexy::SexyVector2 aPos;	// +0x0

};

class Trail
{
public:
	TrailPoint mTrailPoints[20];	// +0x0
	int mNumTrailPoints;	// +0xA0
	bool mDead;	// +0xA4
	int mRenderOrder;	// +0xA8
	int mTrailAge;	// +0xAC
	int mTrailDuration;	// +0xB0
	TrailDefinition* mDefinition;	// +0xB4
	TrailHolder* mTrailHolder;	// +0xB8
	float mTrailInterp[4];	// +0xBC
	Sexy::SexyVector2 mTrailCenter;	// +0xCC
	bool mIsAttachment;	// +0xD4
	Sexy::Color mColorOverride;	// +0xD8

	TrailType GetTrailType() const;
	void AddPoint(float x, float y);  // 0x51BB30
	void Update();  // 0x51BC00
	bool GetNormalAtPoint(int nIndex, Sexy::SexyVector2& theNormal);  // 0x51BC40
	void Draw(Sexy::Graphics* g);  // 0x51BDD0
};

void* TrailDefinitionConstructor(void* thePointer);  // 0x51B7F0

bool TrailLoadADef(TrailDefinition* theTrailDef, const char* theTrailFileName);  // 0x51B830

void TrailLoadDefinitions();  // 0x51B960

void TrailFreeDefinitions();  // 0x51BAB0
// Includes registered trails once the game has loaded its definitions.
extern int& gTrailDefCount;
extern TrailDefinition*& gTrailDefArray;
extern int& gTrailParamArraySize;
extern TrailParams*& gTrailParamArray;
inline TrailDefinition* GetTrailDefinition(TrailType theType)
{
	return gTrailDefArray && (unsigned)theType < (unsigned)gTrailDefCount ? &gTrailDefArray[theType] : nullptr;
}
