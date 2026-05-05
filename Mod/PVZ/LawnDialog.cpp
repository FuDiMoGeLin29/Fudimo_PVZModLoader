#include "LawnDialog.h"
#include "LawnApp.h"
#include "EffectSystem.h"

ReanimationWidget::ReanimationWidget()
{
	uintptr_t func = 0x4579A0;

	_asm
	{
		mov esi, this;
		call func;
	}
}

ReanimationWidget::~ReanimationWidget()
{
	uintptr_t func = 0x457A10;
	_asm
	{
		push this;
		call func;
	}
}

void ReanimationWidget::Dispose()
{
	if (mReanim)
	{
		mApp->mEffectSystem->mReanimationHolder->mReanimations.DataArrayFree(mReanim);
		mReanim = nullptr;
	}
}

void ReanimationWidget::AddReanimation(float x, float y, ReanimationType theReanimationType)
{
	TOD_ASSERT(mReanim == nullptr);

	mPosX = x;
	mPosY = y;
	mReanim = mApp->mEffectSystem->mReanimationHolder->AllocReanimation(x, y, 0, theReanimationType);
	mReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	mReanim->mIsAttachment = true;
	if (mReanim->TrackExists("anim_idle"))
		mReanim->SetFramesForLayer("anim_idle");

	Resize(x, y, 10, 10);
}
