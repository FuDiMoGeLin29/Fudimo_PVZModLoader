// Link this file against the Mod SDK only. These functions execute inside 1051.
#include "PVZ/PVZ.h"
#include "PVZ/Lawn/AlmanacDialog.h"
#include <type_traits>

static_assert(std::is_same<decltype(&Board::IterateGridItems), bool (Board::*)(GridItem*&)>::value);
static_assert(std::is_same<decltype(&Board::IterateParticleSystems), bool (Board::*)(TodParticleSystem*&)>::value);

extern "C" __declspec(dllexport) void CheckImports(AlmanacDialog* dialog, Challenge* challenge, GridItem* item, LawnMower* mower)
{
	int x = 0, y = 0;
	ZombieType z = AlmanacDialog::GetZombieType(0);
	dialog->ShowPlant(SEED_PEASHOOTER);
	dialog->ShowZombie(z);
	dialog->GetZombiePosition(z, x, y);
	challenge->InitZombieWavesFromList(&z, 1);
	item->GridItemInitialize(x, y, GRIDITEM_GRAVESTONE);
	mower->LawnMowerInitialize(y, LAWNMOWER_LAWN);
}

// The template must ship the complete import library, even when a sample does not use every export.
extern "C" __declspec(dllexport) void CheckObjectImports(Board* b, LawnApp* app, GameObjectType type)
{
	ModGameObject* object = b->AddGameObject(type, 0, 0);
	b->GameObjectTryToGet(b->GameObjectGetID(object));
	b->IterateGameObjects(object);
	b->SetPoolEffectType(b->GetPoolEffectType());
	b->SetCutSceneType(b->GetCutSceneType());
	b->DisplayAdvice(ADVICE_NONE);
	b->StartCrazyDaveDialog(b->GetCrazyDaveDialogType(), b->GetCrazyDaveDialogStep());
	b->AdvanceCrazyDaveDialog();
	b->StopCrazyDaveDialog();
	app->ShowGameScene(SCENE_MENU);
	app->GetGameSceneWidget();
	app->KillGameScene();
	Sexy::ResolveModResource(Sexy::RESOURCE_ID_MAX, Sexy::ResType_Image);
}

// Compile these expressions with the actual Mod headers, not the loader's raw arrays.
static_assert(sizeof(Board) == 0x57B0 && sizeof(CursorObject) == 0x4C);
static_assert(offsetof(Board, mGridSquareType) == 0x168 && offsetof(Board, mGridCelLook) == 0x240);
static_assert(offsetof(Board, mGridCelOffset) == 0x318 && offsetof(Board, mGridCelFog) == 0x4C8);
static_assert(offsetof(Board, mPlantRow) == 0x5D8 && offsetof(Board, mRowPickingArray) == 0x654);
static_assert(offsetof(Board, mZombieAllowed) == 0x54D4 && offsetof(Board, mFwooshID) == 0x5624);
static_assert(sizeof(ZombiePicker) == 0x110 && offsetof(ZombiePicker, mAllWavesZombieTypeCount) == 0x8C);
static_assert(offsetof(SeedChooserScreen, mChosenSeeds) == 0xA4 && offsetof(ChallengeScreen, mChallengeButtons) == 0xA0);
static_assert(offsetof(PlayerInfo, mChallengeRecords) == 0x30 && sizeof(Sexy::DSoundManager) == 0x30A0);
static_assert(sizeof(Sexy::Font) == 0x14 && NUM_CURSOR_TYPES == 18);

extern "C" __declspec(dllexport) int CheckArrays(Board* b, SeedChooserScreen* seeds, PlayerInfo* player, int x, int y, int type)
{
	if (!b->mGridSquareType.Contains(x, y)) return -1;
	const Board* cb = b;
	GridSquareType ground = cb->mGridSquareType[x][y];
	b->mGridSquareType[x][y] = ground;
	b->mGridCelLook[x][y] += 2;
	b->mGridCelOffset[x][y][1] = cb->mGridCelOffset[x][y][0];
	b->mGridCelFog[x][y + 1] = 100;
	b->mPlantRow[y] = PLANTROW_NORMAL;
	b->mZombieAllowed[type] = true;
	b->mRowPickingArray[y].mWeight = 1;
	seeds->mChosenSeeds[type].mX = 20;
	++player->mChallengeRecords[type];
	ZombiePicker picker;
	picker.mZombieTypeCount[type] = 1;
	ZombiePicker copy = picker;
	copy.mAllWavesZombieTypeCount[type] += 2;
	return copy.mZombieTypeCount[type] + copy.mAllWavesZombieTypeCount[type] + cb->mGridCelFog[x][y + 1];
}
