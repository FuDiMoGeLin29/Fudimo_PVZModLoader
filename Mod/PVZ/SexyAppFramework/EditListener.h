#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class EditListener
{
public:

	virtual void EditWidgetText(int theId, const std_string_PVZ& theString);  // 0x4566F0
	virtual bool AllowKey(int theId, Sexy::KeyCode theKey);  // vftable + 0x4
	virtual bool AllowChar(int theId, char theChar);  // vftable + 0x8
	virtual bool AllowText(int theId, const std_string_PVZ& theText);  // vftable + 0xC
};
}
