#pragma once
#include "Image.h"
#include "Font.h"
#include "ButtonListener.h"
#include "DialogButton.h"
#include "std_string_PVZ.h"
#include "SexyVector.h"

class LawnStoneButton : public Sexy::DialogButton
{
public:
	//LawnStoneButton(Sexy::Image* theComponentImage, int theId, Sexy::ButtonListener* theListener) : DialogButton(theComponentImage, theId, theListener);

	//virtual void			Draw(Sexy::Graphics* g);
	void					SetLabel(const SexyString& theLabel);
};

class NewLawnButton : public Sexy::DialogButton
{
public:
	Sexy::Font* mHiliteFont;            //+0x138
	int						mTextDownOffsetX;       //+0x13C
	int						mTextDownOffsetY;       //+0x140
	int						mButtonOffsetX;			//+0x144
	int						mButtonOffsetY;			//+0x148
	bool					mUsePolygonShape;		//+0x14C
	Sexy::SexyVector2		mPolygonShape[4];		//+0x150

public:
	NewLawnButton(Sexy::Image* theComponentImage, int theId, Sexy::ButtonListener* theListener);
	//virtual ~NewLawnButton();

	//virtual void			Draw(Sexy::Graphics* g);
	//virtual bool			IsPointVisible(int x, int y);
	void					SetLabel(const SexyString& theLabel);
};

LawnStoneButton* MakeButton(int theId, Sexy::ButtonListener* theListener, const std_string_PVZ& theText);
NewLawnButton* MakeNewButton(int theId, Sexy::ButtonListener* theListener, const std_string_PVZ& theText, Sexy::Font* theFont, Sexy::Image* theImageNormal, Sexy::Image* theImageOver, Sexy::Image* theImageDown);