#include "Attachment.h"
#include "EffectSystem.h"
#include "TodParticle.h"
#include "Trail.h"

EffectSystem* const& gEffectSystem = *reinterpret_cast<EffectSystem**>(0x6A9EB8);

static Attachment* TryToGetAttachment(AttachmentID theAttachmentID)
{
	if (theAttachmentID == ATTACHMENTID_NULL || !gEffectSystem || !gEffectSystem->mAttachmentHolder)
		return nullptr;
	return gEffectSystem->mAttachmentHolder->mAttachments.DataArrayTryToGet(theAttachmentID);
}

Attachment::Attachment() : mNumEffects(0), mDead(false)
{
}

Attachment::~Attachment()
{
	AttachmentDie();
}

void Attachment::CrossFade(const char* theCrossFadeName)
{
	// The no-argument entry at 0x404B20 is specialized for "FadeOut".
	if (!theCrossFadeName || !gEffectSystem || !gEffectSystem->mParticleHolder)
		return;

	auto& aSystems = gEffectSystem->mParticleHolder->mParticleSystems;
	for (int i = 0; i < mNumEffects; ++i)
	{
		const AttachEffect& anEffect = mEffectArray[i];
		if (anEffect.mEffectType == EFFECT_PARTICLE)
		{
			if (TodParticleSystem* aSystem = aSystems.DataArrayTryToGet(anEffect.mEffectID))
				aSystem->CrossFade(theCrossFadeName);
		}
	}
}

void AttachmentHolder::InitializeHolder()
{
	mAttachments.DataArrayInitialize(1024, "attachments");
}

void AttachmentHolder::DisposeHolder()
{
	mAttachments.DataArrayDispose();
}

Attachment* AttachmentHolder::AllocAttachment()
{
	return mAttachments.DataArrayAlloc();
}

AttachEffect* AttachReanim(AttachmentID& theAttachmentID, Reanimation* theReanimation, float theOffsetX, float theOffsetY)
{
	uintptr_t func = 0x4055D0;
	AttachEffect* result;

	_asm
	{
		push theOffsetY;
		push theOffsetX;
		mov esi, theReanimation;
		mov edi, theAttachmentID;
		call func;
		add esp, 0x08;
		mov result, eax;
	}
	return result;
}

void AttachmentDie(AttachmentID& theAttachmentID)
{
	uintptr_t func = 0x4053E0;

	_asm
	{
		mov esi, theAttachmentID;
		call func;
	}
}

Reanimation* FindReanimAttachment(AttachmentID& theAttachmentID)
{
	uintptr_t func = 0x405480;
	Reanimation* result;

	_asm
	{
		mov eax, theAttachmentID;
		call func;
		mov result, eax;
	}
	return result;
}

AttachEffect* AttachTrail(AttachmentID& theAttachmentID, Trail* theTrail, float theOffsetX, float theOffsetY)
{
	if (!theTrail || !theTrail->mTrailHolder || theTrail->mIsAttachment || !gEffectSystem ||
		!gEffectSystem->mAttachmentHolder || IsFullOfAttachments(theAttachmentID))
		return nullptr;

	const unsigned int aTrailID = theTrail->mTrailHolder->mTrails.DataArrayGetID(theTrail);
	AttachEffect* anEffect = CreateEffectAttachment(theAttachmentID, EFFECT_TRAIL, aTrailID, theOffsetX, theOffsetY);
	if (anEffect)
		theTrail->mIsAttachment = true;
	return anEffect;
}

void AttachmentPropogateColor(AttachmentID theAttachmentID, const Sexy::Color& theColor, bool theEnableAdditiveColor,
	const Sexy::Color& theAdditiveColor, bool theEnableOverlayColor, const Sexy::Color& theOverlayColor)
{
	if (Attachment* anAttachment = TryToGetAttachment(theAttachmentID))
		anAttachment->PropogateColor(theColor, theEnableAdditiveColor, theAdditiveColor, theEnableOverlayColor, theOverlayColor);
}

void AttachmentOverrideColor(AttachmentID theAttachmentID, const Sexy::Color& theColor)
{
	if (Attachment* anAttachment = TryToGetAttachment(theAttachmentID))
		anAttachment->OverrideColor(theColor);
}

void AttachmentOverrideScale(AttachmentID theAttachmentID, float theScale)
{
	if (Attachment* anAttachment = TryToGetAttachment(theAttachmentID))
		anAttachment->OverrideScale(theScale);
}

void AttachmentCrossFade(AttachmentID& theAttachmentID, const char* theCrossFadeName)
{
	if (Attachment* anAttachment = TryToGetAttachment(theAttachmentID))
		anAttachment->CrossFade(theCrossFadeName);
}

bool IsFullOfAttachments(AttachmentID& theAttachmentID)
{
	Attachment* anAttachment = TryToGetAttachment(theAttachmentID);
	return anAttachment && !anAttachment->mDead && anAttachment->mNumEffects >= MAX_EFFECTS_PER_ATTACHMENT;
}
