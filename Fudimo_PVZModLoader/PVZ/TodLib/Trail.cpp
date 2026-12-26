#include "Trail.h"

int& gTrailDefCount = *reinterpret_cast<int*>(0x6A9F20);
TrailDefinition*& gTrailDefArray = *reinterpret_cast<TrailDefinition**>(0x6A9F24);
int& gTrailParamArraySize = *reinterpret_cast<int*>(0x6A9F28);
TrailParams*& gTrailParamArray = *reinterpret_cast<TrailParams**>(0x6A9F2C);

#include "../SexyAppFramework/Common.h"
#include <cmath>

TrailType Trail::GetTrailType() const
{
	auto offset = (uintptr_t)mDefinition - (uintptr_t)gTrailDefArray;
	if (!gTrailDefArray || !mDefinition || offset % sizeof(TrailDefinition) ||
		offset / sizeof(TrailDefinition) >= (unsigned)gTrailDefCount) return TRAIL_NONE;
	return (TrailType)(offset / sizeof(TrailDefinition));
}

Trail* TrailHolder::AllocTrail(int theRenderOrder, TrailType theTrailType)
{
	return AllocTrailFromDef(theRenderOrder, GetTrailDefinition(theTrailType));
}

Trail* TrailHolder::AllocTrailFromDef(int theRenderOrder, TrailDefinition* theDefinition)
{
	if (!theDefinition || !theDefinition->mImage || !theDefinition->mTrailDuration.mNodes ||
		theDefinition->mTrailDuration.mCountNodes <= 0) return nullptr;
	float duration = FloatTrackEvaluate(theDefinition->mTrailDuration, 0.0f, RandRangeFloat(0.0f, 1.0f));
	if (!std::isfinite(duration) || duration >= 2147483648.0f) return nullptr;
	auto trail = mTrails.DataArrayAlloc();
	if (!trail) return nullptr;
	trail->mTrailHolder = this;
	trail->mDefinition = theDefinition;
	trail->mRenderOrder = theRenderOrder;
	// Draw 以 duration - 1 为分母。
	trail->mTrailDuration = duration >= 2 ? (int)duration : 2;
	trail->mColorOverride = Sexy::Color(255, 255, 255, 255);
	for (float& value : trail->mTrailInterp) value = RandRangeFloat(0.0f, 1.0f);
	return trail;
}
