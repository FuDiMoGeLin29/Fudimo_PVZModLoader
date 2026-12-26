#include "TodParticle.h"

int& gParticleDefCount = *reinterpret_cast<int*>(0x6A9F08);
TodParticleDefinition*& gParticleDefArray = *reinterpret_cast<TodParticleDefinition**>(0x6A9F0C);
int& gParticleParamArraySize = *reinterpret_cast<int*>(0x6A9F10);
ParticleParams*& gParticleParamArray = *reinterpret_cast<ParticleParams**>(0x6A9F14);

#include "Definition.h"
#include <stdint.h>

void TodParticleSystem::SystemMove(float theX, float theY)
{
	uintptr_t func = 0x518440;
	_asm
	{
		push theY;
		push theX;
		mov edi, this;
		call func;
	}
}

void TodParticleSystem::OverrideScale(float theScale)
{
	uintptr_t func = 0x518630;

	_asm
	{
		push theScale;
		mov edx, this;
		call func;
	}
}

void TodParticleSystem::OverrideColor(const char* theEmitterName, const Sexy::Color& theColor)
{
	uintptr_t func = 0x518560;

	_asm
	{
		push theColor;
		mov ebx, theEmitterName;
		push this;
		call func;
	}
}

void TodParticleSystem::OverrideImage(const char* theEmitterName, Sexy::Image* theImage)
{
	for (TodListNode<ParticleEmitterID>* aNode = mEmitterList.mHead; aNode != nullptr; aNode = aNode->mNext)
	{
		TodParticleEmitter* aEmitter = mParticleHolder->mEmitters.DataArrayGet((unsigned int)aNode->mValue);
		if (theEmitterName == nullptr || _stricmp(theEmitterName, aEmitter->mEmitterDef->mName) == 0)
			aEmitter->mImageOverride = theImage;
	}
}

TodParticleSystem* TodParticleHolder::AllocParticleSystem(float theX, float theY, int theRenderOrder, ParticleEffect theParticleEffect)
{
	uintptr_t func = 0x518A70;
	TodParticleSystem* result;
	_asm
	{
		push theParticleEffect;
		push theRenderOrder;
		push theY;
		push theX;
		mov esi, this;
		call func;
		mov result, eax;
	}
	return result;
}

float TodParticleEmitter::SystemTrackEvaluate(FloatParameterTrack& theTrack, ParticleSystemTracks theSystemTrack)
{
	return FloatTrackEvaluate(theTrack, mSystemTimeValue, mTrackInterp[theSystemTrack]);
}

float TodParticleEmitter::ParticleTrackEvaluate(FloatParameterTrack& theTrack, TodParticle* theParticle, ParticleTracks theParticleTrack)
{
	return FloatTrackEvaluate(theTrack, theParticle->mParticleTimeValue, theParticle->mParticleInterp[theParticleTrack]);
}

TodParticleSystem* TodParticleHolder::AllocParticleSystemFromDef(float theX, float theY, int theRenderOrder,
	TodParticleDefinition* theDefinition, ParticleEffect theParticleEffect)
{
	if (!theDefinition || theDefinition->mEmitterDefCount < 0 ||
		static_cast<unsigned int>(theDefinition->mEmitterDefCount) > DATA_ARRAY_SLOT_LIMIT - mEmitters.mSize ||
		!mEmitters.Reserve(mEmitters.mSize + theDefinition->mEmitterDefCount))
		return nullptr;

	TodParticleSystem* aSystem = mParticleSystems.DataArrayAlloc();
	if (aSystem)
	{
		aSystem->mParticleHolder = this;
		aSystem->TodParticleInitializeFromDef(theX, theY, theRenderOrder, theDefinition, theParticleEffect);
	}
	return aSystem;
}

bool TodParticleHolder::IsOverLoaded()
{
	constexpr unsigned int MAX_PARTICLES_SIZE = 900;
	return mParticleSystems.mSize > MAX_PARTICLES_SIZE || mEmitters.mSize > MAX_PARTICLES_SIZE || mParticles.mSize > MAX_PARTICLES_SIZE;
}
