#pragma once
#include "../PVZ/Lawn/LawnApp.h"
#include "../PVZ/TodLib/EffectSystem.h"
#include "../PVZ/TodLib/Reanimator.h"

namespace ObjectAnimation
{
	inline Reanimation* Create(LawnApp* theApp, ReanimationType theType, float theX, float theY, int theOrder)
	{
		if (theType < 0 || theType >= gReanimationParamArraySize || !theApp || !theApp->mEffectSystem)
			return nullptr;
		auto aHolder = theApp->mEffectSystem->mReanimationHolder;
		if (!aHolder || !aHolder->mReanimations.CanAlloc()) return nullptr;
		return theApp->AddReanimation(theX, theY, theOrder, theType);
	}

	inline void Play(Reanimation* theAnim, const char* theTrack, float theRate)
	{
		theAnim->mIsAttachment = true;
		theAnim->mLoopType = REANIM_LOOP;
		theAnim->mAnimRate = theRate;
		if (theTrack && *theTrack && theAnim->TrackExists(theTrack))
			theAnim->SetFramesForLayer(theTrack);
	}
}
