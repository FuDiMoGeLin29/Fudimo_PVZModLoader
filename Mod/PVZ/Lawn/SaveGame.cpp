#include "SaveGame.h"
#include "Board.h"
#include "LawnApp.h"
#include "../TodLib/EffectSystem.h"
#include "../TodLib/Trail.h"

void SaveGameContext::SyncBytes(void* theDest, int theReadSize)
{
	uintptr_t func = 0x4813D0;
	_asm
	{
		mov esi, theReadSize;
		mov eax, theDest;
		mov ecx, this;
		call func;
	}
}

void SaveGameContext::SyncInt(int& theInt)
{
	uintptr_t func = 0x481470;
	int* thePtr = &theInt;
	_asm
	{
		mov esi, thePtr;
		mov eax, this;
		call func;
	}
}

int SaveGameContext::ByteLeftToRead()
{
	const int aBits = mBuffer.mDataBitSize - mBuffer.mReadBitPos;
	return aBits > 0 ? 1 + (aBits - 1) / 8 : 0;
}

void SaveGameContext::SyncUint(unsigned int& theInt)
{
	SyncInt(reinterpret_cast<int&>(theInt));
}

void SyncTrail(Board* theBoard, Trail* theTrail, SaveGameContext& theContext)
{
	theContext.SyncTrailDef(theTrail->mDefinition);
	if (theContext.mReading)
		theTrail->mTrailHolder = theBoard->mApp->mEffectSystem->mTrailHolder;
}
