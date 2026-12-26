#include "Board.h"
#include "Cutscene.h"
#include "Challenge.h"
#include "LawnApp.h"
#include "Resources.h"
#include "CursorObject.h"
#include "PlayerInfo.h"
#include "GameButton.h"
#include "ReanimationLawn.h"

using namespace Sexy;

static constexpr int		BEGHOULED_WINNING_SCORE		= 75;
static constexpr int		SLOT_MACHINE_WINNING_SCORE	= 2000;
static constexpr int		ZOMBIQUARIUM_WINNING_SCORE	= 1000;
static constexpr int		I_ZOMBIE_WINNING_SCORE		= 5;
static constexpr int		MAX_PORTALS					= 4;
static constexpr int		MAX_SQUIRRELS				= 7;
static constexpr int		MAX_SCARY_POTS				= 54;
static constexpr int		STORM_FLASH_TIME			= 150;

int gZombieWaves[NUM_LEVELS] = {  //0x6A34E8
	4,  6,  8,  10, 8,  10, 20, 10, 20, 20,
	10, 20, 10, 20, 10, 10, 20, 10, 20, 20,
	10, 20, 20, 30, 20, 20, 30, 20, 30, 30,
	10, 20, 10, 20, 20, 10, 20, 10, 20, 20,
	10, 20, 20, 30, 20, 20, 30, 20, 30, 30,
};

#ifdef MODLOADOR_EXPORTS
ZombieAllowedLevels gZombieAllowedLevels[NUM_ZOMBIE_TYPES] = {  //0x6A35B0
	{ ZOMBIE_NORMAL,
		{
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		}
	},
	{ ZOMBIE_FLAG, 
		{
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		}
	},
	{ ZOMBIE_TRAFFIC_CONE,
		{
			0, 0, 1, 1, 1, 1, 1, 1, 1, 1,
			0, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
			1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		}
	},
	{ ZOMBIE_POLEVAULTER,
		{
			0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
			0, 0, 0, 1, 1, 0, 0, 0, 0, 0,
			0, 0, 0, 1, 0, 0, 0, 0, 1, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_PAIL,
		{
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 1, 0, 0, 1, 0, 0, 0, 0, 0,
			0, 1, 0, 1, 0, 0, 1, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 1, 0, 1, 1,
			0, 1, 0, 0, 1, 0, 0, 0, 1, 1,
		}
	},
	{ ZOMBIE_NEWSPAPER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			1, 1, 0, 0, 1, 0, 0, 0, 0, 0,
			0, 1, 0, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_DOOR,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 0, 0, 1, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_FOOTBALL,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 0, 1,
			0, 1, 0, 0, 1, 0, 0, 0, 0, 0,
			0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_DANCER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_BACKUP_DANCER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0
		}
	},
	{ ZOMBIE_DUCKY_TUBE, { 0 } },
	{ ZOMBIE_SNORKEL,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 1, 0, 1, 0, 0, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_ZAMBONI,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_BOBSLED,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_DOLPHIN_RIDER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_JACK_IN_THE_BOX,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			1, 1, 0, 0, 0, 0, 1, 0, 0, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
		}
	},
	{ ZOMBIE_BALLOON,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 0, 0, 0, 0, 1, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_DIGGER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 0, 1,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_POGO,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
			0, 0, 0, 1, 0, 0, 0, 0, 0, 0,
		}
	},
	{ ZOMBIE_YETI, {0} },
	{ ZOMBIE_BUNGEE,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			1, 1, 0, 0, 0, 0, 1, 0, 1, 1,
		}
	},
	{ ZOMBIE_LADDER,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 1, 1, 1, 0, 1, 0, 1, 1,
		}
	},
	{ ZOMBIE_CATAPULT,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 1, 1, 0, 1, 1,
		}
	},
	{ ZOMBIE_GARGANTUAR,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		}
	},
	{ ZOMBIE_IMP,
		{
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
		}
	},
	{ ZOMBIE_BOSS, {0} },
	{ ZOMBIE_PEA_HEAD, {0} },
	{ ZOMBIE_WALLNUT_HEAD, {0} },
	{ ZOMBIE_JALAPENO_HEAD, {0} },
	{ ZOMBIE_GATLING_HEAD, {0} },
	{ ZOMBIE_SQUASH_HEAD, {0} },
	{ ZOMBIE_TALLNUT_HEAD, {0} },
	{ ZOMBIE_REDEYE_GARGANTUAR, {0} },
};
#else
// Resolve the live level table shared with the game. The Mod DLL stores only the view.
decltype(gZombieAllowedLevels) gZombieAllowedLevels{};
#endif

SeedType gArtChallengeWallnut[MAX_GRID_SIZE_Y][ART_CHALLEGE_SIZE_X] = {  //0x6A3260
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};

SeedType gArtChallengeSunFlower[MAX_GRID_SIZE_Y][ART_CHALLEGE_SIZE_X] = {  //0x6A3338
	{SEED_NONE,     SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_STARFRUIT, SEED_WALLNUT,   SEED_WALLNUT,   SEED_WALLNUT,   SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_UMBRELLA,  SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_UMBRELLA,  SEED_UMBRELLA,  SEED_UMBRELLA,  SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};

SeedType gArtChallengeStarFruit[MAX_GRID_SIZE_Y][ART_CHALLEGE_SIZE_X] = {  //0x6A3410
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_STARFRUIT, SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE,      SEED_STARFRUIT, SEED_NONE,      SEED_NONE},
	{SEED_NONE,     SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE,      SEED_NONE}
};

void Challenge::IZombieSetupPlant(Plant* thePlant)
{
	uintptr_t func = 0x42A530;

	_asm
	{
		push thePlant;
		mov eax, this;
		call func;
	}
}

void Challenge::InitLevel()
{
	uintptr_t func = 0x41F380;
	_asm
	{
		mov edi, this
		call func
	}
}

void Challenge::StartLevel()
{
	uintptr_t func = 0x41F6E0;
	_asm
	{
		push this
		call func
	}
}

bool Challenge::BeghouledTwistSquareFromMouse(int theX, int theY, int& theGridX, int& theGridY)
{
	uintptr_t func = 0x420220;
	bool result;
	_asm
	{
		mov ebx, theGridX
		mov eax, theY
		mov ecx, theX
		push theGridY
		push this
		call func
		mov result, al
	}
	return result;
}

void Challenge::BeghouledTwistMouseDown(int x, int y)
{
	uintptr_t func = 0x420280;
	_asm
	{
		push y
		push x
		push this
		call func
	}
}

void Challenge::BeghouledStartFalling(ChallengeState theState)
{
	uintptr_t func = 0x420670;
	_asm
	{
		mov eax, theState
		mov ecx, this
		call func
	}
}

void Challenge::BeghouledDragUpdate(int x, int y)
{
	uintptr_t func = 0x420760;
	_asm
	{
		mov edx, y
		mov eax, x
		push this
		call func
	}
}

void Challenge::BeghouledRemoveHorizontalMatch(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x420A50;
	_asm
	{
		mov eax, theBoardState
		mov ecx, theGridX
		push theGridY
		push this
		call func
	}
}

void Challenge::BeghouledRemoveVerticalMatch(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x420B60;
	_asm
	{
		mov eax, theGridY
		mov esi, theGridX
		push theBoardState
		push this
		call func
	}
}

void Challenge::BeghouledFallIntoSquare(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x420C60;
	_asm
	{
		push theBoardState
		push theGridY
		push theGridX
		push this
		call func
	}
}

void Challenge::BeghouledMakePlantsFall(BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x420D50;
	_asm
	{
		push theBoardState
		push this
		call func
	}
}

void Challenge::BeghouledUpdateCraters()
{
	uintptr_t func = 0x420DB0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Challenge::BeghouledRemoveMatches(BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x421430;
	_asm
	{
		mov eax, theBoardState
		push this
		call func
	}
}

void Challenge::BeghouledCreatePlants(BeghouledBoardState* theOldBoardState, BeghouledBoardState* theNewBoardState)
{
	uintptr_t func = 0x421750;
	_asm
	{
		mov eax, theNewBoardState
		mov ecx, theOldBoardState
		push this
		call func
	}
}

void Challenge::BeghouledPopulateBoard()
{
	uintptr_t func = 0x421810;
	_asm
	{
		mov edi, this
		call func
	}
}

bool Challenge::BeghouledCheckForPossibleMoves(BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x421890;
	bool result;
	_asm
	{
		push theBoardState
		push this
		call func
		mov result, al
	}
	return result;
}

bool Challenge::MouseMove(int x, int y)
{
	uintptr_t func = 0x421920;
	bool result;
	_asm
	{
		mov edx, y
		mov eax, x
		mov esi, this
		call func
		mov result, al
	}
	return result;
}

bool Challenge::UpdateToolTip(int theX, int theY)
{
	uintptr_t func = 0x4219B0;
	bool result;
	_asm
	{
		mov ecx, theY
		mov edx, theX
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

void Challenge::MouseDownWhackAZombie(int theX, int theY)
{
	uintptr_t func = 0x421B10;
	_asm
	{
		push theY
		push theX
		push this
		call func
	}
}

void Challenge::AdvanceCrazyDaveDialog()
{
	uintptr_t func = 0x421E10;
	_asm
	{
		mov eax, this
		call func
	}
}

bool Challenge::MouseDown(int x, int y, int theClickCount, HitResult* theHitResult)
{
	uintptr_t func = 0x421F10;
	bool result;
	_asm
	{
		mov eax, theHitResult
		push theClickCount
		push y
		push x
		push this
		call func
		mov result, al
	}
	return result;
}

void Challenge::ClearCursor()
{
	uintptr_t func = 0x422290;
	_asm
	{
		mov edx, this
		call func
	}
}

bool Challenge::UpdateBeghouledPlant(Plant* thePlant)
{
	uintptr_t func = 0x4222F0;
	bool result;
	_asm
	{
		push thePlant
		push this
		call func
		mov result, al
	}
	return result;
}

void Challenge::BeghouledFlashPlant(int theFlashX, int theFlashY, int theFromX, int theFromY, int theToX, int theToY)
{
	uintptr_t func = 0x422480;
	_asm
	{
		mov edx, theToY
		mov ecx, theToX
		mov eax, theFromX
		push theFromY
		push theFlashY
		push theFlashX
		push this
		call func
	}
}

bool Challenge::BeghouledTwistFlashMatch(BeghouledBoardState* theBoardState, int theGridX, int theGridY)
{
	uintptr_t func = 0x422510;
	bool result;
	_asm
	{
		mov eax, theGridY
		mov ecx, theBoardState
		push theGridX
		push this
		call func
		mov result, al
	}
	return result;
}

bool Challenge::BeghouledFlashFromBoardState(BeghouledBoardState* theBoardState, int theFromX, int theFromY, int theToX, int theToY)
{
	uintptr_t func = 0x422770;
	bool result;
	_asm
	{
		mov ebx, theFromX
		mov eax, theBoardState
		push theToY
		push theToX
		push theFromY
		push this
		call func
		mov result, al
	}
	return result;
}

void Challenge::BeghouledCancelMatchFlashing()
{
	uintptr_t func = 0x4228E0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Challenge::BeghouledFlashAMatch()
{
	uintptr_t func = 0x422930;
	_asm
	{
		push this
		call func
	}
}

void Challenge::UpdateBeghouled()
{
	uintptr_t func = 0x4229F0;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Challenge::UpdateConveyorBelt()
{
	uintptr_t func = 0x422CD0;
	_asm
	{
		push this
		call func
	}
}

void Challenge::UpdateRainingSeeds()
{
	uintptr_t func = 0x4234A0;
	_asm
	{
		push this
		call func
	}
}

void Challenge::UpdateStormyNight()
{
	uintptr_t func = 0x423670;
	_asm
	{
		mov edi, this
		call func
	}
}

void Challenge::UpdateSlotMachine()
{
	uintptr_t func = 0x423800;
	_asm
	{
		push this
		call func
	}
}

void Challenge::BeghouledCheckStuckState()
{
	uintptr_t func = 0x4244C0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Challenge::Update()
{
	uintptr_t func = 0x4246B0;
	_asm
	{
		mov eax, this
		call func
	}
}

SeedType Challenge::GetArtChallengeSeed(int theGridX, int theGridY)
{
	uintptr_t func = 0x4249F0;
	SeedType result;
	_asm
	{
		mov eax, theGridY
		mov edx, theGridX
		mov ecx, this
		call func
		mov result, eax
	}
	return result;
}

void Challenge::SpawnLevelAward(int theGridX, int theGridY)
{
	uintptr_t func = 0x424A40;
	_asm
	{
		mov eax, theGridY
		mov ecx, theGridX
		push this
		call func
	}
}

void Challenge::CheckForCompleteArtChallenge(int theGridX, int theGridY)
{
	uintptr_t func = 0x424C90;
	_asm
	{
		push theGridY
		push theGridX
		push this
		call func
	}
}

void Challenge::DrawArtChallenge(Sexy::Graphics* g)
{
	uintptr_t func = 0x424DE0;
	_asm
	{
		push g
		push this
		call func
	}
}

void Challenge::DrawBeghouled(Sexy::Graphics* g)
{
	uintptr_t func = 0x424FB0;
	_asm
	{
		push g
		push this
		call func
	}
}

void Challenge::DrawSlotMachine(Sexy::Graphics* g)
{
	uintptr_t func = 0x4251E0;
	_asm
	{
		mov ecx, g
		mov edx, this
		call func
	}
}

void Challenge::DrawBackdrop(Sexy::Graphics* g)
{
	uintptr_t func = 0x425300;
	_asm
	{
		mov edi, g
		mov eax, this
		call func
	}
}

void Challenge::PlantAdded(Plant* thePlant)
{
	uintptr_t func = 0x425460;
	_asm
	{
		mov edi, thePlant
		mov ebx, this
		call func
	}
}

PlantingReason Challenge::CanPlantAt(int theGridX, int theGridY, SeedType theSeedType)
{
	uintptr_t func = 0x425550;
	PlantingReason result;
	_asm
	{
		mov edi, theGridY
		mov ebx, theGridX
		mov ecx, this
		push theSeedType
		call func
		mov result, eax
	}
	return result;
}

void Challenge::InitZombieWavesSurvival()
{
	uintptr_t func = 0x425690;
	_asm
	{
		push this
		call func
	}
}

void Challenge::InitZombieWaves()
{
	uintptr_t func = 0x425840;
	_asm
	{
		mov esi, this
		call func
	}
}

void Challenge::WhackAZombiePlaceGraves(int theGraveCount)
{
	uintptr_t func = 0x425DA0;
	_asm
	{
		push theGraveCount
		push this
		call func
	}
}

void Challenge::WhackAZombieSpawning()
{
	uintptr_t func = 0x425FF0;
	_asm
	{
		push this
		call func
	}
}

bool Challenge::UpdateZombieSpawning()
{
	uintptr_t func = 0x426580;
	bool result;
	_asm
	{
		mov esi, this
		call func
		mov result, al
	}
	return result;
}

void Challenge::GraveDangerSpawnGraveAt(int theGridX, int theGridY)
{
	uintptr_t func = 0x426620;
	_asm
	{
		mov edi, theGridY
		mov ebx, theGridX
		push this
		call func
	}
}

void Challenge::GraveDangerSpawnRandomGrave()
{
	uintptr_t func = 0x4266C0;
	_asm
	{
		push this
		call func
	}
}

void Challenge::SpawnZombieWave()
{
	uintptr_t func = 0x426850;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Challenge::DrawStormFlash(Sexy::Graphics* g, int theTime, int theMaxAmount)
{
	uintptr_t func = 0x426A20;
	_asm
	{
		mov edi, theMaxAmount
		mov ebx, theTime
		mov esi, g
		mov eax, this
		call func
	}
}

void Challenge::DrawWeather(Sexy::Graphics* g)
{
	uintptr_t func = 0x426B20;
	_asm
	{
		mov edi, g
		mov esi, this
		call func
	}
}

void Challenge::DrawRain(Sexy::Graphics* g)
{
	uintptr_t func = 0x426B90;
	_asm
	{
		push g
		push this
		call func
	}
}

void Challenge::DrawStormNight(Sexy::Graphics* g)
{
	uintptr_t func = 0x426E90;
	_asm
	{
		mov eax, g
		push this
		call func
	}
}

void Challenge::PlayBossEnter()
{
	uintptr_t func = 0x426F60;
	_asm
	{
		mov eax, this
		call func
	}
}

void Challenge::PortalStart()
{
	uintptr_t func = 0x426FC0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Challenge::UpdatePortal(GridItem* thePortal)
{
	uintptr_t func = 0x4270A0;
	_asm
	{
		push thePortal
		push this
		call func
	}
}

GridItem* Challenge::GetOtherPortal(GridItem* thePortal)
{
	uintptr_t func = 0x4273C0;
	GridItem* result;
	_asm
	{
		mov edi, thePortal
		mov ebx, this
		call func
		mov result, eax
	}
	return result;
}

GridItem* Challenge::GetPortalAt(int theGridX, int theGridY)
{
	uintptr_t func = 0x427410;
	GridItem* result;
	_asm
	{
		mov edi, theGridY
		mov ebx, theGridX
		push this
		call func
		mov result, eax
	}
	return result;
}

void Challenge::MoveAPortal()
{
	uintptr_t func = 0x427470;
	_asm
	{
		push this
		call func
	}
}

void Challenge::UpdatePortalCombat()
{
	uintptr_t func = 0x4275E0;
	_asm
	{
		mov ecx, this
		call func
	}
}

GridItem* Challenge::GetPortalToLeft(int theGridX, int theGridY)
{
	uintptr_t func = 0x427870;
	GridItem* result;
	_asm
	{
		mov ebx, theGridX
		push theGridY
		push this
		call func
		mov result, eax
	}
	return result;
}

int Challenge::GetPortalDistanceToMower(int theGridY)
{
	uintptr_t func = 0x4278E0;
	int result;
	_asm
	{
		mov eax, theGridY
		push this
		call func
		mov result, eax
	}
	return result;
}

GridItem* Challenge::GetPortalToRight(int theGridX, int theGridY)
{
	uintptr_t func = 0x427970;
	GridItem* result;
	_asm
	{
		mov ebx, theGridX
		push theGridY
		push this
		call func
		mov result, eax
	}
	return result;
}

bool Challenge::CanTargetZombieWithPortals(Plant* thePlant, Zombie* theZombie)
{
	uintptr_t func = 0x4279E0;
	bool result;
	_asm
	{
		mov eax, thePlant
		push theZombie
		push this
		call func
		mov result, al
	}
	return result;
}

void Challenge::BeghouledPacketClicked(SeedPacket* theSeedPacket)
{
	uintptr_t func = 0x427A60;
	_asm
	{
		mov eax, theSeedPacket
		push this
		call func
	}
}

bool Challenge::BeghouledCanClearCrater()
{
	uintptr_t func = 0x427D00;
	bool result;
	_asm
	{
		mov ecx, this
		call func
		mov result, al
	}
	return result;
}

Zombie* Challenge::ZombiquariumSpawnSnorkle()
{
	uintptr_t func = 0x427D30;
	Zombie* result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

void Challenge::ZombiquariumPacketClicked(SeedPacket* theSeedPacket)
{
	uintptr_t func = 0x427DD0;
	_asm
	{
		mov eax, theSeedPacket
		push this
		call func
	}
}

void Challenge::ZombiquariumDropBrain(int x, int y)
{
	uintptr_t func = 0x427F60;
	_asm
	{
		mov edi, this
		push y
		push x
		call func
	}
}

void Challenge::ZombiquariumMouseDown(int x, int y)
{
	uintptr_t func = 0x428010;
	_asm
	{
		push y
		push x
		push this
		call func
	}
}

void Challenge::ZombiquariumUpdate()
{
	uintptr_t func = 0x4280A0;
	_asm
	{
		push this
		call func
	}
}

void Challenge::ShovelAddWallnuts()
{
	uintptr_t func = 0x428510;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Challenge::ScaryPotterPlacePot(ScaryPotType theScaryPotType, ZombieType theZombieType, SeedType theSeedType, int theCount, TodWeightedGridArray* theGridArray, int theGridArrayCount)
{
	uintptr_t func = 0x428540;
	_asm
	{
		mov ebx, theGridArrayCount
		mov eax, theCount
		push theGridArray
		push theSeedType
		push theZombieType
		push theScaryPotType
		push this
		call func
	}
}

void Challenge::ScaryPotterPopulate()
{
	uintptr_t func = 0x4286F0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Challenge::ScaryPotterStart()
{
	uintptr_t func = 0x429500;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Challenge::ScaryPotterUpdate()
{
	uintptr_t func = 0x4296F0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Challenge::ScaryPotterMalletPot(GridItem* theScaryPot)
{
	uintptr_t func = 0x429760;
	_asm
	{
		mov eax, theScaryPot
		push this
		call func
	}
}

int Challenge::ScaryPotterCountPots()
{
	uintptr_t func = 0x4298E0;
	int result;
	_asm
	{
		mov ebx, this
		call func
		mov result, eax
	}
	return result;
}

bool Challenge::PuzzleIsAwardStage()
{
	uintptr_t func = 0x429930;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

void Challenge::PuzzlePhaseComplete(int theGridX, int theGridY)
{
	uintptr_t func = 0x429980;
	_asm
	{
		mov eax, theGridX
		mov ecx, this
		push theGridY
		call func
	}
}

void Challenge::ScaryPotterOpenPot(GridItem* theScaryPot)
{
	uintptr_t func = 0x429AC0;
	_asm
	{
		push theScaryPot
		push this
		call func
	}
}

void Challenge::ScaryPotterJackExplode(int thePosX, int thePosY)
{
	uintptr_t func = 0x429DB0;
	_asm
	{
		mov eax, thePosY
		mov ecx, thePosX
		push this
		call func
	}
}

void Challenge::PuzzleNextStageClear()
{
	uintptr_t func = 0x429E50;
	_asm
	{
		mov edi, this
		call func
	}
}

void Challenge::IZombiePlaceZombie(ZombieType theZombieType, int theGridX, int theGridY)
{
	uintptr_t func = 0x42A0F0;
	_asm
	{
		mov eax, theGridY
		mov ecx, this
		push theGridX
		push theZombieType
		call func
	}
}

void Challenge::IZombieMouseDownWithZombie(int theX, int theY, int theClickCount)
{
	uintptr_t func = 0x42A210;
	_asm
	{
		push theClickCount
		push theY
		push theX
		push this
		call func
	}
}

void Challenge::IZombiePlacePlantInSquare(SeedType theSeedType, int theGridX, int theGridY)
{
	uintptr_t func = 0x42A660;
	_asm
	{
		mov ebx, theGridY
		mov edi, this
		push theGridX
		push theSeedType
		call func
	}
}

void Challenge::IZombiePlacePlants(SeedType theSeedType, int theCount, int theGridY)
{
	uintptr_t func = 0x42A6C0;
	_asm
	{
		mov eax, theGridY
		push theCount
		push theSeedType
		push this
		call func
	}
}

void Challenge::IZombieInitLevel()
{
	uintptr_t func = 0x42A890;
	_asm
	{
		push this
		call func
	}
}

void Challenge::IZombieStart()
{
	uintptr_t func = 0x42B290;
	_asm
	{
		push this
		call func
	}
}

void Challenge::IZombieUpdate()
{
	uintptr_t func = 0x42B340;
	_asm
	{
		push this
		call func
	}
}

void Challenge::IZombieSetPlantFilterEffect(Plant* thePlant, FilterEffect theFilterEffect)
{
	uintptr_t func = 0x42B590;
	_asm
	{
		mov edi, thePlant
		mov eax, this
		push theFilterEffect
		call func
	}
}

void Challenge::IZombieDrawPlant(Sexy::Graphics* g, Plant* thePlant)
{
	uintptr_t func = 0x42B690;
	_asm
	{
		mov eax, thePlant
		mov esi, g
		push this
		call func
	}
}

GridItem* Challenge::IZombieGetBrainTarget(Zombie* theZombie)
{
	uintptr_t func = 0x42B810;
	GridItem* result;
	_asm
	{
		mov eax, theZombie
		push this
		call func
		mov result, eax
	}
	return result;
}

bool Challenge::IZombieEatBrain(Zombie* theZombie)
{
	uintptr_t func = 0x42B970;
	bool result;
	_asm
	{
		mov edi, theZombie
		push this
		call func
		mov result, al
	}
	return result;
}

void Challenge::IZombiePlantDropRemainingSun(Plant* thePlant)
{
	uintptr_t func = 0x42B9D0;
	_asm
	{
		mov esi, thePlant
		push this
		call func
	}
}

int Challenge::SquirrelCountUncaught()
{
	uintptr_t func = 0x42BAC0;
	int result;
	_asm
	{
		mov ebx, this
		call func
		mov result, eax
	}
	return result;
}

void Challenge::SquirrelStart()
{
	uintptr_t func = 0x42BB10;
	_asm
	{
		push this
		call func
	}
}

void Challenge::SquirrelChew(GridItem* theSquirrel)
{
	uintptr_t func = 0x42BCB0;
	_asm
	{
		push theSquirrel
		push this
		call func
	}
}

void Challenge::SquirrelFound(GridItem* theSquirrel)
{
	uintptr_t func = 0x42BE10;
	_asm
	{
		push theSquirrel
		push this
		call func
	}
}

void Challenge::SquirrelUpdateOne(GridItem* theSquirrel)
{
	uintptr_t func = 0x42C1B0;
	_asm
	{
		mov eax, theSquirrel
		push this
		call func
	}
}

void Challenge::SquirrelUpdate()
{
	uintptr_t func = 0x42C2C0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Challenge::UpdateRain()
{
	uintptr_t func = 0x42C340;
	_asm
	{
		mov edi, this
		call func
	}
}

void Challenge::LastStandUpdate()
{
	uintptr_t func = 0x42C5C0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Challenge::LastStandCompletedStage()
{
	uintptr_t func = 0x42C6F0;
	_asm
	{
		push this
		call func
	}
}

void Challenge::WhackAZombieUpdate()
{
	uintptr_t func = 0x42C9B0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Challenge::TreeOfWisdomDraw(Sexy::Graphics* g)
{
	uintptr_t func = 0x42CA30;
	_asm
	{
		mov ecx, this
		push g
		call func
	}
}

void Challenge::TreeOfWisdomInit()
{
	uintptr_t func = 0x42CEE0;
	_asm
	{
		push this
		call func
	}
}

void Challenge::TreeOfWisdomGrow()
{
	uintptr_t func = 0x42D1F0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Challenge::TreeOfWisdomFertilize()
{
	uintptr_t func = 0x42D360;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Challenge::TreeOfWisdomBabble()
{
	uintptr_t func = 0x42D480;
	_asm
	{
		mov esi, this
		call func
	}
}

void Challenge::TreeOfWisdomGiveWisdom()
{
	uintptr_t func = 0x42D530;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Challenge::TreeOfWisdomSayRepeat()
{
	uintptr_t func = 0x42D5C0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Challenge::TreeOfWisdomUpdate()
{
	uintptr_t func = 0x42D680;
	_asm
	{
		mov eax, this
		call func
	}
}

void Challenge::TreeOfWisdomLeave()
{
	uintptr_t func = 0x42D7E0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Challenge::TreeOfWisdomNextGarden()
{
	uintptr_t func = 0x42D830;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Challenge::TreeOfWisdomOpenStore()
{
	uintptr_t func = 0x42D8C0;
	_asm
	{
		push this
		call func
	}
}

void Challenge::TreeOfWisdomTool(int theMouseX, int theMouseY)
{
	uintptr_t func = 0x42D9A0;
	_asm
	{
		mov ecx, theMouseY
		mov edx, theMouseX
		mov eax, this
		call func
	}
}

bool Challenge::TreeOfWisdomCanFeed()
{
	uintptr_t func = 0x42DA90;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

bool Challenge::MouseUp()
{
	uintptr_t func = 0x4221E0;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

Challenge::Challenge()
{
	uintptr_t func = 0x41F1B0;
	_asm
	{
		mov edi, this;
		call func;
	}
}

void Challenge::LoadBeghouledBoardState(BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x41F320;
	_asm
	{
		push this;
		mov ebx, theBoardState;
		call func;
	}
}

bool Challenge::BeghouledTwistValidMove(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x420150;
	bool result;
	_asm
	{
		mov ecx, theBoardState;
		mov edx, theGridY;
		mov eax, theGridX;
		call func;
		mov result, al;
	}
	return result;
}

bool Challenge::BeghouledTwistMoveCausesMatch(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x420190;
	bool result;
	_asm
	{
		mov edi, theBoardState;
		mov ecx, theGridY;
		mov eax, theGridX;
		call func;
		mov result, al;
	}
	return result;
}

bool Challenge::BeghouledIsValidMove(int theFromColumn, int theFromRow, int theToColumn, int theToRow, BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x4206E0;
	bool result;
	_asm
	{
		push theToRow;
		push theFromRow;
		mov esi, theBoardState;
		mov ecx, theToColumn;
		mov eax, theFromColumn;
		mov edx, this;
		call func;
		mov result, al;
	}
	return result;
}

void Challenge::BeghouledClearCrater()
{
	uintptr_t func = 0x420E10;
	_asm
	{
		push this;
		call func;
	}
}

void Challenge::BeghouledScore(int theGridX, int theGridY, int theNumPlants, bool theIsHorizontal)
{
	uintptr_t func = 0x420EF0;
	_asm
	{
		movzx eax, theIsHorizontal;
		push eax;
		push theNumPlants;
		push theGridY;
		push theGridX;
		push this;
		call func;
	}
}

int Challenge::BeghouledHorizontalMatchLength(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x4214C0;
	int result;
	_asm
	{
		mov edi, theBoardState;
		mov edx, theGridY;
		mov ecx, theGridX;
		call func;
		mov result, eax;
	}
	return result;
}

int Challenge::BeghouledVerticalMatchLength(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x421520;
	int result;
	_asm
	{
		mov ecx, theBoardState;
		mov edx, theGridY;
		mov eax, theGridX;
		call func;
		mov result, eax;
	}
	return result;
}

bool Challenge::BeghouledBoardHasMatch(BeghouledBoardState* theBoardState)
{
	uintptr_t func = 0x421590;
	bool result;
	_asm
	{
		mov eax, theBoardState;
		call func;
		mov result, al;
	}
	return result;
}

SeedType Challenge::BeghouledPickSeed(int theGridX, int theGridY, BeghouledBoardState* theBoardState, bool theAllowMatches)
{
	uintptr_t func = 0x4215E0;
	SeedType result;
	_asm
	{
		movzx eax, theAllowMatches;
		push eax;
		push theBoardState;
		push theGridY;
		push this;
		mov eax, theGridX;
		call func;
		mov result, eax;
	}
	return result;
}

void Challenge::BeghouledFillHoles(BeghouledBoardState* theBoardState, bool theAllowMatches)
{
	uintptr_t func = 0x4216E0;
	_asm
	{
		movzx eax, theAllowMatches;
		push eax;
		push theBoardState;
		push this;
		call func;
	}
}

Sexy::Rect Challenge::SlotMachineGetHandleRect()
{
	uintptr_t func = 0x4221B0;
	Sexy::Rect result;
	Sexy::Rect* pResult = &result;
	_asm
	{
		mov eax, pResult;
		mov ecx, this;
		call func;
	}
	return result;
}

void Challenge::ZombieAtePlant(Plant* thePlant)
{
	uintptr_t func = 0x424590;
	_asm
	{
		push this;
		mov ecx, thePlant;
		call func;
	}
}

float Challenge::PortalCombatRowSpawnWeight(int theGridY)
{
	uintptr_t func = 0x427800;
	float result;
	_asm
	{
		mov edi, theGridY;
		mov ebx, this;
		call func;
		fstp result;
	}
	return result;
}

void Challenge::BeghouledShuffle()
{
	uintptr_t func = 0x427C70;
	_asm
	{
		mov edi, this;
		call func;
	}
}

void Challenge::ScaryPotterChangePotType(int theCount)
{
	uintptr_t func = 0x428620;
	_asm
	{
		push this;
		mov eax, theCount;
		call func;
	}
}

bool Challenge::ScaryPotterIsCompleted()
{
	uintptr_t func = 0x4296A0;
	bool result;
	_asm
	{
		mov edi, this;
		call func;
		mov result, al;
	}
	return result;
}

ZombieType Challenge::IZombieSeedTypeToZombieType(SeedType theSeedType)
{
	uintptr_t func = 0x42A040;
	ZombieType result;
	_asm
	{
		mov eax, theSeedType;
		call func;
		mov result, eax;
	}
	return result;
}

bool Challenge::IsZombieSeedType(SeedType theSeedType)
{
	uintptr_t func = 0x42B530;
	bool result;
	_asm
	{
		mov eax, theSeedType;
		call func;
		mov result, al;
	}
	return result;
}

void Challenge::IZombieScoreBrain(GridItem* theBrain)
{
	uintptr_t func = 0x42B8B0;
	_asm
	{
		mov ebx, theBrain;
		mov esi, this;
		call func;
	}
}

void Challenge::IZombieSquishBrain(GridItem* theBrain)
{
	uintptr_t func = 0x42BA30;
	_asm
	{
		push this;
		mov eax, theBrain;
		call func;
	}
}

bool Challenge::TreeOfWisdomHitTest(int theX, int theY, HitResult* theHitResult)
{
	uintptr_t func = 0x42D9E0;
	bool result;
	_asm
	{
		push theY;
		mov ebx, theHitResult;
		mov edi, theX;
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

SeedType Challenge::BeghouledGetPlantAt(int theGridX, int theGridY, BeghouledBoardState* theBoardState)
{
	if (!theBoardState || (unsigned int)theGridX >= MAX_GRID_SIZE_X || (unsigned int)theGridY >= MAX_GRID_SIZE_Y)
		return SeedType::SEED_NONE;
	return theBoardState->mSeedType[theGridX][theGridY];
}

void Challenge::BeghouledDragStart(int x, int y)
{
	if (mBoard->HasLevelAwardDropped())
		return;
	mBeghouledMouseCapture = true;
	mBeghouledMouseDownX = x;
	mBeghouledMouseDownY = y;
}

void Challenge::BeghouledDragCancel()
{
	mBeghouledMouseCapture = false;
}

void Challenge::BeghouledMakeStartBoard()
{
	BeghouledBoardState anEmptyBoard;
	BeghouledBoardState aBoard;
	LoadBeghouledBoardState(&anEmptyBoard);
	aBoard = anEmptyBoard;
	BeghouledFillHoles(&aBoard, false);
	if (!BeghouledBoardHasMatch(&aBoard))
		BeghouledCreatePlants(&anEmptyBoard, &aBoard);
}

void Challenge::BeghouledClearCrater(int theCount)
{
	if (theCount <= 0)
		return;
	if (theCount == 1)
	{
		BeghouledClearCrater();
		return;
	}

	mBoard->ClearAdvice(AdviceType::ADVICE_BEGHOULED_USE_CRATER_1);
	mBoard->ClearAdvice(AdviceType::ADVICE_BEGHOULED_USE_CRATER_2);
	bool aChanged = false;
	for (int x = 0; x < MAX_GRID_SIZE_X && theCount > 0; ++x)
	{
		for (int y = 0; y < BEGHOULED_MAX_GRIDSIZEY && theCount > 0; ++y)
		{
			if (!mBeghouledEated[x][y])
				continue;
			mBeghouledEated[x][y] = false;
			aChanged = true;
			--theCount;
		}
	}
	if (aChanged)
		BeghouledUpdateCraters();
}

void Challenge::ZombieAtePlant(Zombie* /*theZombie*/, Plant* thePlant)
{
	ZombieAtePlant(thePlant);
}

void Challenge::ScaryPotterDontPlaceInCol(int theCol, TodWeightedGridArray* theGridArray, int theGridArrayCount)
{
	for (int i = 0; i < theGridArrayCount; ++i)
	{
		if (theGridArray[i].mX == theCol)
			theGridArray[i].mWeight = 0;
	}
}

void Challenge::ScaryPotterFillColumnWithPlant(int theCol, SeedType theSeedType, TodWeightedGridArray* theGridArray, int theGridArrayCount)
{
	ScaryPotterDontPlaceInCol(theCol, theGridArray, theGridArrayCount);
	for (int aRow = 0; aRow < MAX_GRID_SIZE_Y - 1; ++aRow)
	{
		Plant* aPlant = mBoard->NewPlant(theCol, aRow, theSeedType, SeedType::SEED_NONE);
		if (aPlant && theSeedType == SeedType::SEED_POTATOMINE)
			aPlant->mStateCountdown = 10;
	}
}

int Challenge::ScaryPotterCountSunInPot(GridItem* theScaryPot)
{
	return theScaryPot->mSunCount;
}

void Challenge::SquirrelPeek(GridItem* theSquirrel)
{
	theSquirrel->mGridItemCounter = 50;
	theSquirrel->mGridItemState = GridItemState::GRIDITEM_STATE_SQUIRREL_PEEKING;
}

bool Challenge::TreeOfWisdomMouseOn(int theX, int theY)
{
	HitResult aHit{};
	return mBoard->MouseHitTest(theX, theY, &aHit) && aHit.mObjectType == GameObjectType::OBJECT_TYPE_TREE_OF_WISDOM &&
		mBoard->mCursorObject->mCursorType == CursorType::CURSOR_TYPE_TREE_FOOD;
}

int Challenge::TreeOfWisdomGetSize()
{
	const int anIndex = mApp->GetCurrentChallengeIndex();
	PlayerInfo* aPlayer = mApp->mPlayerInfo;
	if (!aPlayer || anIndex < 0) return 0;
#ifdef MODLOADOR_EXPORTS
	if (anIndex >= NUM_CHALLENGE_MODES) return 0;
#endif
	return aPlayer->mChallengeRecords[anIndex];
}

void Challenge::TreeOfWisdomToolUpdate(GridItem* theZenTool)
{
	Reanimation* aReanim = mApp->ReanimationTryToGet(theZenTool->mGridItemReanimID);
	if (aReanim && aReanim->mLoopCount > 0)
	{
		TreeOfWisdomGrow();
		theZenTool->GridItemDie();
	}
}
