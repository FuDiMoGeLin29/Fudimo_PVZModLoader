#include "Board.h"
#include "Cutscene.h"
#include "LawnApp.h"
#include "Resources.h"
#include "LawnDialog.h"
#include "GameButton.h"
#include "SeedChooserScreen.h"
#include "ChallengeScreen.h"
#include "../SexyAppFramework/WidgetManager.h"

using namespace Sexy;

namespace
{
	// Read the same timing variables as AnimateBoard and ZombieWonClick.
	const int& TimePanRightEnd = *reinterpret_cast<const int*>(0x6A4FFC);
	const int& TimeSeedChoserSlideOnEnd = *reinterpret_cast<const int*>(0x6AA230);
	const int& TimeSeedChoserSlideOffStart = *reinterpret_cast<const int*>(0x6AA234);
	const int& LostTimeEnd = *reinterpret_cast<const int*>(0x6AA294);
	constexpr int LostTimePanRightStart = 1500;
}

CutScene::~CutScene()
{
	delete mUpsellChallengeScreen;
	mApp->mMuteSoundsForCutscene = false;
}

void CutScene::StartSeedChooser()
{
	mApp->mSeedChooserScreen->mMouseVisible = true;
	mSeedChoosing = true;
	mApp->mWidgetManager->SetFocus(mApp->mSeedChooserScreen);
}

void CutScene::EndSeedChooser()
{
	mApp->mSeedChooserScreen->mMouseVisible = false;
	mSeedChoosing = false;
	mCutsceneTime = mCrazyDaveTime + TimeSeedChoserSlideOnEnd + 10;
	mApp->mWidgetManager->SetFocus(mBoard);
}

int CutScene::CalcPosition(int theTimeStart, int theTimeEnd, int thePositionStart, int thePositionEnd)
{
	return TodAnimateCurve(theTimeStart, theTimeEnd, mCutsceneTime, thePositionStart, thePositionEnd, CURVE_EASE_IN_OUT);
}

bool CutScene::IsSurvivalRepick()
{
    uintptr_t func = 0x43A710;
    bool result;

    _asm
    {
        mov edx, this;
        call func;
        mov result, al;
    }
    return result;
}

bool CutScene::IsInShovelTutorial()
{
	return IsInShovelToturial();
}

bool CutScene::IsAfterSeedChooser()
{
	return mCutsceneTime > mCrazyDaveTime + TimeSeedChoserSlideOffStart;
}

bool CutScene::IsShowingCrazyDave()
{
	return mApp->mGameScene == SCENE_LEVEL_INTRO && mCrazyDaveTime > 0 && mCutsceneTime < mCrazyDaveTime + TimePanRightEnd;
}

bool CutScene::Is2x2Zombie(ZombieType theZombieType)
{
	return theZombieType == ZOMBIE_GARGANTUAR || theZombieType == ZOMBIE_REDEYE_GARGANTUAR;
}

bool CutScene::ShowZombieWalking()
{
	return mCutsceneTime > LostTimePanRightStart;
}

bool CutScene::IsCutSceneOver()
{
	return mCutsceneTime >= LostTimeEnd;
}

void CutScene::MouseDown(int theX, int theY)
{
	// Neither coordinate is read by the optimized 1051 entry point at 0x43CE00.
	MouseDown();
}

bool CutScene::ShouldRunUpsellBoard()
{
	return !mUpsellHideBoard && (mApp->mGameMode == GAMEMODE_UPSELL || mApp->mGameMode == GAMEMODE_INTRO);
}

void CutScene::AddUpsellZombie(ZombieType theZombieType, int thePixelX, int theGridY)
{
	Zombie* aZombie = mBoard->AddZombieInRow(theZombieType, theGridY, 0);
	if (!aZombie)
		return;

	aZombie->mPosX = static_cast<float>(thePixelX);
	aZombie->mPosY = aZombie->GetPosYBasedOnRow(theGridY);
	aZombie->SetRow(theGridY);
	aZombie->mX = thePixelX;
	aZombie->mY = static_cast<int>(aZombie->mPosY);
}
