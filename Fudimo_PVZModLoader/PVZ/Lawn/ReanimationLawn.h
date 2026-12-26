#pragma once
#include "../../ModInterface/Internal/PVZArray.h"
#include "../PVZForward.h"
#include "LawnMower.h"
#include "../SexyAppFramework/Graphics.h"
#include "../SexyAppFramework/MemoryImage.h"
#include "Plant.h"
#include "Zombie.h"

class LawnApp;

enum DrawVariation
{
	VARIATION_NORMAL,
	VARIATION_IMITATER,
	VARIATION_MARIGOLD_WHITE,
	VARIATION_MARIGOLD_MAGENTA,
	VARIATION_MARIGOLD_ORANGE,
	VARIATION_MARIGOLD_PINK,
	VARIATION_MARIGOLD_LIGHT_BLUE,
	VARIATION_MARIGOLD_RED,
	VARIATION_MARIGOLD_BLUE,
	VARIATION_MARIGOLD_VIOLET,
	VARIATION_MARIGOLD_LAVENDER,
	VARIATION_MARIGOLD_YELLOW,
	VARIATION_MARIGOLD_LIGHT_GREEN,
	VARIATION_ZEN_GARDEN,
	VARIATION_ZEN_GARDEN_WATER,
	VARIATION_SPROUT_NO_FLOWER,
	VARIATION_IMITATER_LESS,
	VARIATION_AQUARIUM
};

enum LawnMowerType;

class ReanimCacheImageVariation
{
public:
	SeedType				mSeedType;
	DrawVariation			mDrawVariation;
	Sexy::MemoryImage* mImage;
};

typedef TodList<ReanimCacheImageVariation> ImageVariationList;

class ReanimatorCache
{
public:
	PVZArray::List<PVZArray::Member::PlantImages, Sexy::MemoryImage*, SeedType::NUM_SEED_TYPES> mPlantImages;
	ImageVariationList		mImageVariationList;
	Sexy::MemoryImage* mLawnMowers[LawnMowerType::NUM_MOWER_TYPES];
	Sexy::MemoryImage* mZombieImages[ZombieType::NUM_CACHED_ZOMBIE_TYPES];
	LawnApp* mApp;

public:
	//void					ReanimatorCacheInitialize();
	//void					ReanimatorCacheDispose();
	//void					DrawCachedPlant(Sexy::Graphics* g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation);
	//void					DrawCachedMower(Sexy::Graphics* g, float thePosX, float thePosY, LawnMowerType theMowerType);
	//void					DrawCachedZombie(Sexy::Graphics* g, float thePosX, float thePosY, ZombieType theZombieType);
	static Sexy::MemoryImage* MakeBlankMemoryImage(int theWidth, int theHeight);
	static Sexy::MemoryImage* MakeCachedPlantFrame(SeedType theSeedType, DrawVariation theDrawVariation);
	static Sexy::MemoryImage* MakeCachedMowerFrame(LawnMowerType theMowerType);
	//Sexy::MemoryImage* MakeCachedZombieFrame(ZombieType theZombieType);
	void GetPlantImageSize(SeedType theSeedType, int& theOffsetX, int& theOffsetY, int& theWidth, int& theHeight);
	void static					DrawReanimatorFrame(Sexy::Graphics* g, float thePosX, float thePosY, ReanimationType theReanimationType, const char* theTrackName, DrawVariation theDrawVariation);
	//void					UpdateReanimationForVariation(Reanimation* theReanim, DrawVariation theDrawVariation);

public:
	static void UpdateReanimationForVariation(Reanimation* theReanim, DrawVariation theDrawVariation);  // 0x46EF00
	static Sexy::MemoryImage* MakeCachedZombieFrame(ZombieType theZombieType);  // 0x46F8A0
	void ReanimatorCacheInitialize();  // 0x46FDC0
	void ReanimatorCacheDispose();  // 0x46FED0
	void DrawCachedPlant(Sexy::Graphics* g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation);  // 0x46FFB0
	void DrawCachedMower(Sexy::Graphics* g, float thePosX, float thePosY, LawnMowerType theMowerType);  // 0x470110
	void DrawCachedZombie(Sexy::Graphics* g, float thePosX, float thePosY, ZombieType theZombieType);  // 0x470170
};