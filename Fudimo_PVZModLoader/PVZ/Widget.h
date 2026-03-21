#ifndef __WIDGET_H__
#define __WIDGET_H__

#include "Common.h"
#include "Color.h"
#include "Insets.h"
#include "Graphics.h"
#include "KeyCodes.h"
#include <stdint.h>
#include "UnknownClass.h"
#include "WidgetContainer.h"

namespace Sexy
{

class WidgetManager;

class WidgetContainer;

//typedef std::vector<Color> ColorVector;

typedef UnknownClass<0x10> ColorVector;

class Widget : public WidgetContainer
{
public:
	bool mVisible; // 0x54
	bool mMouseVisible; // 0x55
	bool mDisabled; // 0x56
	bool mHasFocus; // 0x57
	bool mIsDown; // 0x58
	bool mIsOver; // 0x59
	bool mHasTransparencies; // 0x5a
	ColorVector mColors; // 0x5c
	Insets mMouseInsets; // 0x6c
	bool mDoFinger; // 0x7c
	bool mWantsFocus; // 0x7d
	Widget* mTabPrev; // 0x80
	Widget* mTabNext; // 0x84

	//static bool				mWriteColoredString;  // controls whether ^color^ works in calls to WriteString
	
	//void					WidgetRemovedHelper();

public:
	Widget();
	virtual ~Widget();

	// ---------- 新增虚函数（按虚表顺序）----------
	virtual void OrderInManagerChanged() = 0;
	virtual void SetVisible(bool visible) = 0;
	virtual void SetColors(int (*colors)[3], int something) = 0;
	virtual void SetColors(int (*colors)[4], int something) = 0;
	virtual void SetColor(int idx, const Color* color) = 0;
	virtual const Color* GetColor(int idx) const = 0;
	virtual Color* GetColor(Color* result, int idx, const Color* defaultColor) = 0;
	virtual void SetDisabled(bool disabled) = 0;
	virtual void ShowFinger(bool show) = 0;
	virtual void Resize(int x, int y, int width, int height) = 0;
	virtual void Resize(const TRect<int>* rect) = 0;
	virtual void Move(int x, int y) = 0;
	virtual bool WantsFocus() = 0;
	virtual void DrawOverlay(Graphics* g) = 0;
	virtual void DrawOverlay(Graphics* g, int something) = 0;
	virtual void GotFocus() = 0;
	virtual void LostFocus() = 0;
	virtual void KeyChar(char c) = 0;
	virtual void KeyDown(KeyCode keyCode) = 0;
	virtual void KeyUp(KeyCode keyCode) = 0;
	virtual void MouseEnter() = 0;
	virtual void MouseLeave() = 0;
	virtual void MouseMove(int x, int y) = 0;
	virtual void MouseDown(int button, int x, int y) = 0;
	virtual void MouseDown(int button, int x, int y, int clickCount) = 0;
	virtual void MouseUp(int button, int x) = 0;           // 参数个数保留，具体含义参考原表
	virtual void MouseUp(int button, int x, int y) = 0;
	virtual void MouseUp(int button, int x, int y, int clickCount) = 0;
	virtual void MouseDrag(int x, int y) = 0;
	virtual void MouseWheel(int delta) = 0;
	virtual bool IsPointVisible(int x, int y) = 0;
	virtual TRect<int>* WriteCenteredLine(TRect<int>* result, Graphics* g, int line, const std_string_PVZ* text) = 0;
	virtual TRect<int>* WriteCenteredLine(TRect<int>* result, Graphics* g, int line, const std_string_PVZ* text, Color color1, Color color2, const TPoint<int>* offset) = 0;
	virtual int WriteString(Graphics* g, const std_string_PVZ* text, int x, int y, int width, int height, bool center, int offset, int spacing) = 0;
	virtual int WriteWordWrapped(Graphics* g, const TRect<int>* rect, const std_string_PVZ* text, int font, int lineSpacing) = 0;
	virtual int GetWordWrappedHeight(Graphics* g, int width, const std_string_PVZ* text, int font) = 0;
	virtual int GetNumDigits(int number) = 0;
	virtual void WriteNumberFromStrip(Graphics* g, int number, int x, int y, Image* strip, int digitSpacing) = 0;
	virtual bool Contains(int x, int y) = 0;
	virtual TRect<int>* GetInsetRect(TRect<int>* result) = 0;
	//void					DeferOverlay(int thePriority = 0);	

	////////// Layout functions
	//int						Left()							{ return mX; } 
	//int						Top()							{ return mY; }
	//int						Right()							{ return mX + mWidth; }
	//int						Bottom()						{ return mY + mHeight; }
	//int						Width()							{ return mWidth; }
	//int						Height()						{ return mHeight; }

	//void					Layout(int theLayoutFlags, Widget *theRelativeWidget, int theLeftPad = 0, int theTopPad = 0, int theWidthPad = 0, int theHeightPad = 0);
};

/////// Layout flags used in Widget::Layout method
enum LayoutFlags
{
	LAY_SameWidth		=		0x0001,
	LAY_SameHeight		=		0x0002,

	LAY_SetLeft			=		0x0010,
	LAY_SetTop			=		0x0020,
	LAY_SetWidth		=		0x0040,
	LAY_SetHeight		=		0x0080,

	LAY_Above			=		0x0100,
	LAY_Below			=		0x0200,
	LAY_Right			=		0x0400,
	LAY_Left			=		0x0800,

	LAY_SameLeft		=		0x1000,
	LAY_SameRight		=		0x2000,
	LAY_SameTop			=		0x4000,
	LAY_SameBottom		=		0x8000,

	LAY_GrowToRight		=		0x10000,
	LAY_GrowToLeft		=		0x20000,
	LAY_GrowToTop		=		0x40000,
	LAY_GrowToBottom	=		0x80000,

	LAY_HCenter			=		0x100000,
	LAY_VCenter			=		0x200000,
	LAY_Max				=		0x400000,

	LAY_SameSize		=		LAY_SameWidth | LAY_SameHeight,
	LAY_SameCorner		=		LAY_SameLeft  | LAY_SameTop,
	LAY_SetPos			=		LAY_SetLeft   | LAY_SetTop,
	LAY_SetSize			=		LAY_SetWidth  | LAY_SetHeight
};


}

#endif //__WIDGET_H__
