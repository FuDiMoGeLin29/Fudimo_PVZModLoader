#pragma once
class Board;
class SaveGameContext;

namespace FieldTypeSave
{
	bool Sync(SaveGameContext* theSave, Board* theBoard);
	void Restore(SaveGameContext* theSave, Board* theBoard);
}
