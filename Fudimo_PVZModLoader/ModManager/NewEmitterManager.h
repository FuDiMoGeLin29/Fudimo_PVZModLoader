#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewEmitter.h"
#include "../ModInterface/INewParticleField.h"
#include "../ModInterface/INewCurve.h"

namespace NewEmitterManager
{
	EmitterType Register(INewEmitter* theEmitter, ModInformation* theMod);
	ParticleFieldType Register(INewParticleField* theField, ModInformation* theMod);
	TodCurves Register(INewCurve* theCurve, ModInformation* theMod);
	bool Init();
	void OnLoaded(TodParticleEmitter* theEmitter);
}
