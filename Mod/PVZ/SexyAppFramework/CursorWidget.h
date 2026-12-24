#pragma once
#include "../PVZForward.h"
#include "Common.h"
// LawnProject declaration only. No 1051 function address is known for this module.
#ifndef __CURSORWIDGET_H__
#define __CURSORWIDGET_H__

#include "Widget.h"
#include "Point.h"

namespace Sexy
{

class Image;

class CursorWidget : public Widget
{
public:
	Image*					mImage;

public:
	CursorWidget();

	virtual void			Draw(Graphics* g);
	void					SetImage(Image* theImage);
	Point					GetHotspot();

};

}

#endif
