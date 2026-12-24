#pragma once
#include "../PVZForward.h"
#ifndef __SLIDER_H__
#define __SLIDER_H__

#include "Widget.h"

namespace Sexy
{

class SliderListener;

class Slider : public Widget
{
public:		
	SliderListener*			mListener;
	double					mVal;
	int						mId;
	Image*					mTrackImage;
	Image*					mThumbImage;

	bool					mDragging;
	int						mRelX;
	int						mRelY;

	bool					mHorizontal;

public:
	Slider(int theId, SliderListener* theListener);

	// ÐÂÔöÐéº¯Êý
	virtual void SetValue(long double value);
	virtual bool HasTransparencies();

	//virtual void			SetValue(double theValue);

	//virtual bool			HasTransparencies();
	//virtual void			Draw(Graphics* g);	

	//virtual void			MouseMove(int x, int y);
	//virtual void			MouseDown(int x, int y, int theClickCount);
	//virtual void			MouseDrag(int x, int y);
	//virtual void			MouseUp(int x, int y);
	//virtual void			MouseLeave();

public:
	virtual void Draw(Sexy::Graphics* g) override;  // 0x53A5D0
	virtual void MouseLeave() override;  // 0x53AC50
	virtual void MouseMove(int x, int y) override;  // 0x53AA50
	virtual void MouseDown(int x, int y, int theClickCount) override;  // 0x53A940
	virtual void MouseUp(int x, int y) override;  // 0x53AC10
	virtual void MouseDrag(int x, int y) override;  // 0x53AB20
};

}

#endif //__SLIDER_H__