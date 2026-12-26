#include "Resources.h"
#include <stdexcept>

namespace Sexy
{
	Image*& IMAGE_PROJECTILEPEA = *(Image**)0x6A76A8;
	Image*& IMAGE_PROJECTILESNOWPEA = *(Image**)0x6A7408;
	Image*& IMAGE_PROJECTILECACTUS = *(Image**)0x6A76C8;
	Image*& IMAGE_REANIM_CORNPULT_BUTTER_SPLAT = *(Image**)0x6A78C8;
	Font*& FONT_BRIANNETOD16 = *(Font**)0x6A7224;
	Image*& IMAGE_CHALLENGE_WINDOW = *(Image**)0x6A72C8;
	Image*& IMAGE_CHALLENGE_WINDOW_HIGHLIGHT = *(Image**)0x6A75AC;
	Image*& IMAGE_CHALLENGE_THUMBNAILS = *(Image**)0x6A7614;
	Font*& FONT_BRIANNETOD12 = *(Font**)0x6A77F8;
	Image*& IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL = *(Image**)0x6A72F8;
	Image*& IMAGE_REANIM_ZOMBIE_CONE1 = *(Image**)0x6A7504;
	Image*& IMAGE_BLANK = *(Image**)0x6A77BC;
	Image*& IMAGE_REANIM_ZOMBIE_CONE2 = *(Image**)0x6A73E4;
	Image*& IMAGE_REANIM_ZOMBIE_CONE3 = *(Image**)0x6A77D4;
	Image*& IMAGE_REANIM_ZOMBIE_BUCKET1 = *(Image**)0x6A73B8;
	Image*& IMAGE_REANIM_ZOMBIE_BUCKET2 = *(Image**)0x6A7AF8;
	Image*& IMAGE_REANIM_ZOMBIE_BUCKET3 = *(Image**)0x6A7330;
	Font*& FONT_DWARVENTODCRAFT12 = *(Font**)0x6A7630;

	extern int& SOUND_BUTTONCLICK = *(int*)0x6A7594;
	int& SOUND_TAP = *(int*)0x6A7980;
	int& SOUND_GRAVEBUTTON = *(int*)0x6A76A0;
	int& SOUND_BLOVER = *(int*)0x6A7970;
	int& SOUND_DIAMOND = *(int*)0x6A7708;
	Image*& IMAGE_ALMANAC_CLOSEBUTTON = *(Image**)0x6A7660;
	Image*& IMAGE_ALMANAC_CLOSEBUTTONHIGHLIGHT = *(Image**)0x6A75A4;
	Image*& IMAGE_ALMANAC_INDEXBUTTON = *(Image**)0x6A73FC;
	Image*& IMAGE_ALMANAC_INDEXBUTTONHIGHLIGHT = *(Image**)0x6A73F4;
	Image*& IMAGE_CHALLENGE_BACKGROUND = *(Image**)0x6A780C;
	Image*& IMAGE_ZEN_NEXTGARDEN = *(Image**)0x6A75B4;                                   //0x6A75B4

	bool ExtractDelayLoad_ChallengeScreenResources(ResourceManager* theManager)
	{
		uintptr_t func = 0x475BD0;
		bool result;
		_asm
		{
			mov ecx, theManager;
			call func;
			mov result, al;
		}
		return result;
	}
}

namespace Sexy
{
	// GetIdByVariable (0x47FBC0) walks 626 addresses of live resource variables.
	static_assert(RESOURCE_ID_MAX == 0x272);
	static void* const* const gResources = (void* const*)0x69E6B0;

	static bool IsImageId(ResourceId theId)
	{
		return (theId >= IMAGE_BLANK_ID && theId <= IMAGE_REANIM_SODROLLCAP_ID) ||
			(theId >= IMAGE_EDITBOX_ID && theId <= IMAGE_REANIM_ZOMBIE_MUSTACHE3_ID) ||
			(theId >= IMAGE_BACKGROUND1_ID && theId <= IMAGE_ZOMBIE_NOTE_HELP_ID) ||
			(theId >= IMAGE_REANIM_SUNFLOWER_HEAD_SING1_ID && theId <= IMAGE_CREDITS_PLAYBUTTON_ID);
	}

	static bool IsFontId(ResourceId theId)
	{
		return theId == FONT_BRIANNETOD16_ID ||
			(theId >= FONT_IMAGE_HOUSEOFTERROR28_ID && theId <= FONT_BRIANNETOD12_ID) ||
			(theId >= FONT_BRIANNETOD32_ID && theId <= FONT_BRIANNETOD32BLACK_ID);
	}

	static bool IsSoundId(ResourceId theId)
	{
		return (theId >= SOUND_BUTTONCLICK_ID && theId <= SOUND_LOADINGBAR_ZOMBIE_ID) ||
			(theId >= SOUND_AWOOGA_ID && theId <= SOUND_CRAZYDAVESCREAM2_ID);
	}

	static Image** FindImageVariable(ResourceId theId)
	{
		if (IsImageId(theId)) return (Image**)gResources[theId];
		return theId > RESOURCE_ID_MAX ? (Image**)ResolveModResource(theId, ResType_Image) : nullptr;
	}

	Image*& GetImageRefById(ResourceId theId)
	{
		auto aVariable = FindImageVariable(theId);
		if (!aVariable) throw std::out_of_range("GetImageRefById");
		return *aVariable;
	}

	static Font** FindFontVariable(ResourceId theId)
	{
		if (IsFontId(theId)) return (Font**)gResources[theId];
		return theId > RESOURCE_ID_MAX ? (Font**)ResolveModResource(theId, ResType_Font) : nullptr;
	}

	Font*& GetFontRefById(ResourceId theId)
	{
		auto aVariable = FindFontVariable(theId);
		if (!aVariable) throw std::out_of_range("GetFontRefById");
		return *aVariable;
	}

	static int* FindSoundVariable(ResourceId theId)
	{
		if (IsSoundId(theId)) return (int*)gResources[theId];
		return theId > RESOURCE_ID_MAX ? (int*)ResolveModResource(theId, ResType_Sound) : nullptr;
	}

	int& GetSoundRefById(ResourceId theId)
	{
		auto aVariable = FindSoundVariable(theId);
		if (!aVariable) throw std::out_of_range("GetSoundRefById");
		return *aVariable;
	}

	Image* GetImageById(ResourceId theId)
	{
		auto aVariable = FindImageVariable(theId);
		return aVariable ? *aVariable : nullptr;
	}

	Font* GetFontById(ResourceId theId)
	{
		auto aVariable = FindFontVariable(theId);
		return aVariable ? *aVariable : nullptr;
	}

	int GetSoundById(ResourceId theId)
	{
		auto aVariable = FindSoundVariable(theId);
		return aVariable ? *aVariable : -1;
	}

	ResourceId GetIdByImage(Image* theImage)
	{
		return theImage != nullptr ? GetIdByVariable(theImage) : RESOURCE_ID_MAX;
	}

	ResourceId GetIdByFont(Font* theFont)
	{
		return theFont != nullptr ? GetIdByVariable(theFont) : RESOURCE_ID_MAX;
	}

	ResourceId GetIdBySound(int theSound)
	{
		return theSound >= 0 ? GetIdByVariable((void*)theSound) : RESOURCE_ID_MAX;
	}
}
