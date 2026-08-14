#pragma once
#include <stdint.h>

class ExtraClassManager
{ 
private:
	uint8_t* mProjectileExtraClassData;
	uint8_t* mReanimationExtraClassData;
public:
	ExtraClassManager() : 
		mProjectileExtraClassData(nullptr),
		mReanimationExtraClassData(nullptr)
	{}
	static void Init();
	uint8_t* getProjectileExtraClassData();

	uint8_t* getReanimationExtraClassData();
};

extern ExtraClassManager* gExtraClassManager;