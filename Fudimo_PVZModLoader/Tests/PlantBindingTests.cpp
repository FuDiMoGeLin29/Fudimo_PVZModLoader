// Build with the SDK include directory. Only the game calls are simulated.
#include "ModInterface/ModInterfaceIncludes.h"
#include "PVZ/PVZ.h"
static const char* ModId() { return "ExampleMod"; }
#include "PeashooterExample.inl"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" __declspec(dllimport) void RunPlantBindingTest(void (*client)(IModInformation*));
static PlantDefinition definitions[NUM_SEED_TYPES];
PlantDefinition* gPlantDefs = definitions;
static Reanimation* body;
static Reanimation* head;
static int created, cached;
static bool stem, idle, layer;
static const char* bound;
static ReanimationID bodyId = (ReanimationID)0x10001;
static ReanimationID headId = (ReanimationID)0x20002;

Reanimation* LawnApp::ReanimationTryToGet(ReanimationID id)
{
	return id == bodyId ? body : id == headId ? head : nullptr;
}

ReanimationID LawnApp::ReanimationGetID(Reanimation* anim)
{
	assert(anim == head);
	return headId;
}

Reanimation* LawnApp::AddReanimation(float x, float y, int order, ReanimationType type)
{
	assert(!x && !y && order == 102 && type == REANIM_PEASHOOTER);
	++created;
	return head;
}

float Sexy::RandRangeFloat(float low, float high)
{
	assert(low == 15 && high == 20);
	return 17.5f;
}

bool Reanimation::TrackExists(const char* name)
{
	assert(this == body);
	if (!strcmp(name, "anim_stem")) return stem;
	if (!strcmp(name, "anim_idle")) return idle;
	assert(!strcmp(name, "anim_head_idle"));
	return layer;
}

void Reanimation::SetFramesForLayer(const char* name)
{
	assert(this == head && !strcmp(name, "anim_head_idle"));
}

void Reanimation::AttachToAnotherReanimation(Reanimation* parent, const char* name)
{
	assert(this == head && parent == body);
	bound = name;
}

Sexy::MemoryImage* ReanimatorCache::MakeCachedPlantFrame(SeedType type, DrawVariation variation)
{
	assert(type == SEED_PEASHOOTER && variation == VARIATION_NORMAL);
	++cached;
	return (Sexy::MemoryImage*)0x2468;
}

static void TestBinding(IModInformation* info)
{
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	auto plant = (Plant*)calloc(1, sizeof(Plant));
	app->mReanimatorCache = (ReanimatorCache*)calloc(1, sizeof(ReanimatorCache));
	body = (Reanimation*)calloc(1, sizeof(Reanimation));
	head = (Reanimation*)calloc(1, sizeof(Reanimation));
	body->mReanimationType = REANIM_PEASHOOTER;
	plant->mApp = app;
	plant->mRenderOrder = 100;
	plant->mSeedType = (SeedType)(SEED_ZOMBIE_IMP + 2);
	PeashooterExample::Shooter shooter;
	shooter.Initialize(nullptr, nullptr);
	plant->mApp = nullptr;
	shooter.Initialize(plant, nullptr);
	plant->mApp = app;
	shooter.Initialize(plant, nullptr);
	plant->mBodyReanimID = bodyId;
	shooter.Initialize(plant, nullptr);
	idle = true;
	shooter.Initialize(plant, nullptr);
	assert(!created && !bound);
	layer = true;
	shooter.Initialize(plant, nullptr);
	assert(created == 1 && !strcmp(bound, "anim_idle"));
	assert(head->mLoopType == REANIM_LOOP && head->mAnimRate == body->mAnimRate && head->mAnimRate == 17.5f);
	assert(plant->mHeadReanimID == headId);
	shooter.Initialize(plant, nullptr);
	assert(created == 1);
	plant->mHeadReanimID = REANIMATIONID_NULL;
	stem = true;
	shooter.Initialize(plant, nullptr);
	assert(created == 2 && !strcmp(bound, "anim_stem") && plant->mSeedType == SEED_ZOMBIE_IMP + 2);

	PeashooterExample::Card card;
	card.LoadingCompleted(app);
	assert(!cached);
	card.AfterRegistration(info);
	card.LoadingCompleted(nullptr);
	auto cache = app->mReanimatorCache;
	app->mReanimatorCache = nullptr;
	card.LoadingCompleted(app);
	assert(!cached);
	app->mReanimatorCache = cache;
	card.LoadingCompleted(app);
	card.LoadingCompleted(app);
	auto& images = app->mReanimatorCache->mPlantImages;
	assert(cached == 1 && !images[SEED_PEASHOOTER] && images[SEED_ZOMBIE_IMP + 2] == (Sexy::MemoryImage*)0x2468);
	free(body);
	free(head);
	free(plant);
	free(app->mReanimatorCache);
	free(app);
}

int main()
{
	RunPlantBindingTest(TestBinding);
	puts("PASS: optional Mod plant example, native attach order, missing tracks, head ID, repeat init and independent card cache");
}
