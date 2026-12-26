#pragma once
class ModInformation;
class SaveGameContext;
class IBoardSave;
class Board;

namespace BoardSave
{
	bool Register(ModInformation* theMod, const char* theName, int theVersion, IBoardSave* theSave);
	bool Sync(SaveGameContext* theSave, Board* theBoard);
	void Restore(Board* theBoard);
	void Clear();
	bool HasSaves();
}
