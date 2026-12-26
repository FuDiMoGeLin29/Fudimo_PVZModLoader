#pragma once
#include "../PVZForward.h"
#include "../SexyAppFramework/ResourceManager.h"
#include "../SexyAppFramework/Graphics.h"
#include "../SexyAppFramework/Image.h"
#include <stdint.h>
#include "../std_string_PVZ.h"

struct TodWeightedGridArray
{
	int					mX;
	int					mY;
	int					mWeight;
};

class TodSmoothArray
{
public:
	int					mItem;
	float				mWeight;
	float				mLastPicked;
	float				mSecondLastPicked;
};

enum DrawStringJustification
{
	DS_ALIGN_LEFT,
	DS_ALIGN_RIGHT,
	DS_ALIGN_CENTER,
	DS_ALIGN_LEFT_VERTICAL_MIDDLE,
	DS_ALIGN_RIGHT_VERTICAL_MIDDLE,
	DS_ALIGN_CENTER_VERTICAL_MIDDLE
};

enum TodCurves
{
    CURVE_CONSTANT,             // 常函数曲线
    CURVE_LINEAR,               // 线性曲线
    CURVE_EASE_IN,              // 二次曲线（缓入）
    CURVE_EASE_OUT,             // 二次曲线（缓出）
    CURVE_EASE_IN_OUT,          // 缓入缓出曲线
    CURVE_EASE_IN_OUT_WEAK,     // 缓入缓出曲线（效果减弱）
    CURVE_FAST_IN_OUT,          // 快入快出曲线
    CURVE_FAST_IN_OUT_WEAK,     // 快入快出曲线（效果减弱）
    CURVE_WEAK_FAST_IN_OUT,     // 【废弃】弱快入快出曲线
    CURVE_BOUNCE,               // 弹跳效果曲线
    CURVE_BOUNCE_FAST_MIDDLE,   // 弹跳效果曲线（尖形）
    CURVE_BOUNCE_SLOW_MIDDLE,   // 弹跳效果曲线（罩形）
    CURVE_SIN_WAVE,             // 正弦曲线
    CURVE_EASE_SIN_WAVE         // 缓入缓出的正弦曲线
};

void TodDrawImageScaledF(Sexy::Graphics* g, Sexy::Image* theImage, float thePosX, float thePosY, float theScaleX, float theScaleY);

inline void	SetBit(uint32_t& theNum, int theIdx, bool theValue = true) { if (theValue) theNum |= 1 << theIdx; else theNum &= ~(1 << theIdx); }
inline bool				TestBit(uint32_t theNum, int theIdx) { return theNum & (1 << theIdx); }

[[deprecated("Use TodDrawStringFix")]]
void TodDrawString(Sexy::Graphics* g, const std_string_PVZ& theText, int thePosX, int thePosY, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification);
void TodDrawStringFix(Sexy::Graphics* g, const std_string_PVZ& theText, int thePosX, int thePosY, Sexy::Font* theFont, const Sexy::Color& theColor, DrawStringJustification theJustification);

bool TodLoadResources(const std_string_PVZ& theGroup);

int TodAnimateCurve(int theTimeStart, int theTimeEnd, int theTimeAge, int thePositionStart, int thePositionEnd, TodCurves theCurve);

void TodBltMatrix(Sexy::Graphics* g, Sexy::Image* theImage, const Sexy::SexyMatrix3& theTransform, const Sexy::Rect& theClipRect, const Sexy::Color& theColor, int theDrawMode, const Sexy::Rect& theSrcRect);

class TodResourceManager : public Sexy::ResourceManager
{
public:

	bool TodLoadResources(const std_string_PVZ& theGroup);  // 0x513140
	void AddImageToMap(Sexy::SharedImageRef* theImage, const std_string_PVZ& thePath);  // 0x513230
	bool TodLoadNextResource();  // 0x513330
};

class TodWeightedArray
{
public:
	int mItem;	// +0x0
	int mWeight;	// +0x4

};

int FloatRoundToInt(float theFloatValue);  // 0x407AE0

float Distance2D(float x1, float y1, float x2, float y2);  // 0x407B10

float TodCurveSineWave(float theTime);  // 0x41F190

int FloatApproxEqual(float theFloatVal1, float theFloatVal2);  // 0x46C6F0

std_string_PVZ TodGetCurrentLevelName();  // 0x5114E0

TodWeightedArray* TodPickArrayItemFromWeightedArray(int theCount, TodWeightedArray* theArray);  // 0x511520

TodWeightedGridArray* TodPickFromWeightedGridArray(int theCount, TodWeightedGridArray* theArray);  // 0x511570

float TodCalcSmoothWeight(float aWeight, float aLastPicked, float aSecondLastPicked);  // 0x5115C0

int TodPickFromSmoothArray(TodSmoothArray* theArray);  // 0x5116B0

void TodUpdateSmoothArrayPick(TodSmoothArray* theArray, int thePickIndex);  // 0x5117F0

float TodCurveS(float theTime);  // 0x5118C0

float TodCurveInvQuadS(float theTime);  // 0x5118F0

float TodCurveBounce(float theTime);  // 0x511970

float TodCurveEvaluate(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve);  // 0x5119B0

float TodCurveEvaluateClamped(float theTime, float thePositionStart, float thePositionEnd, TodCurves theCurve);  // 0x511B30

float TodAnimateCurveFloatTime(float theTimeStart, float theTimeEnd, float theTimeAge, float thePositionStart, float thePositionEnd, TodCurves theCurve);  // 0x511BA0

float TodAnimateCurveFloat(int theTimeStart, int theTimeEnd, int theTimeAge, float thePositionStart, float thePositionEnd, TodCurves theCurve);  // 0x511BF0

void TodDrawImageCelScaled(Sexy::Graphics* g, Sexy::Image* theImageStrip, int thePosX, int thePosY, int theCelRow, float theScaleX, float theScaleY);  // 0x511D90

[[deprecated("Use TodDrawStringMatrixFix")]]
void TodDrawStringMatrix(Sexy::Graphics* g, Sexy::Font* theFont, const Sexy::SexyMatrix3& theMatrix, const std_string_PVZ& theString, const Sexy::Color& theColor);  // 0x511E50
void TodDrawStringMatrixFix(Sexy::Graphics* g, Sexy::Font* theFont, const Sexy::SexyMatrix3& theMatrix, const std_string_PVZ& theString, const Sexy::Color& theColor);

void TodDrawImageCelF(Sexy::Graphics* g, Sexy::Image* theImageStrip, float thePosX, float thePosY, int theCelCol);  // 0x512570

void TodScaleRotateTransformMatrix(Sexy::SexyMatrix3& m, float x, float y, float rad, float theScaleX, float theScaleY);  // 0x5125D0

void TodDrawImageCelCenterScaledF(Sexy::Graphics* g, Sexy::Image* theImageStrip, float thePosX, float thePosY, int theCelCol, float theScaleX, float theScaleY);  // 0x5127C0

void TodDrawImageCelScaledF(Sexy::Graphics* g, Sexy::Image* theImageStrip, float thePosX, float thePosY, int theCelCol, int theCelRow, float theScaleX, float theScaleY);  // 0x512880

void TodDrawImageCenterScaledF(Sexy::Graphics* g, Sexy::Image* theImage, float thePosX, float thePosY, float theScaleX, float theScaleY);  // 0x512A10

unsigned long AverageNearByPixels(Sexy::MemoryImage* theImage, unsigned long* thePixel, int x, int y);  // 0x512AC0

void TodSandImageIfNeeded(Sexy::MemoryImage* theImage);

void FixPixelsOnAlphaEdgeForBlending(Sexy::Image* theImage);  // 0x512C60

void SexyMatrix3Inverse(const Sexy::SexyMatrix3& m, Sexy::SexyMatrix3& r);  // 0x512D00

void SexyMatrix3Multiply(Sexy::SexyMatrix3& m, const Sexy::SexyMatrix3& l, const Sexy::SexyMatrix3& r);  // 0x512E20

Sexy::Color GetFlashingColor(int theCounter, int theFlashTime);  // 0x512F20

int ColorComponentMultiply(int theColor1, int theColor2);  // 0x513020

Sexy::Color ColorsMultiply(const Sexy::Color& theColor1, const Sexy::Color& theColor2);  // 0x513050

TodAllocator* FindGlobalAllocator(int theSize);  // 0x513570

void FreeGlobalAllocators();  // 0x513600

std_string_PVZ TodReplaceString(const std_string_PVZ& theText, const char* theStringToFind, const std_string_PVZ& theStringToSubstitute);  // 0x513660

std_string_PVZ TodReplaceNumberString(const std_string_PVZ& theText, const char* theStringToFind, int theNumber);  // 0x513720

Sexy::Color ColorsAdd(const Sexy::Color& theColor1, const Sexy::Color& theColor2);  // 0x512F80

bool TodIsPointInPolygon(const Sexy::SexyVector2* thePolygonPoint, const Sexy::SexyVector2& theCheckPoint);  // 0x5137F0

bool TodHasUsedCheatKeys();  // 0x511510

bool TodAppCloseRequest();  // 0x511510
