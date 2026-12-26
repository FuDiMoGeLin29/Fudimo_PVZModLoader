#pragma once
#include "../ModInterface/INewCursor.h"
#include <string>
#include <vector>

class ModInformation;

namespace NewCursorManager
{
	struct Registration
	{
		ModInformation* mMod;
		INewCursor* mCursor;
		std::string mId;
	};

	const std::vector<Registration>& GetRegistrations();
	CursorType GetType(const ModInformation* theMod, const char* theTypeId);
	CursorType Register(INewCursor* theCursor, ModInformation* theMod);
	void MarkRestored(CursorObject* theCursor);
	bool SetCursorType(Board* theBoard, CursorType theType);
	bool Init();
}
