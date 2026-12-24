#pragma once
#include "../PVZForward.h"
#include "../std_string_PVZ.h"

class TypingCheck
{
public:
	std_string_PVZ mPhrase;	// +0x0
	std_string_PVZ mRecentTyping;	// +0x1C

	TypingCheck(const std_string_PVZ& thePhrase);  // 0x51C470
	void SetPhrase(const std_string_PVZ& thePhrase);  // 0x51C4D0
	void AddChar(char theChar);  // 0x51C510
	bool Check(Sexy::KeyCode theKey);  // 0x51C5A0
};
