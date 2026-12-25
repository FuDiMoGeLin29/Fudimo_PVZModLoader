#include "WidgetManager.h"
#include "../../PtrAPI.h"

Sexy::WidgetManager::WidgetManager(SexyAppBase* theApplet) : WidgetContainer(NativeConstructor{})
{
	uintptr_t func = 0x5384A0;

	_asm
	{
		push theApplet;
		push this;
		call func;
	}
}

void Sexy::WidgetManager::SetPopupCommandWidget(Widget* theList)
{
	mPopupCommandWidget = theList;
	if (theList)
		AddWidget(theList);
}

bool Sexy::WidgetManager::IsLeftButtonDown()
{
	return (mActualDownButtons & 1) != 0;
}

bool Sexy::WidgetManager::IsMiddleButtonDown()
{
	return (mActualDownButtons & 4) != 0;
}

bool Sexy::WidgetManager::IsRightButtonDown()
{
	return (mActualDownButtons & 2) != 0;
}
