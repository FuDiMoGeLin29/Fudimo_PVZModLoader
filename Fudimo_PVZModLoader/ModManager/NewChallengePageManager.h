#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewChallengePage.h"

namespace NewChallengePageManager
{
	ChallengePage Register(INewChallengePage* thePage, ModInformation* theMod);
	int Count();
	bool Registered(int thePage);
	const char* Title(int thePage);
	const char* Label(int thePage);
	void Notify(ChallengeScreen* theScreen, int thePage, bool theEntering);
	bool Notifying(const ChallengeScreen* theScreen);
}
