#include "GameObject.h"
#include "LawnApp.h"

// Inlined in 1051, for example in Plant::Plant at 0x401B20 and SeedBank::SeedBank at 0x489000.
GameObject::GameObject()
{
	mApp = *reinterpret_cast<LawnApp**>(0x6A9F38);
	mBoard = mApp ? mApp->mBoard : nullptr;
	mX = 0;
	mY = 0;
	mWidth = 0;
	mHeight = 0;
	mVisible = true;
	mRow = -1;
	mRenderOrder = RENDER_LAYER_TOP;
}

bool GameObject::BeginDraw(Sexy::Graphics* g)
{
	if (!mVisible)
		return false;

	g->Translate(mX, mY);
	return true;
}

void GameObject::EndDraw(Sexy::Graphics* g)
{
	MakeParentGraphicsFrame(g);
}

void GameObject::MakeParentGraphicsFrame(Sexy::Graphics* g)
{
	g->Translate(-mX, -mY);
}
