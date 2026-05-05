#ifndef __WIDGETCONTAINER_H__
#define __WIDGETCONTAINER_H__
#include <stdint.h>
#include "Flags.h"
#include "UnknownClass.h"
#include "Rect.h"

#pragma code_seg(".WidgetContainerVFunc")

namespace Sexy
{
	class Widget;
    class WidgetManager;
	class Graphics;
    typedef UnknownClass<0xC> WidgetList;
    typedef UnknownClass<0x8> WidgetIteratorList;

	class WidgetContainer
	{
	public:
        WidgetList mWidgets; // 0x4
        WidgetManager* mWidgetManager; // 0x10
        WidgetContainer* mParent; // 0x14
        bool mUpdateIteratorModified; // 0x18
        WidgetIteratorList mUpdateIterator; // 0x1c
        unsigned long mLastWMUpdateCount; // 0x24
        int mUpdateCnt; // 0x28
        bool mDirty; // 0x2c
        int mX; // 0x30
        int mY; // 0x34
        int mWidth; // 0x38
        int mHeight; // 0x3c
        bool mHasAlpha; // 0x40
        bool mClip; // 0x41
        FlagsMod mWidgetFlagsMod; // 0x44
        int mPriority; // 0x4c
        int mZOrder; // 0x50
    public:
        WidgetContainer();
        virtual ~WidgetContainer();

        // 返回 TRect 的指针，通过 result 输出
        virtual TRect<int>* GetRect(TRect<int>* result);
        virtual bool Intersects(WidgetContainer* container);
        virtual void AddWidget(Widget* widget);
        virtual void RemoveWidget(Widget* widget);
        virtual bool HasWidget(Widget* widget);
        virtual void DisableWidget(Widget* widget);
        virtual void RemoveAllWidgets(bool a, bool b);
        virtual void SetFocus(Widget* widget);
        virtual bool IsBelow(Widget* a, Widget* b);
        virtual void MarkAllDirty();
        virtual void BringToFront(Widget* widget);
        virtual void BringToBack(Widget* widget);
        virtual void PutBehind(Widget* a, Widget* b);
        virtual void PutInfront(Widget* a, Widget* b);

        // 返回 TPoint 的指针，通过 result 输出
        virtual TPoint<int>* GetAbsPos(TPoint<int>* result);

        // 重载函数：MarkDirty 和 MarkDirtyFull
        virtual void MarkDirty();  //MarkDirty_2
        virtual void MarkDirty(WidgetContainer* container);
        virtual void MarkDirtyFull();  //MarkDirtyFull_2
        virtual void MarkDirtyFull(WidgetContainer* container);

        virtual void AddedToManager(WidgetManager* manager);
        virtual void RemovedFromManager(WidgetManager* manager);
        virtual void Update();
        virtual void UpdateAll(ModalFlags* flags);
        virtual void UpdateF(float f);
        virtual void UpdateFAll(ModalFlags* flags, float f);
        virtual void Draw(Graphics* g);
        virtual void DrawAll(ModalFlags* flags, Graphics* g);
        virtual void SysColorChangedAll();
        virtual void SysColorChanged();
	};
}

#endif