#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewParticle.h"
#include "../ModInterface/INewTrail.h"

namespace NewEffectManager
{
	inline NewTypeTable<INewParticle, ModType::Particle, NUM_PARTICLES> gParticles;
	inline NewTypeTable<INewTrail, ModType::Trail, NUM_TRAILS> gTrails;
	ParticleEffect Register(INewParticle* theParticle, ModInformation* theMod);
	TrailType Register(INewTrail* theTrail, ModInformation* theMod);
	void AfterLoad(EffectSystem* effects);
	bool Init();
}
