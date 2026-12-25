// Offline tests for the 1051 helpers. No call here requires a running LawnApp.
#include "PVZ/PVZ.h"
#include <cassert>
#include <cstdio>

static void TestPlantAndZombieTypes()
{
	assert(Plant::GetImage(SEED_NONE) == nullptr);
	assert(Plant::IsFlying(SEED_INSTANT_COFFEE));
	assert(!Plant::IsFlying(SEED_PEASHOOTER));

	assert(Zombie::ZombieTypeCanGoOnHighGround(ZOMBIE_NORMAL));
	assert(!Zombie::ZombieTypeCanGoOnHighGround(ZOMBIE_ZAMBONI));
	assert(!Zombie::ZombieTypeCanGoOnHighGround(ZOMBIE_BOBSLED));
	assert(Board::IsZombieTypePoolOnly(ZOMBIE_SNORKEL));
	assert(Board::IsZombieTypePoolOnly(ZOMBIE_DOLPHIN_RIDER));
	assert(!Board::IsZombieTypePoolOnly(ZOMBIE_DUCKY_TUBE));
	assert(Board::IsZombieTypeSpawnedOnly(ZOMBIE_IMP));
	assert(!Board::IsZombieTypeSpawnedOnly(ZOMBIE_GARGANTUAR));
	assert(Board::MakeRenderOrder(RENDER_LAYER_ZOMBIE, 8, 12) == 383012);
}

static void TestAnimationDefaults()
{
	ReanimatorTrack aTrack;
	assert(aTrack.mName && !aTrack.mName[0]);
	assert(!aTrack.mTransforms && aTrack.mTransformCount == 0);

	ReanimatorDefinition aDefinition;
	assert(!aDefinition.mTracks && !aDefinition.mReanimAtlas);
	assert(aDefinition.mTrackCount == 0 && aDefinition.mFPS == 12.0f);

	float aPrevious = 12.5f;
	float aFrame = DEFAULT_FIELD_PLACEHOLDER;
	ReanimationFillInMissingData(aPrevious, aFrame);
	assert(aFrame == 12.5f);
	aFrame = 0.0f;
	ReanimationFillInMissingData(aPrevious, aFrame);
	assert(aPrevious == 0.0f);

	void* aPreviousImage = &aTrack;
	void* anImage = nullptr;
	ReanimationFillInMissingData(aPreviousImage, anImage);
	assert(anImage == &aTrack);
	anImage = &aDefinition;
	ReanimationFillInMissingData(aPreviousImage, anImage);
	assert(aPreviousImage == &aDefinition);
}

// Ratio defines its operators outside the class, inline in Ratio.h.
static void TestRatioOperators()
{
	const Sexy::Ratio aHalf(1, 2);
	const Sexy::Ratio aFull;
	assert(aHalf == Sexy::Ratio(2, 4));
	assert(aHalf != aFull && aHalf < aFull && aFull > aHalf);
	assert(aHalf * 10 == 5 && aHalf / 10 == 20);
}

int main()
{
	TestPlantAndZombieTypes();
	TestAnimationDefaults();
	TestRatioOperators();
	EffectSystem anEffect;
	assert(!anEffect.mParticleHolder && !anEffect.mTrailHolder && !anEffect.mReanimationHolder && !anEffect.mAttachmentHolder);
	FoleyInstance aFoley;
	assert(!aFoley.mInstance && !aFoley.mRefCount && !aFoley.mPaused && !aFoley.mStartTime && !aFoley.mPauseOffset);
	puts("PVZMemberTests passed");
}
