#pragma once
#include "Font.h"
#include "Image.h"
#include "ResourceManager.h"
extern Sexy::Image* IMAGE_REANIM_CORNPULT_BUTTER_SPLAT;
extern Sexy::Image* WALLNUT_TOUGUAN_CRACKED1;
extern Sexy::Image* WALLNUT_TOUGUAN_CRACKED2;
extern Sexy::Image* WALLNUT_YIFU_CRACKED1;
extern Sexy::Image* WALLNUT_YIFU_CRACKED2;
extern Sexy::Image* IMAGE_PROJECTILE_CHERRYBOMB;
extern Sexy::Image* IMAGE_PROJECTILE_HEADPHONE;
extern Sexy::Font* FONT_BRIANNETOD16;
extern Sexy::Image* IMAGE_PROJECTILE_PUFF;
extern Sexy::Image* IMAGE_COIN_SILVER_DOLLAR;
extern Sexy::Image* IMAGE_COIN_GOLD_DOLLAR;
extern Sexy::Image* IMAGE_DIAMOND;
extern Sexy::Image* IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL;
extern Sexy::Image* IMAGE_PEA_SPLATS1;
extern Sexy::Image* IMAGE_STAR_PARTICLES1;
extern Sexy::Image* IMAGE_STAR_SPLATS1;
extern Sexy::Image* IMAGE_PEA_PARTICLES1;
extern Sexy::Image* IMAGE_REANIM_ZOMBIE_CONE1;
extern Sexy::Image* IMAGE_BLANK;
extern Sexy::Image* IMAGE_REANIM_ZOMBIE_CONE2;
extern Sexy::Image* IMAGE_REANIM_ZOMBIE_CONE3;
extern Sexy::Image* IMAGE_REANIM_ZOMBIE_BUCKET1;
extern Sexy::Image* IMAGE_REANIM_ZOMBIE_BUCKET2;
extern Sexy::Image* IMAGE_REANIM_ZOMBIE_BUCKET3;

extern int gId_WALLNUT_TOUGUAN_CRACKED1;
extern int gId_WALLNUT_TOUGUAN_CRACKED2;
extern int gId_WALLNUT_YIFU_CRACKED1;
extern int gId_WALLNUT_YIFU_CRACKED2;
extern int gId_IMAGE_PROJECTILE_CHERRYBOMB;
extern int gId_IMAGE_PROJECTILE_HEADPHONE;
extern int gId_IMAGE_PROJECTILE_PUFF;
extern int gId_IMAGE_COIN_SILVER_DOLLAR;
extern int gId_IMAGE_COIN_GOLD_DOLLAR;
extern int gId_IMAGE_DIAMOND;
extern int gId_IMAGE_PEA_SPLATS1;
extern int gId_IMAGE_STAR_PARTICLES1;
extern int gId_IMAGE_STAR_SPLATS1;
extern int gId_IMAGE_PEA_PARTICLES1;

namespace Sexy
{
	extern int SOUND_GRAVEBUTTON;
	extern int SOUND_BLOVER;
	extern int& SOUND_DIAMOND;
	bool ExtractDelayLoad_ChallengeScreenResources(ResourceManager* theManager);
}
