#pragma once
#include <stdint.h>

class ExtraClassManager
{ 
private:
	uint8_t* mProjectileExtraClassData;
	uint8_t* mReanimationExtraClassData;
	uint8_t* mPlantExtraClassData;
public:
	ExtraClassManager() : 
		mProjectileExtraClassData(nullptr),
		mReanimationExtraClassData(nullptr),
		mPlantExtraClassData(nullptr)
	{}
	static void Init();
	uint8_t* getProjectileExtraClassData();

	uint8_t* getReanimationExtraClassData();

	uint8_t* getPlantExtraClassData();
};

extern ExtraClassManager* gExtraClassManager;