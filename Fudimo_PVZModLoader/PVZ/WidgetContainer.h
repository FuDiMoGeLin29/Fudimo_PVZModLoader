#ifndef __WIDGETCONTAINER_H__
#define __WIDGETCONTAINER_H__
#include <stdint.h>
#include "Flags.h"
#include "UnknownClass.h"
#include "Rect.h"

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
        virtual TRect<int>* GetRect(TRect<int>* result) = 0;
        virtual bool Intersects(WidgetContainer* container) = 0;
        virtual void AddWidget(Widget* widget) = 0;
        virtual void RemoveWidget(Widget* widget) = 0;
        virtual bool HasWidget(Widget* widget) = 0;
        virtual void DisableWidget(Widget* widget) = 0;
        virtual void RemoveAllWidgets(bool a, bool b) = 0;
        virtual void SetFocus(Widget* widget) = 0;
        virtual bool IsBelow(Widget* a, Widget* b) = 0;
        virtual void MarkAllDirty() = 0;
        virtual void BringToFront(Widget* widget) = 0;
        virtual void BringToBack(Widget* widget) = 0;
        virtual void PutBehind(Widget* a, Widget* b) = 0;
        virtual void PutInfront(Widget* a, Widget* b) = 0;

        // 返回 TPoint 的指针，通过 result 输出
        virtual TPoint<int>* GetAbsPos(TPoint<int>* result) = 0;

        // 重载函数：MarkDirty 和 MarkDirtyFull
        virtual void MarkDirty() = 0;  //MarkDirty_2
        virtual void MarkDirty(WidgetContainer* container) = 0;
        virtual void MarkDirtyFull() = 0;  //MarkDirtyFull_2
        virtual void MarkDirtyFull(WidgetContainer* container) = 0;

        virtual void AddedToManager(WidgetManager* manager) = 0;
        virtual void RemovedFromManager(WidgetManager* manager) = 0;
        virtual void Update() = 0;
        virtual void UpdateAll(ModalFlags* flags) = 0;
        virtual void UpdateF(float f) = 0;
        virtual void UpdateFAll(ModalFlags* flags, float f) = 0;
        virtual void Draw(Graphics* g) = 0;
        virtual void DrawAll(ModalFlags* flags, Graphics* g) = 0;
        virtual void SysColorChangedAll() = 0;
        virtual void SysColorChanged() = 0;
	};
}

#endif