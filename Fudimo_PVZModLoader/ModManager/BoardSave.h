#pragma once
#include <stdint.h>
class ModInformation;
class SaveGameContext;
class IBoardSave;
class Board;

namespace BoardSave
{
	using Stage = bool (*)(IBoardSave*, Board*, const uint8_t*, int);
	bool Register(ModInformation* theMod, const char* theName, int theVersion, IBoardSave* theSave, Stage stage = nullptr);
	bool Sync(SaveGameContext* theSave, Board* theBoard);
	void Restore(Board* theBoard);
	void Clear();
	bool HasSaves();
}
