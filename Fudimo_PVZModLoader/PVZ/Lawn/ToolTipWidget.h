#pragma once
#include "../PVZForward.h"
#ifndef __TOOLTIPWIDGET_H__ 
#define __TOOLTIPWIDGET_H__

#include "../SexyAppFramework/Common.h"
namespace Sexy
{
    class Graphics;
}

class ToolTipWidget
{
public:
    SexyString			mTitle;                 //+0x0
    SexyString			mLabel;                 //+0x1C
    SexyString			mWarningText;           //+0x28
    int                 mX;                     //+0x54
    int                 mY;                     //+0x58
    int                 mWidth;                 //+0x5C
    int                 mHeight;                //+0x60
    bool                mVisible;               //+0x64
    bool                mCenter;                //+0x65
    int                 mMinLeft;               //+0x68
    int                 mMaxBottom;             //+0x6C
    int                 mGetsLinesWidth;        //+0x70
    int                 mWarningFlashCounter;   //+0x74

public:
    //ToolTipWidget();

    //void                Draw(Sexy::Graphics* g);
    void                SetLabel(const SexyString& theLabel);
    void                SetTitle(const SexyString& theTitle);
    //void                SetWarningText(const SexyString& theWarningText);
    //void                CalculateSize();
    //void                GetLines(std::vector<SexyString>& theLines);
    //void                FlashWarning();
    //void                Update();
    //void                SetPosition(int theX, int theY);

public:
	~ToolTipWidget();  // 0x408A00
	void GetLines(PVZVector<std_string_PVZ>& theLines);  // 0x51A530
	void CaculateSize();  // 0x51A710
	void SetWarningText(const std_string_PVZ& theWarningText);  // 0x51A9D0
	void Draw(Sexy::Graphics* g);  // 0x51AA50
};

#endif