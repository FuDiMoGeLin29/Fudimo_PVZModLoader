// Offline tests for the 1051 helpers. No call here requires a running LawnApp.
#include "PVZ/PVZ.h"
#include "ModInterface/IUIExtension.h"
#include <cassert>
#include <cstdio>

static void TestStringFormats()
{
	TodStringListFormat format;
	assert(!format.mNewFont && !format.mLineSpacingOffset && !format.mFormatFlags);
	assert(format.mFormatName && !*format.mFormatName);
	assert(CharIsSpaceInFormat(' ', format));
	assert(!CharIsSpaceInFormat('\n', format));
	SetBit(format.mFormatFlags, TOD_FORMAT_HIDE_UNTIL_MAGNETSHROOM);
	assert(!CharIsSpaceInFormat('\n', format));
	SetBit(format.mFormatFlags, TOD_FORMAT_IGNORE_NEWLINES);
	assert(CharIsSpaceInFormat('\n', format));
	assert(!CharIsSpaceInFormat('\t', format) && !CharIsSpaceInFormat('\r', format));
	assert(!TodStringListReadFile(nullptr) && !TodStringListReadFile(""));
}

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

// Linking a real subclass checks the template's Widget/WidgetContainer MASM entries.
// The offline case only exercises the factory's opt-out branch.
struct PanelFactory : IUIExtension
{
	struct Panel : Sexy::Widget
	{
		void Draw(Sexy::Graphics* g) override {}
		void MouseDown(int x, int y, int clicks) override {}
	};

	Sexy::Widget* CreateWidget(const UIScreenContext& screen) override
	{
		return screen.mType == UIScreen::Board ? new Panel : nullptr;
	}
};

int main()
{
	PanelFactory panel;
	UIScreenContext menu = { UIScreen::GameSelector };
	assert(panel.GetVTableVersion() == 1 && !panel.CreateWidget(menu));
	FoleyParams sound;
	assert(sound.mFoleyType == FOLEY_NONE && !sound.mPitchRange && !sound.mFoleyFlags);
	for (auto sample : sound.mSfxID) assert(!sample);
	TestStringFormats();
	TestPlantAndZombieTypes();
	TestAnimationDefaults();
	TestRatioOperators();
	EffectSystem anEffect;
	assert(!anEffect.mParticleHolder && !anEffect.mTrailHolder && !anEffect.mReanimationHolder && !anEffect.mAttachmentHolder);
	FoleyInstance aFoley;
	assert(!aFoley.mInstance && !aFoley.mRefCount && !aFoley.mPaused && !aFoley.mStartTime && !aFoley.mPauseOffset);
	puts("PVZMemberTests passed");
}
