// Offline tests for the 1051 helpers. No call here requires a running LawnApp.
#include "PVZ/PVZ.h"
#include "ModInterface/IUIExtension.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>

// Only the native pool headers and ID words are read. Do not call 1051 constructors offline.
template<class Owner, class T, class ID>
static void CheckObjectID(Owner* owner, DataArray<T>& pool, ID (Owner::*get)(T*), T* (Owner::*find)(ID))
{
	using Item = typename DataArray<T>::DataArrayItem;
	auto items = static_cast<Item*>(calloc(2, sizeof(Item)));
	pool.mBlock = items;
	pool.mMaxSize = pool.mMaxUsedCount = pool.mFreeListHead = pool.mSize = 2;
	items[1].mID = 0xDA110001;
	auto p = &items[1].mItem;
	auto id = (owner->*get)(p);
	assert((unsigned)id == items[1].mID && (owner->*find)(id) == p);
	assert(!(owner->*get)(nullptr) && !(owner->*find)((ID)0));
	assert(!(owner->*get)((T*)owner) && !(owner->*find)((ID)0xDA110002));
	items[1].mID = 2;
	assert(!(owner->*get)(p) && !(owner->*find)(id));
	items[1].mID = 0xDA120001;
	assert(!(owner->*find)(id) && (owner->*find)((owner->*get)(p)) == p);
	free(items);
	pool.mBlock = nullptr;
}

static void TestObjectIDs()
{
	auto board = static_cast<Board*>(calloc(1, sizeof(Board)));
	CheckObjectID(board, board->mProjectiles, &Board::ProjectileGetID, &Board::ProjectileTryToGet);
	CheckObjectID(board, board->mCoins, &Board::CoinGetID, &Board::CoinTryToGet);
	CheckObjectID(board, board->mLawnMowers, &Board::LawnMowerGetID, &Board::LawnMowerTryToGet);
	CheckObjectID(board, board->mGridItems, &Board::GridItemGetID, &Board::GridItemTryToGet);
	free(board);

	auto app = static_cast<LawnApp*>(calloc(1, sizeof(LawnApp)));
	EffectSystem effects;
	for (int i = 0; i < 2; ++i)
	{
		assert(!app->AttachmentTryToGet((AttachmentID)1) && !app->TrailTryToGet((TrailID)1));
		assert(!app->ParticleTryToGet((ParticleSystemID)1) && !app->ReanimationTryToGet((ReanimationID)1));
		assert(!app->TodParticleTryToGet((ParticleID)1) && !app->ParticleEmitterTryToGet((ParticleEmitterID)1));
		app->mEffectSystem = &effects;
	}
	auto particles = effects.mParticleHolder = static_cast<TodParticleHolder*>(calloc(1, sizeof(TodParticleHolder)));
	auto attachments = effects.mAttachmentHolder = static_cast<AttachmentHolder*>(calloc(1, sizeof(AttachmentHolder)));
	auto trails = effects.mTrailHolder = static_cast<TrailHolder*>(calloc(1, sizeof(TrailHolder)));
	CheckObjectID(app, particles->mParticleSystems, &LawnApp::ParticleGetID, &LawnApp::ParticleTryToGet);
	CheckObjectID(app, particles->mEmitters, &LawnApp::ParticleEmitterGetID, &LawnApp::ParticleEmitterTryToGet);
	CheckObjectID(app, particles->mParticles, &LawnApp::TodParticleGetID, &LawnApp::TodParticleTryToGet);
	CheckObjectID(app, attachments->mAttachments, &LawnApp::AttachmentGetID, &LawnApp::AttachmentTryToGet);
	CheckObjectID(app, trails->mTrails, &LawnApp::TrailGetID, &LawnApp::TrailTryToGet);
	free(particles);
	free(attachments);
	free(trails);
	free(app);
	effects.mParticleHolder = nullptr;
	effects.mAttachmentHolder = nullptr;
	effects.mTrailHolder = nullptr;
}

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
	TestObjectIDs();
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
