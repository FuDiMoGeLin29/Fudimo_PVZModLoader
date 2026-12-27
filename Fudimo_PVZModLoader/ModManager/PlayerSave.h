#pragma once
#include <stdint.h>
class ModInformation;
class IPlayerSave;
class PlayerInfo;

namespace PlayerSave
{
	using Stage = bool (*)(IPlayerSave*, PlayerInfo*, const uint8_t*, int);
	bool Register(ModInformation* theMod, const char* theName, int theVersion, IPlayerSave* theSave, Stage stage = nullptr);
	bool Init();
}
