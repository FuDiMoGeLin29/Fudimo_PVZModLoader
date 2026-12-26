#pragma once

class ModInformation;
class INewTypingCheck;

namespace NewTypingCheckManager
{
	bool Register(INewTypingCheck* theCheck, ModInformation* theMod);
	bool Init();
	bool Enabled();
	void Reset();
}
