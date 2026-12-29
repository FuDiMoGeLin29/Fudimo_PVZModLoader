#include "LawnApp.h"
#include "Board.h"
#include "Challenge.h"
#include "Cutscene.h"
#include "MessageWidget.h"
#include "Resources.h"
#include "SaveGame.h"
#include "../SexyAppFramework/SexyCommon.h"
#include <stdint.h>
#include <vector>

Coin* Board::AddCoin(int theX, int theY, CoinType theCoinType, CoinMotion theCoinMotion)
{
	uintptr_t func = 0x40CB10;
	Coin* result;
	_asm
	{
		push theCoinMotion;
		push theCoinType;
		push theY;
		push theX;
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return result;
}

Plant* Board::AddPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType)
{
	uintptr_t func = 0x40D120;
	Plant* result;
	_asm
	{
		push theImitaterType;
		push theSeedType;
		mov eax, theGridY;
		push theGridX;
		push this;
		call func;
		mov result, eax;
	}
	return result;
}

bool Board::IteratePlants(Plant*& thePlant)
{
	uintptr_t func = 0x41C950;
	bool result;
	_asm
	{
		mov esi, thePlant;
		mov edx, this;
		call func;
		mov result, al;
	}
	return result;
}

bool Board::IterateZombies(Zombie*& theZombie)
{
	uintptr_t func = 0x41C8F0;
	bool result;
	_asm
	{
		mov esi, theZombie;
		mov edx, this;
		call func;
		mov result, al;
	}
	return result;
}

bool Board::IterateProjectiles(Projectile*& theProjectile)
{
	uintptr_t func = 0x41C9B0;
	bool result;
	_asm
	{
		mov esi, theProjectile;
		mov edx, this;
		call func;
		mov result, al;
	}
	return result;
}

bool Board::IterateReanimations(Reanimation*& theReanimation)
{
	uintptr_t func = 0x41CB90;
	bool result;
	_asm
	{
		mov esi, theReanimation;
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

Zombie* Board::ZombieTryToGet(ZombieID theZombieID)
{
	uintptr_t func = 0x41C7F0;
	Zombie* result;
	_asm
	{
		mov ecx, theZombieID;
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

Plant* Board::PlantTryToGet(PlantID thePlantID)
{
	uintptr_t func = 0x41DF00;
	Plant* result;
	DataArray<Plant>& PlantsData = this->mPlants;

	_asm
	{
		mov ecx, thePlantID;
		mov edx, PlantsData;
		call func;
		mov result, eax;
	}
	return result;
}

Projectile* Board::ProjectileTryToGet(ProjectileID theProjectileID)
{
	return mProjectiles.DataArrayTryToGet(theProjectileID);
}

Coin* Board::CoinTryToGet(CoinID theCoinID)
{
	return mCoins.DataArrayTryToGet(theCoinID);
}

LawnMower* Board::LawnMowerTryToGet(LawnMowerID theLawnMowerID)
{
	return mLawnMowers.DataArrayTryToGet(theLawnMowerID);
}

GridItem* Board::GridItemTryToGet(GridItemID theGridItemID)
{
	return mGridItems.DataArrayTryToGet(theGridItemID);
}

Projectile* Board::AddProjectile(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType)
{
	uintptr_t func = 0x40D620;
	Projectile* result;

	_asm
	{
		push theProjectileType;
		push theRow;
		push theRenderOrder;
		push theY;
		push theX;
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

void Board::KillAllZombiesInRadius(int theRow, int theX, int theY, int theRadius, int theRowRange, bool theBurn, int theDamageRangeFlags)
{
	uintptr_t func = 0x41D8A0;

	_asm
	{
		push theDamageRangeFlags;
		movzx eax, theBurn;
		push eax;
		push theRowRange;
		push theRadius;
		push theY;
		push theX;
		push theRow;
		push this;
		call func;
	}
}

int Board::PixelToGridX(int theX, int theY)
{
	uintptr_t func = 0x41C4C0;
	int result;
	_asm
	{
		mov edi, theY;
		mov eax, theX;
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return result;
}

int Board::PixelToGridY(int theX, int theY)
{
	uintptr_t func = 0x41C550;
	int result;
	_asm
	{
		mov ecx, theY;
		mov eax, theX;
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

Zombie* Board::AddZombieInRow(ZombieType theZombieType, int theRow, int theFromWave)
{
	uintptr_t func = 0x40DDC0;
	Zombie* result;

	_asm
	{
		mov ebx, theFromWave;
		push theRow;
		push theZombieType;
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

ZombieID Board::ZombieGetID(Zombie* theZombie)
{
	return (ZombieID)mZombies.DataArrayGetID(theZombie);
}

PlantID Board::PlantGetID(Plant* thePlant)
{
	return (PlantID)mPlants.DataArrayGetID(thePlant);
}

ProjectileID Board::ProjectileGetID(Projectile* theProjectile)
{
	return static_cast<ProjectileID>(mProjectiles.DataArrayGetID(theProjectile));
}

CoinID Board::CoinGetID(Coin* theCoin)
{
	return static_cast<CoinID>(mCoins.DataArrayGetID(theCoin));
}

LawnMowerID Board::LawnMowerGetID(LawnMower* theLawnMower)
{
	return static_cast<LawnMowerID>(mLawnMowers.DataArrayGetID(theLawnMower));
}

GridItemID Board::GridItemGetID(GridItem* theGridItem)
{
	return static_cast<GridItemID>(mGridItems.DataArrayGetID(theGridItem));
}

void Board::GetPlantsOnLawn(int theGridX, int theGridY, PlantsOnLawn* thePlantOnLawn)
{
	uintptr_t func = 0x40D2A0;

	_asm
	{
		push theGridY;
		push theGridX;
		mov ebx, thePlantOnLawn;
		mov edx, this;
		call func;
	}
}

float Board::GetPosYBasedOnRow(float thePosX, int theRow)
{
	uintptr_t func = 0x41C6C0;
	float result;
	_asm
	{
		mov ecx, theRow;
		push thePosX;
		mov eax, this;
		call func;
		fstp result;
	}
	return result;
}

int Board::GridToPixelX(int theGridX, int theGridY)
{
	uintptr_t func = 0x41C680;
	int result;
	_asm
	{
		mov esi, theGridY;
		mov eax, theGridX;
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return result;
}

int Board::GridToPixelY(int theGridX, int theGridY)
{
	uintptr_t func = 0x41C740;
	int result;
	_asm
	{
		mov eax, theGridY;
		mov ecx, theGridX;
		mov ebx, this;
		call func;
		mov result, eax;
	}
	return result;
}

GridItem* Board::GetGridItemAt(GridItemType theGridItemType, int theGridX, int theGridY)
{
	uintptr_t func = 0x408E40;
	GridItem* result = nullptr;

	_asm
	{
		mov edi, theGridY;
		mov ebx, theGridX;
		push theGridItemType;
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

void Board::ShakeBoard(int theShakeAmountX, int theShakeAmountY)
{
	mShakeCounter = 12;
	mShakeAmountX = theShakeAmountX;
	mShakeAmountY = theShakeAmountY;
}

int Board::MakeRenderOrder(RenderLayer theRenderLayer, int theRow, int theLayerOffset)
{
	return theRow * (int)RenderLayer::RENDER_LAYER_ROW_OFFSET + theRenderLayer + theLayerOffset;
}

Plant* Board::NewPlant(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType)
{
	uintptr_t func = 0x40CE20;
	Plant* result;
	_asm
	{
		push theImitaterType;
		push theSeedType;
		push theGridY;
		push theGridX;
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

void Board::PickUpTool(GameObjectType theGameObjectType)
{
	uintptr_t func = 0x411C10;

	_asm
	{
		mov edx, theGameObjectType;
		mov ebx, this;
		call func;
	}
}

void Board::ClearCursor()
{
	uintptr_t func = 0x412330;

	_asm
	{
		mov edi, this;
		call func;
	}
}

Plant* Board::FindUmbrellaPlant(int theGridX, int theGridY)
{
	uintptr_t func = 0x41D3D0;
	Plant* result;
	_asm
	{
		mov edi, theGridY;
		mov ebx, theGridX;
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

Plant* Board::GetFlowerPotAt(int theGridX, int theGridY)
{
	uintptr_t func = 0x40D220;
	Plant* result;
	_asm
	{
		mov ebx, theGridY;
		push theGridX;
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

int GetRectOverlap(const Sexy::Rect& rect1, const Sexy::Rect& rect2)
{
	uintptr_t func = 0x41C820;
	int result;
	_asm
	{
		mov ecx, rect2;
		mov edi, rect1;
		call func;
		mov result, eax;
	}
	return result;
}

bool GetCircleRectOverlap(int theCircleX, int theCircleY, int theRadius, const Sexy::Rect& theRect)
{
	uintptr_t func = 0x41C850;
	bool result;
	_asm
	{
		mov eax, theRect;
		push theRadius;
		mov edx, theCircleY;
		mov ecx, theCircleX;
		call func;
		add esp, 0x4;
		mov result, al;
	}
	return result;
}


void Board::DrawUIBottom(Sexy::Graphics* g)
{
	uintptr_t func = 0x41A0A0;

	_asm
	{
		mov edi, g;
		push this;
		call func;
	}
}

void Board::DrawUICoinBank(Sexy::Graphics* g)
{
	uintptr_t func = 0x41A2A0;

	_asm
	{
		mov edi, g;
		push this;
		call func;
	}
}

void Board::DrawUITop(Sexy::Graphics* g)
{
	uintptr_t func = 0x41AA40;

	_asm
	{
		push g;
		push this;
		call func;
	}
}

void Board::DrawBackdrop(Sexy::Graphics* g)
{
	uintptr_t func = 0x416290;

	_asm
	{
		push g;
		push this;
		call func;
	}
}


void Board::LoadBackgroundImages()
{
	uintptr_t func = 0x40A160;

	_asm
	{
		mov esi, this;
		call func;
	}
}

GridItem* Board::AddACrater(int theGridX, int theGridY)
{
	uintptr_t func = 0x408F80;
	GridItem* result;

	_asm
	{
		mov edi, theGridY;
		push theGridX;
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

bool Board::TakeSunMoney(int theAmount)
{
	uintptr_t func = 0x41BA60;
	bool result;
	_asm
	{
		mov ebx, theAmount;
		mov edi, this;
		call func;
		mov result, al;
	}
	return result;

}

bool Board::CanTakeSunMoney(int theAmount)
{
	uintptr_t func = 0x41BAB0;
	bool result;
	_asm
	{
		push theAmount;
		mov edx, this;
		call func;
		mov result, al;
	}
	return result;
}

Board::Board(LawnApp* theApp) :
	Sexy::Widget(NativeConstructor{})
{
	uintptr_t func = 0x407B50;
	_asm
	{
		mov ecx, theApp
		push this
		call func
	}
}

static_assert(sizeof(Board) == 0x57B0);

void Board::DisposeBoard()
{
	uintptr_t func = 0x408A70;
	_asm
	{
		mov esi, this
		call func
	}
}

bool Board::AreEnemyZombiesOnScreen()
{
	uintptr_t func = 0x408B00;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

int Board::CountUntriggerLawnMowers()
{
	uintptr_t func = 0x408BF0;
	int result;
	_asm
	{
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

void Board::TryToSaveGame()
{
	uintptr_t func = 0x408C30;
	_asm
	{
		push this
		call func
	}
}

bool Board::NeedSaveGame()
{
	uintptr_t func = 0x408DA0;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

GridItem* Board::GetRake()
{
	uintptr_t func = 0x408E90;
	GridItem* result;
	_asm
	{
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

bool Board::CanAddGraveStoneAt(int theGridX, int theGridY)
{
	uintptr_t func = 0x408ED0;
	bool result;
	_asm
	{
		mov ebx, theGridY
		mov edi, theGridX
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

GridItem* Board::AddALadder(int theGridX, int theGridY)
{
	uintptr_t func = 0x408F40;
	GridItem* result;
	_asm
	{
		mov edi, theGridY
		mov eax, this
		push theGridX
		call func
		mov result, eax
	}
	return result;
}

void Board::AddGraveStones(int theGridX, int theCount, Sexy::MTRand& theLevelRNG)
{
	uintptr_t func = 0x408FC0;
	_asm
	{
		mov eax, theGridX
		push theLevelRNG
		push theCount
		push this
		call func
	}
}

int Board::GetNumWavesPerFlag()
{
	uintptr_t func = 0x409050;
	int result;
	_asm
	{
		mov ecx, this
		call func
		mov result, eax
	}
	return result;
}

bool Board::IsFlagWave(int theWaveNumber)
{
	uintptr_t func = 0x409080;
	bool result;
	_asm
	{
		mov edx, this
		push theWaveNumber
		call func
		mov result, al
	}
	return result;
}

void Board::PickZombieWaves()
{
	uintptr_t func = 0x4092E0;
	_asm
	{
		mov edi, this
		call func
	}
}

int Board::GetLevelRandSeed()
{
	uintptr_t func = 0x40A110;
	int result;
	_asm
	{
		mov ecx, this
		call func
		mov result, eax
	}
	return result;
}

void Board::InitZombieWavesForLevel(int theForLevel)
{
	uintptr_t func = 0x40AB10;
	_asm
	{
		mov edx, theForLevel
		mov edi, this
		call func
	}
}

void Board::InitZombieWaves()
{
	uintptr_t func = 0x40ABB0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Board::FreezeEffectsForCutscene(bool theFreeze)
{
	uintptr_t func = 0x40ACB0;
	_asm
	{
		mov bl, theFreeze
		mov edi, this
		call func
	}
}

void Board::InitSurvivalStage()
{
	uintptr_t func = 0x40AD60;
	_asm
	{
		push this
		call func
	}
}

void Board::InitLevel()
{
	uintptr_t func = 0x40AF90;
	_asm
	{
		push this
		call func
	}
}

void Board::PlaceRake()
{
	uintptr_t func = 0x40B9C0;
	_asm
	{
		push this
		call func
	}
}

void Board::InitLawnMowers()
{
	uintptr_t func = 0x40BC70;
	_asm
	{
		push this
		call func
	}
}

bool Board::ChooseSeedsOnCurrentLevel()
{
	uintptr_t func = 0x40BD30;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

void Board::StartLevel()
{
	uintptr_t func = 0x40BE00;
	_asm
	{
		mov eax, this
		call func
	}
}

LawnMower* Board::GetBottomLawnMower()
{
	uintptr_t func = 0x40BF10;
	LawnMower* result;
	_asm
	{
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

void Board::UpdateLevelEndSequence()
{
	uintptr_t func = 0x40BF60;
	_asm
	{
		push this
		call func
	}
}

void Board::CompleteEndLevelSequenceForSaving()
{
	uintptr_t func = 0x40C2C0;
	_asm
	{
		push this
		call func
	}
}

void Board::FadeOutLevel()
{
	uintptr_t func = 0x40C3E0;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Board::ClearAdviceImmediately()
{
	uintptr_t func = 0x40CA50;
	_asm
	{
		mov esi, this
		call func
	}
}

void Board::ClearAdvice(AdviceType theHelpIndex)
{
	uintptr_t func = 0x40CAB0;
	_asm
	{
		mov eax, theHelpIndex
		mov esi, this
		call func
	}
}

bool Board::IsPlantInCursor()
{
	uintptr_t func = 0x40CCE0;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

SeedType Board::GetSeedTypeInCursor()
{
	uintptr_t func = 0x40CD10;
	SeedType result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

void Board::RefreshSeedPacketFromCursor()
{
	uintptr_t func = 0x40CD80;
	_asm
	{
		mov eax, this
		call func
	}
}

bool Board::IsPoolSquare(int theGridX, int theGridY)
{
	uintptr_t func = 0x40CE00;
	bool result;
	_asm
	{
		mov ecx, theGridY
		mov eax, theGridX
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

void Board::DoPlantingEffects(int theGridX, int theGridY, Plant* thePlant)
{
	uintptr_t func = 0x40CE60;
	_asm
	{
		mov eax, theGridY
		mov ecx, theGridX
		mov edx, this
		push thePlant
		call func
	}
}

Plant* Board::GetPumpkinAt(int theGridX, int theGridY)
{
	uintptr_t func = 0x40D1A0;
	Plant* result;
	_asm
	{
		mov ebx, theGridY
		mov edx, this
		push theGridX
		call func
		mov result, eax
	}
	return result;
}

int Board::CountSunFlowers()
{
	uintptr_t func = 0x40D3A0;
	int result;
	_asm
	{
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

int Board::CountPlantByType(SeedType theSeedType)
{
	uintptr_t func = 0x40D3F0;
	int result;
	_asm
	{
		mov ebx, theSeedType
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

bool Board::IsValidCobCannonSpot(int theGridX, int theGridY)
{
	uintptr_t func = 0x40D550;
	bool result;
	_asm
	{
		mov ecx, this
		push theGridY
		push theGridX
		call func
		mov result, al
	}
	return result;
}

bool Board::HasValidCobCannonSpot()
{
	uintptr_t func = 0x40D5C0;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

ZombieType Board::GetIntroducedZombieType()
{
	uintptr_t func = 0x40D6F0;
	ZombieType result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

bool Board::RowCanHaveZombieType(int theRow, ZombieType theZombieType)
{
	uintptr_t func = 0x40DB20;
	bool result;
	_asm
	{
		mov esi, this
		push theZombieType
		push theRow
		call func
		mov result, al
	}
	return result;
}

int Board::PickRowForNewZombie(ZombieType theZombieType)
{
	uintptr_t func = 0x40DC50;
	int result;
	_asm
	{
		mov eax, this
		push theZombieType
		call func
		mov result, eax
	}
	return result;
}

bool Board::CanAddBobSled()
{
	uintptr_t func = 0x40DD90;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void Board::RemoveAllZombies()
{
	uintptr_t func = 0x40DEA0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Board::RemoveZombiesForRepick()
{
	uintptr_t func = 0x40DF00;
	_asm
	{
		mov edi, this
		call func
	}
}

void Board::RemoveCutsceneZombies()
{
	uintptr_t func = 0x40DF70;
	_asm
	{
		mov ebx, this
		call func
	}
}

bool Board::IsIceAt(int theGridX, int theGridY)
{
	uintptr_t func = 0x40DFC0;
	bool result;
	_asm
	{
		mov eax, theGridY
		mov esi, this
		push theGridX
		call func
		mov result, al
	}
	return result;
}

PlantingReason Board::CanPlantAt(int theGridX, int theGridY, SeedType theSeedType)
{
	uintptr_t func = 0x40E020;
	PlantingReason result;
	_asm
	{
		mov eax, theGridY
		push theSeedType
		push theGridX
		push this
		call func
		mov result, eax
	}
	return result;
}

void Board::UpdateCursor()
{
	uintptr_t func = 0x40E520;
	_asm
	{
		mov edi, this
		call func
	}
}

Zombie* Board::ZombieHitTest(int theMouseX, int theMouseY)
{
	uintptr_t func = 0x40E780;
	Zombie* result;
	_asm
	{
		push theMouseY
		push theMouseX
		push this
		call func
		mov result, eax
	}
	return result;
}

bool Board::IsPlantInGoldWateringCanRange(int theMouseX, int theMouseY, Plant* thePlant)
{
	uintptr_t func = 0x40E880;
	bool result;
	_asm
	{
		mov eax, theMouseY
		mov ecx, theMouseX
		mov edx, this
		push thePlant
		call func
		mov result, al
	}
	return result;
}

void Board::HighlightPlantsForMouse(int theMouseX, int theMouseY)
{
	uintptr_t func = 0x40E940;
	_asm
	{
		mov edi, this
		push theMouseY
		push theMouseX
		call func
	}
}

void Board::UpdateMousePosition()
{
	uintptr_t func = 0x40EAB0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Board::UpdateToolTip()
{
	uintptr_t func = 0x40EF00;
	_asm
	{
		push this
		call func
	}
}

void Board::MouseDownCobcannonFire(int x, int y, int theClickCount)
{
	uintptr_t func = 0x40FC70;
	_asm
	{
		mov eax, this
		push theClickCount
		push y
		push x
		call func
	}
}

void Board::MouseDownWithPlant(int x, int y, int theClickCount)
{
	uintptr_t func = 0x40FD30;
	_asm
	{
		mov ecx, theClickCount
		push y
		push x
		push this
		call func
	}
}

Plant* Board::ToolHitTestHelper(HitResult* theHitResult)
{
	uintptr_t func = 0x410F70;
	Plant* result;
	_asm
	{
		mov eax, theHitResult
		mov ecx, this
		call func
		mov result, eax
	}
	return result;
}

void Board::TutorialArrowRemove()
{
	uintptr_t func = 0x411020;
	_asm
	{
		mov esi, this
		call func
	}
}

void Board::MouseDownWithTool(int x, int y, int theClickCount, CursorType theCursorType)
{
	uintptr_t func = 0x411060;
	_asm
	{
		mov ecx, y
		mov edx, x
		mov eax, this
		push theCursorType
		push theClickCount
		call func
	}
}

Plant* Board::SpecialPlantHitTest(int x, int y)
{
	uintptr_t func = 0x411280;
	Plant* result;
	_asm
	{
		mov edi, this
		push y
		push x
		call func
		mov result, eax
	}
	return result;
}

bool Board::CanInteractWithBoardButtons()
{
	uintptr_t func = 0x412490;
	bool result;
	_asm
	{
		mov esi, this
		call func
		mov result, al
	}
	return result;
}

void Board::Pause(bool thePause)
{
	uintptr_t func = 0x4127A0;
	_asm
	{
		mov al, thePause
		mov ecx, this
		call func
	}
}

int Board::GetGraveStonesCount()
{
	uintptr_t func = 0x412850;
	int result;
	_asm
	{
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

void Board::PickSpecialGraveStone()
{
	uintptr_t func = 0x412890;
	_asm
	{
		mov edx, this
		call func
	}
}

void Board::SpawnZombiesFromPool()
{
	uintptr_t func = 0x4128F0;
	_asm
	{
		push this
		call func
	}
}

void Board::BungeeDropZombie(BungeeDropGrid* theBungeeDropGrid, ZombieType theZombieType)
{
	uintptr_t func = 0x412B60;
	_asm
	{
		mov eax, theBungeeDropGrid
		push theZombieType
		push this
		call func
	}
}

void Board::SpawnZombiesFromSky()
{
	uintptr_t func = 0x412C30;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Board::SpawnZombiesFromGraves()
{
	uintptr_t func = 0x412CE0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Board::SpawnZombieWave()
{
	uintptr_t func = 0x412EE0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Board::UpdateGameObjects()
{
	uintptr_t func = 0x4130D0;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Board::StopAllZombieSounds()
{
	uintptr_t func = 0x413220;
	_asm
	{
		mov edi, this
		call func
	}
}

void Board::SurvivalSaveScore()
{
	uintptr_t func = 0x413320;
	_asm
	{
		mov eax, this
		call func
	}
}

void Board::PuzzleSaveStreak()
{
	uintptr_t func = 0x413390;
	_asm
	{
		mov edx, this
		call func
	}
}

void Board::ZombiesWon(Zombie* theZombie)
{
	uintptr_t func = 0x413400;
	_asm
	{
		push theZombie
		push this
		call func
	}
}

bool Board::IsFinalScaryPotterStage()
{
	uintptr_t func = 0x4138D0;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

bool Board::IsFinalSurvivalStage()
{
	uintptr_t func = 0x413920;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

bool Board::IsSurvivalStageWithRepick()
{
	uintptr_t func = 0x4139E0;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

bool Board::IsLastStandStageWithRepick()
{
	uintptr_t func = 0x413A10;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

bool Board::HasLevelAwardDropped()
{
	uintptr_t func = 0x413A40;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void Board::UpdateSunSpawning()
{
	uintptr_t func = 0x413A70;
	_asm
	{
		mov esi, this
		call func
	}
}

void Board::NextWaveComing()
{
	uintptr_t func = 0x413C00;
	_asm
	{
		mov eax, this
		call func
	}
}

void Board::UpdateZombieSpawning()
{
	uintptr_t func = 0x413D00;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Board::UpdateIce()
{
	uintptr_t func = 0x414100;
	_asm
	{
		push this
		call func
	}
}

void Board::UpdateProgressMeter()
{
	uintptr_t func = 0x414270;
	_asm
	{
		mov eax, this
		call func
	}
}

void Board::UpdateTutorial()
{
	uintptr_t func = 0x4144E0;
	_asm
	{
		push this
		call func
	}
}

void Board::SetTutorialState(TutorialState theTutorialState)
{
	uintptr_t func = 0x414CB0;
	_asm
	{
		push theTutorialState
		push this
		call func
	}
}

void Board::UpdateGame()
{
	uintptr_t func = 0x415920;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Board::UpdateLayers()
{
	uintptr_t func = 0x416080;
	_asm
	{
		push this
		call func
	}
}

bool Board::RowCanHaveZombies(int theRow)
{
	uintptr_t func = 0x416110;
	bool result;
	_asm
	{
		mov eax, theRow
		mov ecx, this
		call func
		mov result, al
	}
	return result;
}

void Board::AddBossRenderItem(RenderItem* theRenderList, int& theCurRenderItem, Zombie* theBossZombie)
{
	uintptr_t func = 0x4166C0;
	_asm
	{
		mov eax, theRenderList
		push theBossZombie
		push theCurRenderItem
		push this
		call func
	}
}

void Board::DrawGameObjects(Sexy::Graphics* g)
{
	uintptr_t func = 0x416880;
	_asm
	{
		push g
		push this
		call func
	}
}

bool Board::HasProgressMeter()
{
	uintptr_t func = 0x4173C0;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

bool Board::ProgressMeterHasFlags()
{
	uintptr_t func = 0x417450;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

void Board::DrawProgressMeter(Sexy::Graphics* g)
{
	uintptr_t func = 0x417500;
	_asm
	{
		push g
		push this
		call func
	}
}

void Board::DrawHouseDoorBottom(Sexy::Graphics* g)
{
	uintptr_t func = 0x417C80;
	_asm
	{
		mov eax, g
		mov ecx, this
		call func
	}
}

void Board::DrawHouseDoorTop(Sexy::Graphics* g)
{
	uintptr_t func = 0x417CF0;
	_asm
	{
		mov eax, g
		mov ecx, this
		call func
	}
}

void Board::DrawLevel(Sexy::Graphics* g)
{
	uintptr_t func = 0x417DA0;
	_asm
	{
		push g
		push this
		call func
	}
}

void Board::DrawZenWheelBarrowButton(Sexy::Graphics* g, int theOffsetY)
{
	uintptr_t func = 0x4182D0;
	_asm
	{
		push theOffsetY
		push g
		push this
		call func
	}
}

void Board::DrawZenButtons(Sexy::Graphics* g)
{
	uintptr_t func = 0x418500;
	_asm
	{
		push g
		push this
		call func
	}
}

void Board::DrawShovel(Sexy::Graphics* g)
{
	uintptr_t func = 0x418B70;
	_asm
	{
		push g
		push this
		call func
	}
}

void Board::DrawDebugText(Sexy::Graphics* g)
{
	uintptr_t func = 0x418C70;
	_asm
	{
		mov edi, this
		push g
		call func
	}
}

void Board::DrawDebugObjectRects(Sexy::Graphics* g)
{
	uintptr_t func = 0x419AE0;
	_asm
	{
		push g
		push this
		call func
	}
}

void Board::DrawFadeOut(Sexy::Graphics* g)
{
	uintptr_t func = 0x419EB0;
	_asm
	{
		mov ebx, g
		mov eax, this
		call func
	}
}

void Board::DrawTopRightUI(Sexy::Graphics* g)
{
	uintptr_t func = 0x419F60;
	_asm
	{
		mov ebx, this
		push g
		call func
	}
}

void Board::ClearFogAroundPlant(Plant* thePlant, int theSize)
{
	uintptr_t func = 0x41A430;
	_asm
	{
		mov ebx, theSize
		push thePlant
		push this
		call func
	}
}

void Board::UpdateFog()
{
	uintptr_t func = 0x41A5D0;
	_asm
	{
		push this
		call func
	}
}

void Board::DrawFog(Sexy::Graphics* g)
{
	uintptr_t func = 0x41A730;
	_asm
	{
		push g
		push this
		call func
	}
}

bool Board::IsScaryPotterDaveTalking()
{
	uintptr_t func = 0x41AA00;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

void Board::SetMustacheMode(bool theEnableMustache)
{
	uintptr_t func = 0x41AE60;
	_asm
	{
		mov bl, theEnableMustache
		mov edi, this
		call func
	}
}

void Board::SetFutureMode(bool theEnableFuture)
{
	uintptr_t func = 0x41AF00;
	_asm
	{
		mov bl, theEnableFuture
		mov edi, this
		call func
	}
}

void Board::SetPinataMode(bool theEnablePinata)
{
	uintptr_t func = 0x41AF60;
	_asm
	{
		mov bl, theEnablePinata
		mov esi, this
		call func
	}
}

void Board::SetDanceMode(bool theEnableDance)
{
	uintptr_t func = 0x41AFD0;
	_asm
	{
		mov bl, theEnableDance
		push this
		call func
	}
}

void Board::SetSuperMowerMode(bool theEnableSuperMower)
{
	uintptr_t func = 0x41B0D0;
	_asm
	{
		mov bl, theEnableSuperMower
		mov edi, this
		call func
	}
}

void Board::DoTypingCheck(Sexy::KeyCode theKey)
{
	uintptr_t func = 0x41B1D0;
	_asm
	{
		mov ecx, theKey
		mov edx, this
		call func
	}
}

void Board::AddSunMoney(int theAmount)
{
	uintptr_t func = 0x41B960;
	_asm
	{
		mov ecx, theAmount
		mov eax, this
		call func
	}
}

int Board::CountSunBeingCollected()
{
	uintptr_t func = 0x41B980;
	int result;
	_asm
	{
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

int Board::CountCoinsBeingCollected()
{
	uintptr_t func = 0x41B9F0;
	int result;
	_asm
	{
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

void Board::ProcessDeleteQueue()
{
	uintptr_t func = 0x41BAD0;
	_asm
	{
		mov esi, this
		call func
	}
}

bool Board::HasConveyorBeltSeedBank()
{
	uintptr_t func = 0x41BE50;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

int Board::GetNumSeedsInBank()
{
	uintptr_t func = 0x41BEE0;
	int result;
	_asm
	{
		mov edi, this
		call func
		mov result, eax
	}
	return result;
}

bool Board::StageIsNight()
{
	uintptr_t func = 0x41C010;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

bool Board::StageHasGraveStones()
{
	uintptr_t func = 0x41C040;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

bool Board::StageHasRoof()
{
	uintptr_t func = 0x41C0B0;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

bool Board::StageHasZombieWalkInFromRight()
{
	uintptr_t func = 0x41C0F0;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

bool Board::StageHasFog()
{
	uintptr_t func = 0x41C170;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

int Board::LeftFogColumn()
{
	uintptr_t func = 0x41C1C0;
	int result;
	_asm
	{
		mov ecx, this
		call func
		mov result, eax
	}
	return result;
}

int Board::GetSeedPacketPositionX(int theIndex)
{
	uintptr_t func = 0x41C210;
	int result;
	_asm
	{
		mov edi, theIndex
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

int Board::GetSeedBankExtraWidth()
{
	uintptr_t func = 0x41C290;
	int result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

int Board::PlantingPixelToGridX(int theX, int theY, SeedType theSeedType)
{
	uintptr_t func = 0x41C2D0;
	int result;
	_asm
	{
		mov edx, theY
		mov eax, theSeedType
		mov ecx, this
		push theX
		call func
		mov result, eax
	}
	return result;
}

int Board::PlantingPixelToGridY(int theX, int theY, SeedType theSeedType)
{
	uintptr_t func = 0x41C320;
	int result;
	_asm
	{
		mov eax, theSeedType
		mov esi, this
		push theY
		push theX
		call func
		mov result, eax
	}
	return result;
}

int Board::PixelToGridXKeepOnBoard(int theX, int theY)
{
	uintptr_t func = 0x41C530;
	int result;
	_asm
	{
		mov eax, theY
		mov esi, theX
		mov ebx, this
		call func
		mov result, eax
	}
	return result;
}

int Board::PixelToGridYKeepOnBoard(int theX, int theY)
{
	uintptr_t func = 0x41C650;
	int result;
	_asm
	{
		mov edi, theY
		mov eax, theX
		mov ebx, this
		call func
		mov result, eax
	}
	return result;
}

bool Board::IterateCoins(Coin*& theCoin)
{
	uintptr_t func = 0x41CA10;
	bool result;
	_asm
	{
		mov esi, theCoin
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

bool Board::IterateLawnMowers(LawnMower*& theLawnMower)
{
	uintptr_t func = 0x41CA70;
	bool result;
	_asm
	{
		mov esi, theLawnMower
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

unsigned int Board::SeedNotRecommendedForLevel(SeedType theSeedType)
{
	uintptr_t func = 0x41CC60;
	unsigned int result;
	_asm
	{
		mov esi, theSeedType
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

int Board::CountCoinByType(CoinType theCoinType)
{
	uintptr_t func = 0x41CD70;
	int result;
	_asm
	{
		mov ebx, theCoinType
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

void Board::DropLootPiece(int thePosX, int thePosY, int theDropFactor)
{
	uintptr_t func = 0x41CDB0;
	_asm
	{
		mov edi, this
		push theDropFactor
		push thePosY
		push thePosX
		call func
	}
}

bool Board::CanDropLoot()
{
	uintptr_t func = 0x41D2C0;
	bool result;
	_asm
	{
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

bool Board::BungeeIsTargetingCell(int theGridX, int theGridY)
{
	uintptr_t func = 0x41D320;
	bool result;
	_asm
	{
		mov edi, theGridY
		mov ebx, theGridX
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

Zombie* Board::GetBossZombie()
{
	uintptr_t func = 0x41D390;
	Zombie* result;
	_asm
	{
		mov edx, this
		call func
		mov result, eax
	}
	return result;
}

void Board::DoFwoosh(int theRow)
{
	uintptr_t func = 0x41D450;
	_asm
	{
		mov ebx, this
		push theRow
		call func
	}
}

void Board::UpdateFwoosh()
{
	uintptr_t func = 0x41D630;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Board::UpdateGridItems()
{
	uintptr_t func = 0x41D730;
	_asm
	{
		mov edi, this
		call func
	}
}

bool Board::PlantingRequirementsMet(SeedType theSeedType)
{
	uintptr_t func = 0x41D7D0;
	bool result;
	_asm
	{
		mov eax, theSeedType
		mov edx, this
		call func
		mov result, al
	}
	return result;
}

int Board::GetNumWavesPerSurvivalStage()
{
	uintptr_t func = 0x41DA10;
	int result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

void Board::RemoveParticleByType(ParticleEffect theEffectType)
{
	uintptr_t func = 0x41DA50;
	_asm
	{
		mov edi, theEffectType
		mov ebx, this
		call func
	}
}

bool Board::PlantUsesAcceleratedPricing(SeedType theSeedType)
{
	uintptr_t func = 0x41DA90;
	bool result;
	_asm
	{
		mov eax, theSeedType
		push this
		call func
		mov result, al
	}
	return result;
}

int Board::GetCurrentPlantCost(SeedType theSeedType, SeedType theImitaterType)
{
	uintptr_t func = 0x41DAE0;
	int result;
	_asm
	{
		mov edx, theImitaterType
		mov eax, theSeedType
		mov edi, this
		call func
		mov result, eax
	}
	return result;
}

bool Board::CanUseGameObject(GameObjectType theGameObject)
{
	uintptr_t func = 0x41DB40;
	bool result;
	_asm
	{
		mov ecx, theGameObject
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

int Board::CountZombiesOnScreen()
{
	uintptr_t func = 0x408B60;
	int result;
	_asm
	{
		mov ebx, this;
		call func;
		mov result, eax;
	}
	return result;
}

bool Board::LoadGame(const std_string_PVZ& theFileName)
{
	uintptr_t func = 0x408DE0;
	bool result;
	_asm
	{
		mov eax, theFileName;
		mov edi, this;
		call func;
		mov result, al;
	}
	return result;
}

#ifndef MODLOADOR_EXPORTS
// 1051 modifies the two leading counters. The expanded tables stay in place between calls.
namespace
{
	class ZombiePickerCall
	{
		ZombiePicker* mLocal;
		ZombiePicker* mGame;

	public:
		explicit ZombiePickerCall(ZombiePicker*& picker) : mLocal(picker), mGame(PVZArray::PrepareZombiePicker(picker))
		{
			picker = mGame;
		}
		~ZombiePickerCall()
		{
			if (mLocal == mGame) return;
			mLocal->mZombieCount = mGame->mZombieCount;
			mLocal->mZombiePoints = mGame->mZombiePoints;
		}
	};
}
#endif

void Board::PutZombieInWave(ZombieType theZombieType, int theWaveNumber, ZombiePicker* theZombiePicker)
{
#ifndef MODLOADOR_EXPORTS
	ZombiePickerCall aCall(theZombiePicker);
#endif
	uintptr_t func = 0x409240;
	_asm
	{
		mov ecx, theZombiePicker;
		mov eax, theWaveNumber;
		mov esi, theZombieType;
		mov edi, this;
		call func;
	}
}

void Board::PutInMissingZombies(int theWaveNumber, ZombiePicker* theZombiePicker)
{
#ifndef MODLOADOR_EXPORTS
	ZombiePickerCall aCall(theZombiePicker);
#endif
	uintptr_t func = 0x409290;
	_asm
	{
		push theZombiePicker;
		push theWaveNumber;
		mov eax, this;
		call func;
	}
}

void Board::PickBackground()
{
	uintptr_t func = 0x40A550;
	_asm
	{
		mov eax, this;
		call func;
	}
}

Sexy::Rect Board::GetShovelButtonRect()
{
	uintptr_t func = 0x40AE70;
	Sexy::Rect result;
	Sexy::Rect* pResult = &result;
	_asm
	{
		mov eax, pResult;
		mov edx, this;
		call func;
	}
	return result;
}

Sexy::Rect& Board::GetZenButtonRect(GameObjectType theObjectType, Sexy::Rect& theRect)
{
	uintptr_t func = 0x40AF00;
	_asm
	{
		push theObjectType;
		push this;
		mov edi, theRect;
		call func;
	}
	return theRect;
}

void Board::DisplayAdviceAgain(const std_string_PVZ& theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex)
{
	// 1051 indexes mHelpDisplayed directly. ADVICE_NONE is not an array index.
	if ((unsigned int)theHelpIndex >= NUM_ADVICE_TYPES)
	{
		if (theHelpIndex >= NUM_ADVICE_TYPES)
		{
			auto shown = (bool*)PVZArray::ResolvePVZArray(&mHelpDisplayed, PVZArray::Member::HelpDisplayed, theHelpIndex, 0, nullptr);
			if (!shown) return;
			*shown = false;
		}
		DisplayAdvice(theAdvice, theMessageStyle, theHelpIndex);
		return;
	}
	uintptr_t func = 0x40CA10;
	_asm
	{
		mov ebx, theHelpIndex;
		mov ecx, theMessageStyle;
		mov edx, theAdvice;
		mov edi, this;
		call func;
	}
}

int Board::CountEmptyPotsOrLilies(SeedType theSeedType)
{
	uintptr_t func = 0x40D430;
	int result;
	_asm
	{
		push theSeedType;
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

bool Board::IsValidCobCannonSpotHelper(int theGridX, int theGridY)
{
	uintptr_t func = 0x40D4F0;
	bool result;
	_asm
	{
		mov esi, theGridY;
		mov edi, theGridX;
		mov edx, this;
		call func;
		mov result, al;
	}
	return result;
}

bool Board::CanZombieSpawnOnLevel(ZombieType theZombieType, int theLevel)
{
	uintptr_t func = 0x40D660;
	bool result;
	_asm
	{
		mov edx, theLevel;
		mov eax, theZombieType;
		call func;
		mov result, al;
	}
	return result;
}

ZombieType Board::PickGraveRisingZombieType()
{
	uintptr_t func = 0x40D770;
	ZombieType result;
	_asm
	{
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

ZombieType Board::PickZombieType(int theZombiePoints, int theWaveIndex, ZombiePicker* theZombiePicker)
{
#ifndef MODLOADOR_EXPORTS
	ZombiePickerCall aCall(theZombiePicker);
#endif
	uintptr_t func = 0x40D8A0;
	ZombieType result;
	_asm
	{
		push theZombiePicker;
		push theWaveIndex;
		push theZombiePoints;
		push this;
		call func;
		mov result, eax;
	}
	return result;
}

TodParticleSystem* Board::TutorialArrowShow(int x, int y)
{
	uintptr_t func = 0x410FA0;
	TodParticleSystem* result;
	_asm
	{
		push y;
		push x;
		mov edi, this;
		call func;
		mov result, eax;
	}
	return result;
}

bool Board::MouseHitTestPlant(int x, int y, HitResult* theHitResult)
{
	uintptr_t func = 0x411470;
	bool result;
	_asm
	{
		push theHitResult;
		push y;
		push x;
		mov esi, this;
		call func;
		mov result, al;
	}
	return result;
}

bool Board::MouseHitTest(int x, int y, HitResult* theHitResult)
{
	uintptr_t func = 0x411730;
	bool result;
	_asm
	{
		push theHitResult;
		push y;
		push x;
		push this;
		call func;
		mov result, al;
	}
	return result;
}

void Board::SetupBungeeDrop(BungeeDropGrid* theBungeeDropGrid)
{
	uintptr_t func = 0x412A90;
	_asm
	{
		mov eax, theBungeeDropGrid;
		call func;
	}
}

int Board::TotalZombiesHealthInWave(int theWaveIndex)
{
	uintptr_t func = 0x412E30;
	int result;
	_asm
	{
		push theWaveIndex;
		mov ebx, this;
		call func;
		mov result, eax;
	}
	return result;
}

int Board::GetSurvivalFlagsCompleted()
{
	uintptr_t func = 0x413260;
	int result;
	_asm
	{
		mov esi, this;
		call func;
		mov result, eax;
	}
	return result;
}

void Board::DrawIce(Sexy::Graphics* g, int theRow)
{
	uintptr_t func = 0x416140;
	_asm
	{
		push g;
		mov eax, theRow;
		mov ecx, this;
		call func;
	}
}

bool Board::IterateGridItems(GridItem*& theGridItem)
{
	uintptr_t func = 0x41CAD0;
	bool result;
	_asm
	{
		mov esi, theGridItem;
		mov edx, this;
		call func;
		mov result, al;
	}
	return result;
}

bool Board::IterateParticleSystems(TodParticleSystem*& theParticle)
{
	uintptr_t func = 0x41CB30;
	bool result;
	_asm
	{
		mov esi, theParticle;
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

void Board::KillAllPlantsInRadius(int theX, int theY)
{
	uintptr_t func = 0x41CBF0;
	_asm
	{
		push theX;
		mov ebx, theY;
		mov edi, this;
		call func;
	}
}

LawnMower* Board::FindLawnMowerInRow(int theRow)
{
	LawnMower* aMower = nullptr;
	while (IterateLawnMowers(aMower))
	{
		if (aMower->mRow == theRow)
			return aMower;
	}
	return nullptr;
}

void Board::SaveGame(const std_string_PVZ& theFileName)
{
	LawnSaveGame(this, theFileName);
}

void Board::DisplayAdvice(const std_string_PVZ& theAdvice, MessageStyle theMessageStyle, AdviceType theHelpIndex)
{
	if (theHelpIndex != AdviceType::ADVICE_NONE)
	{
		auto shown = (unsigned)theHelpIndex < NUM_ADVICE_TYPES ? &mHelpDisplayed[theHelpIndex] :
			(bool*)PVZArray::ResolvePVZArray(&mHelpDisplayed, PVZArray::Member::HelpDisplayed, theHelpIndex, 0, nullptr);
		if (!shown || *shown) return;
		*shown = true;
	}
	mAdvice->SetLabel(theAdvice, theMessageStyle);
	mHelpIndex = theHelpIndex;
}

Zombie* Board::AddZombie(ZombieType theZombieType, int theFromWave)
{
	return AddZombieInRow(theZombieType, PickRowForNewZombie(theZombieType), theFromWave);
}

bool Board::StageHas6Rows()
{
	return StageHasPool();
}

Plant* Board::GetTopPlantAt(int theGridX, int theGridY, PlantPriority thePriority)
{
	if (theGridX < 0 || theGridY < 0)
		return nullptr;
	if (mApp->IsWallnutBowlingLevel() && !mCutScene->IsInShovelTutorial())
		return nullptr;

	// GetPlantsOnLawn enumerates the actual plants, including those on extended maps.
	PlantsOnLawn aPlants{};
	GetPlantsOnLawn(theGridX, theGridY, &aPlants);
	switch (thePriority)
	{
	case TOPPLANT_ONLY_NORMAL_POSITION: return aPlants.mNormalPlant;
	case TOPPLANT_ONLY_FLYING: return aPlants.mFlyingPlant;
	case TOPPLANT_ONLY_PUMPKIN: return aPlants.mPumpkinPlant;
	case TOPPLANT_ONLY_UNDER_PLANT: return aPlants.mUnderPlant;
	case TOPPLANT_BUNGEE_ORDER:
	case TOPPLANT_CATAPULT_ORDER:
	case TOPPLANT_ANY:
		if (aPlants.mFlyingPlant) return aPlants.mFlyingPlant;
		if (aPlants.mNormalPlant) return aPlants.mNormalPlant;
		return aPlants.mPumpkinPlant ? aPlants.mPumpkinPlant : aPlants.mUnderPlant;
	case TOPPLANT_ZEN_TOOL_ORDER:
	case TOPPLANT_EATING_ORDER:
		if (thePriority == TOPPLANT_ZEN_TOOL_ORDER && aPlants.mFlyingPlant)
			return aPlants.mFlyingPlant;
		if (aPlants.mPumpkinPlant)
			return aPlants.mPumpkinPlant;
		return aPlants.mNormalPlant ? aPlants.mNormalPlant : aPlants.mUnderPlant;
	case TOPPLANT_DIGGING_ORDER:
		return aPlants.mNormalPlant ? aPlants.mNormalPlant : aPlants.mUnderPlant;
	default:
		return nullptr;
	}
}

int Board::NumberZombiesInWave(int theWaveIndex)
{
	if (theWaveIndex < 0 || theWaveIndex >= mNumWaves || theWaveIndex >= MAX_ZOMBIE_WAVES)
		return 0;
	int aCount = 0;
	while (aCount < MAX_ZOMBIES_IN_WAVE && mZombiesInWave[theWaveIndex][aCount] != ZombieType::ZOMBIE_INVALID)
		++aCount;
	return aCount;
}

void Board::ShowCoinBank(int theDuration)
{
	mCoinBankFadeCount = theDuration;
}

Zombie* Board::ZombieGet(ZombieID theZombieID)
{
	return mZombies.DataArrayGet((unsigned int)theZombieID);
}

int Board::GetIceZPos(int theRow)
{
	return MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, theRow, GROUND_LAYER_ICE);
}

bool Board::IsZombieWaveDistributionOk()
{
	if (!mApp->IsAdventureMode())
		return true;
	if (mNumWaves < 0 || mNumWaves > MAX_ZOMBIE_WAVES)
		return false;

	const int aTypeCount = PVZArray::GetZombieTypeCount();
	std::vector<unsigned char> aSpawned(aTypeCount);
	for (int aWave = 0; aWave < mNumWaves; ++aWave)
	{
		for (ZombieType aType : mZombiesInWave[aWave])
		{
			if (aType == ZombieType::ZOMBIE_INVALID)
				break;
			if ((unsigned int)aType < aSpawned.size())
				aSpawned[aType] = true;
		}
	}
	for (int i = 0; i < aTypeCount; ++i)
	{
		if (i != ZombieType::ZOMBIE_YETI && !aSpawned[i] && CanZombieSpawnOnLevel((ZombieType)i, mLevel))
			return false;
	}
	return true;
}

bool Board::IsZombieTypePoolOnly(ZombieType theZombieType)
{
	return theZombieType == ZombieType::ZOMBIE_SNORKEL || theZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER;
}

bool Board::IsZombieTypeSpawnedOnly(ZombieType theZombieType)
{
	return theZombieType == ZombieType::ZOMBIE_BACKUP_DANCER ||
		theZombieType == ZombieType::ZOMBIE_BOBSLED || theZombieType == ZombieType::ZOMBIE_IMP;
}

Plant* Board::ToolHitTest(int theX, int theY)
{
	HitResult aHit{};
	if (!MouseHitTest(theX, theY, &aHit) || aHit.mObjectType != GameObjectType::OBJECT_TYPE_PLANT)
		return nullptr;
	return ToolHitTestHelper(&aHit);
}

GridItem* Board::AddAGraveStone(int theGridX, int theGridY)
{
	GridItem* aGrave = mGridItems.DataArrayAlloc();
	if (!aGrave)
		return nullptr;

	aGrave->mGridItemType = GridItemType::GRIDITEM_GRAVESTONE;
	aGrave->mGridX = theGridX;
	aGrave->mGridY = theGridY;
	aGrave->mGridItemCounter = -Sexy::Rand(50);
	aGrave->mRenderOrder = MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, theGridY, GRAVESTONE_LAYER_STONES);
	return aGrave;
}

int Board::CountZombieByType(ZombieType theZombieType)
{
	int aCount = 0;
	Zombie* aZombie = nullptr;
	while (IterateZombies(aZombie))
	{
		if (aZombie->mZombieType == theZombieType)
			++aCount;
	}
	return aCount;
}

Zombie* Board::GetWinningZombie()
{
	Zombie* aZombie = nullptr;
	while (IterateZombies(aZombie))
	{
		if (aZombie->mFromWave == Zombie::ZOMBIE_WAVE_WINNER)
			return aZombie;
	}
	return nullptr;
}

bool Board::IsLastStandFinalStage()
{
	return mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_LAST_STAND && mChallenge->mSurvivalStage == LAST_STAND_FLAGS - 1;
}

void Board::OffsetYForPlanting(int& theY, SeedType theSeedType)
{
	if (Plant::IsFlying(theSeedType) || theSeedType == SeedType::SEED_GRAVEBUSTER)
		theY += 15;
	if (theSeedType == SeedType::SEED_SPIKEWEED || theSeedType == SeedType::SEED_SPIKEROCK)
		theY -= 15;
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN && mBackground == BackgroundType::BACKGROUND_GREENHOUSE)
		theY -= 25;
}

Reanimation* Board::CreateRakeReanim(float theRakeX, float theRakeY, int theRenderOrder)
{
	Reanimation* aRake = mApp->AddReanimation(theRakeX + 20.0f, theRakeY, theRenderOrder, ReanimationType::REANIM_RAKE);
	if (aRake)
	{
		aRake->mAnimRate = 0.0f;
		aRake->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
		aRake->mIsAttachment = true;
	}
	return aRake;
}

void Board::ResetFPSStats()
{
	mStartDrawTime = mIntervalDrawTime = GetTickCount();
	mDrawCount = mIntervalDrawCountStart = 1;
}

GridItem* Board::GetCraterAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_CRATER, theGridX, theGridY);
}

GridItem* Board::GetGraveStoneAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_GRAVESTONE, theGridX, theGridY);
}

GridItem* Board::GetLadderAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_LADDER, theGridX, theGridY);
}

GridItem* Board::GetScaryPotAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_SCARY_POT, theGridX, theGridY);
}

GridItem* Board::GetSquirrelAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_SQUIRREL, theGridX, theGridY);
}

GridItem* Board::GetZenToolAt(int theGridX, int theGridY)
{
	return GetGridItemAt(GridItemType::GRIDITEM_ZEN_TOOL, theGridX, theGridY);
}

void Board::SetDaisyMode(bool theEnableDaisy)
{
	mApp->PlaySample(Sexy::GetSoundById(Sexy::SOUND_LOADINGBAR_FLOWER_ID));
	mDaisyMode = mApp->mDaisyMode = theEnableDaisy;
}

void Board::SetSukhbirMode(bool theEnableSukhbir)
{
	mApp->PlaySample(Sexy::GetSoundById(Sexy::SOUND_SUKHBIR_ID));
	mSukhbirMode = mApp->mSukhbirMode = theEnableSukhbir;
}
