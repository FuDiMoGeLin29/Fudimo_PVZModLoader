#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewMessageStyle.h"

namespace NewMessageManager
{
	MessageStyle Register(INewMessageStyle* theStyle, ModInformation* theMod);
	AdviceType Register(INewAdvice* theAdvice, ModInformation* theMod);
	constexpr int FIRST_STYLE = MESSAGE_STYLE_ZEN_GARDEN_LONG + 1;
	inline NewTypeTable<INewAdvice, ModType::Advice, NUM_ADVICE_TYPES> gAdvice;
	inline NewTypeTable<INewMessageStyle, ModType::MessageStyle, FIRST_STYLE> gStyles;
	inline std::map<int, bool> gDisplayed;
	inline Board* gBoard = nullptr;
	inline void Begin(Board* board) { gBoard = board; gDisplayed.clear(); }
	bool* Displayed(Board* theBoard, int theType);
	bool Init();
}
