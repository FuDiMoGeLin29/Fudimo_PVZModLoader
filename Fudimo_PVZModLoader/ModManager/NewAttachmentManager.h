#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewAttachEffect.h"

class EffectSystem;
namespace NewAttachmentManager
{
	EffectType Register(INewAttachEffect* theEffect, ModInformation* theMod);
	void AfterLoad(EffectSystem* theEffects);
	bool Init();
}
