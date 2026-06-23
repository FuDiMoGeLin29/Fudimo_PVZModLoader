#pragma once
#include <stdint.h>

class ProjectileExtraClassManager
{ 
private:
	uint8_t* mProjectileExtraClassData;
public:
	static void Init();
	uint8_t* getProjectileExtraClassData();
};

extern ProjectileExtraClassManager* gProjectileExtraClassManager;