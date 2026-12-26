#pragma once
class ModInformation;
class IPlayerSave;

namespace PlayerSave
{
	bool Register(ModInformation* theMod, const char* theName, int theVersion, IPlayerSave* theSave);
	bool Init();
}
