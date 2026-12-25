#include "SeedChooserScreen.h"
#include "Board.h"
#include "GameButton.h"
#include "LawnApp.h"
#include "Plant.h"
#include "ToolTipWidget.h"
#include "../SexyAppFramework/MTRand.h"
#include "../SexyAppFramework/WidgetManager.h"
#include <limits.h>

bool SeedChooserScreen::DisplayRepickWarningDialog(const char* theMessage)
{
    uintptr_t func = 0x485340;
    bool result;

    _asm
    {
        mov eax, theMessage;
        mov ecx, this;
        call func;
        mov result, al;
    }
    return result;
}

bool SeedChooserScreen::PickedPlantType(SeedType theSeedType)
{
    uintptr_t func = 0x486CE0;
    bool result;

    _asm
    {
        mov edi, theSeedType;
        mov ecx, this;
        call func;
        mov result, al;
    }
    return result;
}

SeedChooserScreen::SeedChooserScreen() :
	Sexy::Widget(NativeConstructor{})
{
	uintptr_t func = 0x483380;
	_asm
	{
		push this
		call func
	}
}

static_assert(sizeof(SeedChooserScreen) == 0xD40);

void SeedChooserScreen::CrazyDavePickSeeds()
{
	uintptr_t func = 0x483F70;
	_asm
	{
		push this
		call func
	}
}

bool SeedChooserScreen::Has7Rows()
{
	uintptr_t func = 0x484220;
	bool result;
	_asm
	{
		push this
		call func
		mov result, al
	}
	return result;
}

void SeedChooserScreen::GetSeedPositionInChooser(int theIndex, int& x, int& y)
{
	uintptr_t func = 0x484400;
	_asm
	{
		mov ebx, x
		mov ecx, theIndex
		mov edi, this
		push y
		call func
	}
}

void SeedChooserScreen::GetSeedPositionInBank(int theIndex, int& x, int& y)
{
	uintptr_t func = 0x484480;
	_asm
	{
		mov edi, theIndex
		mov esi, this
		push y
		push x
		call func
	}
}

unsigned int SeedChooserScreen::SeedNotRecommendedToPick(SeedType theSeedType)
{
	uintptr_t func = 0x4845E0;
	unsigned int result;
	_asm
	{
		mov esi, theSeedType
		push this
		call func
		mov result, eax
	}
	return result;
}

bool SeedChooserScreen::SeedNotAllowedDuringTrial(SeedType theSeedType)
{
	uintptr_t func = 0x484640;
	bool result;
	_asm
	{
		mov ebx, theSeedType
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void SeedChooserScreen::UpdateViewLawn()
{
	uintptr_t func = 0x484C30;
	_asm
	{
		push this
		call func
	}
}

void SeedChooserScreen::LandFlyingSeed(ChosenSeed& theChosenSeed)
{
	uintptr_t func = 0x484FD0;
	_asm
	{
		mov eax, theChosenSeed
		mov ecx, this
		call func
	}
}

void SeedChooserScreen::UpdateCursor()
{
	uintptr_t func = 0x485040;
	_asm
	{
		mov eax, this
		call func
	}
}

bool SeedChooserScreen::FlyersAreComming()
{
	uintptr_t func = 0x485370;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

bool SeedChooserScreen::FlyProtectionCurrentlyPlanted()
{
	uintptr_t func = 0x4853D0;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

bool SeedChooserScreen::CheckSeedUpgrade(SeedType theSeedTypeTo, SeedType theSeedTypeFrom)
{
	uintptr_t func = 0x485420;
	bool result;
	_asm
	{
		mov ecx, theSeedTypeFrom
		push theSeedTypeTo
		push this
		call func
		mov result, al
	}
	return result;
}

void SeedChooserScreen::OnStartButton()
{
	uintptr_t func = 0x485600;
	_asm
	{
		mov eax, this
		call func
	}
}

void SeedChooserScreen::PickRandomSeeds()
{
	uintptr_t func = 0x4859B0;
	_asm
	{
		push this
		call func
	}
}

SeedType SeedChooserScreen::SeedHitTest(int x, int y)
{
	uintptr_t func = 0x485D80;
	SeedType result;
	_asm
	{
		mov esi, this
		push y
		push x
		call func
		mov result, eax
	}
	return result;
}

SeedType SeedChooserScreen::FindSeedInBank(int theIndexInBank)
{
	uintptr_t func = 0x485E20;
	SeedType result;
	_asm
	{
		mov esi, this
		push theIndexInBank
		call func
		mov result, eax
	}
	return result;
}

void SeedChooserScreen::ClickedSeedInBank(ChosenSeed& theChosenSeed)
{
	uintptr_t func = 0x485E90;
	_asm
	{
		mov eax, this
		push theChosenSeed
		call func
	}
}

void SeedChooserScreen::ClickedSeedInChooser(ChosenSeed& theChosenSeed)
{
	uintptr_t func = 0x486030;
	_asm
	{
		mov eax, this
		push theChosenSeed
		call func
	}
}

void SeedChooserScreen::CancelLawnView()
{
	uintptr_t func = 0x486600;
	_asm
	{
		mov ecx, this
		call func
	}
}

void SeedChooserScreen::UpdateImitaterButton()
{
	uintptr_t func = 0x4866E0;
	_asm
	{
		push this
		call func
	}
}

void SeedChooserScreen::CloseSeedChooser()
{
	uintptr_t func = 0x486D20;
	_asm
	{
		mov ebx, this
		call func
	}
}

void SeedChooserScreen::UpdateAfterPurchase()
{
	uintptr_t func = 0x486F10;
	_asm
	{
		push this
		call func
	}
}

int SeedChooserScreen::PickFromWeightedArrayUsingSpecialRandSeed(TodWeightedArray* theArray, int theCount, Sexy::MTRand& theLevelRNG)
{
	int aTotalWeight = 0;
	for (int i = 0; i < theCount; ++i)
	{
		const int aWeight = theArray[i].mWeight;
		if (aWeight < 0 || aWeight > INT_MAX - aTotalWeight)
			return -1;
		aTotalWeight += aWeight;
	}
	if (aTotalWeight == 0)
		return -1;

	int aPick = static_cast<int>(theLevelRNG.Next(static_cast<unsigned long>(aTotalWeight)));
	for (int i = 0; i < theCount; ++i)
	{
		aPick -= theArray[i].mWeight;
		if (aPick < 0)
			return theArray[i].mItem;
	}
	return -1;
}

void SeedChooserScreen::EnableStartButton(bool theEnabled)
{
	mStartButton->SetDisabled(!theEnabled);
	mStartButton->mColors[GameButton::COLOR_LABEL] = theEnabled ? Sexy::Color(255, 255, 255) : Sexy::Color(64, 64, 64);
}

void SeedChooserScreen::RemoveToolTip()
{
	mToolTip->mVisible = false;
	mToolTipSeed = SEED_NONE;
}

void SeedChooserScreen::ShowToolTip()
{
	if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive || mApp->GetDialogCount() > 0 || mChooseState == CHOOSE_VIEW_LAWN)
	{
		RemoveToolTip();
		return;
	}
	if (mSeedsInFlight > 0)
		return;

	if (mImitaterButton && mImitaterButton->IsMouseOver() && mMouseVisible)
	{
		mToolTipSeed = SEED_NONE;
		mToolTip->SetLabel(Plant::GetToolTip(SEED_IMITATER));
		mToolTip->SetTitle(Plant::GetNameString(SEED_IMITATER));
		mToolTip->SetWarningText("");
		mToolTip->mX = mImitaterButton->mX + (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2;
		mToolTip->mY = mImitaterButton->mY - mToolTip->mHeight;
		mToolTip->mVisible = true;
		return;
	}

	const SeedType aType = SeedHitTest(mLastMouseX, mLastMouseY);
	if (aType < 0)
	{
		RemoveToolTip();
		return;
	}
	if (aType == mToolTipSeed && mToolTip->mVisible)
		return;

	// SeedHitTest only returns allocated slots. ExpandChosenSeeds stores extra cards after the full screen.
	const ChosenSeed& aSeed = aType < NUM_SEED_TYPES ? mChosenSeeds[aType] :
		reinterpret_cast<ChosenSeed*>(this + 1)[aType - NUM_SEED_TYPES];
	const unsigned int aFlags = SeedNotRecommendedToPick(aType);
	const char* aWarning = "";
	if (SeedNotAllowedToPick(aType))
		aWarning = "[NOT_ALLOWED_ON_THIS_LEVEL]";
	else if (SeedNotAllowedDuringTrial(aType))
		aWarning = "[FULL_VERSION_ONLY]";
	else if (aSeed.mSeedState == SEED_IN_BANK && aSeed.mCrazyDavePicked)
		aWarning = "[CRAZY_DAVE_WANTS]";
	else if (aFlags)
		aWarning = (aFlags & (1U << NOT_RECOMMENDED_NOCTURNAL)) ? "[NOCTURNAL_WARNING]" : "[NOT_RECOMMENDED_FOR_LEVEL]";

	mToolTip->SetWarningText(aWarning);
	const SeedType anImitater = aType == SEED_IMITATER ? aSeed.mImitaterType : SEED_NONE;
	mToolTip->SetTitle(Plant::GetNameString(aType, anImitater));
	mToolTip->SetLabel(Plant::GetToolTip(anImitater != SEED_NONE ? anImitater : aType));

	int aSeedX, aSeedY;
	if (aSeed.mSeedState == SEED_IN_BANK)
		GetSeedPositionInBank(aSeed.mSeedIndexInBank, aSeedX, aSeedY);
	else
		GetSeedPositionInChooser(aType, aSeedX, aSeedY);

	int aLeft = aSeedX + (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2;
	if (aLeft > WIDE_BOARD_WIDTH - mToolTip->mWidth)
		aLeft = WIDE_BOARD_WIDTH - mToolTip->mWidth;
	mToolTip->mX = aLeft < 0 ? 0 : aLeft;
	mToolTip->mY = aSeedY + SEED_PACKET_HEIGHT;
	mToolTip->mVisible = true;
	mToolTipSeed = aType;
}
