#include "UserProfiles.h"

namespace UserProfiles
{
	static_assert(offsetof(UserDialog, mUserList) == 0x174 && offsetof(UserDialog, mNumUsers) == 0x180);
	static_assert(offsetof(Sexy::ListWidget, mPosition) == 0xC0 && offsetof(Sexy::ListWidget, mSelectIdx) == 0xD4);
	static_assert(offsetof(ProfileMgr, mNextProfileId) == 0x10 && offsetof(DataReader, mData) == 8);

	// 只在名单右侧加一个窄控件。行的绘制、双击、改名、删除仍由 ListWidget 处理。
	class ScrollBar : public Sexy::Widget
	{
		Sexy::ListWidget* mList;
		int mGrab = -1;
		int mStartY = 0;
		int mStartRow = 0;

		ScrollRange Range() const
		{
			return { mList->GetLineCount(), (int)mList->mPageSize, mHeight };
		}

		void ScrollTo(int theFirst)
		{
			int aFirst = std::clamp(theFirst, 0, Range().mLast);
			if (mList->mPosition == aFirst) return;
			mList->mPosition = aFirst;
			mList->mHiliteIdx = -1;
			// 原版 MouseDown 直接使用上一次 MouseMove 的行号。滚轮不会产生 MouseMove。
			if (mWidgetManager && mWidgetManager->mOverWidget == mList)
			{
				auto aPos = mList->GetAbsPos();
				mList->MouseMove(mWidgetManager->mLastMouseX - aPos.mX, mWidgetManager->mLastMouseY - aPos.mY);
			}
			mList->MarkDirty();
			MarkDirty();
		}

	public:
		explicit ScrollBar(Sexy::ListWidget* theList) : mList(theList)
		{
			mWantsFocus = false;
			mDoFinger = true;
			mHasAlpha = true;
			mList->mMouseInsets.mTop = mList->mMouseInsets.mBottom = 4;
			LayoutBar();
		}

		void LayoutBar()
		{
			int x = mList->mX + mList->mWidth - 16;
			int y = mList->mY + 2;
			int h = mList->mHeight - 4;
			if (x != mX || y != mY || h != mHeight)
				Resize(x, y, 14, h);
			auto range = Range();
			if (mVisible != (range.mLast > 0)) SetVisible(range.mLast > 0);
			if (mList->mPosition > range.mLast) ScrollTo(range.mLast);
		}

		void AfterDelete()
		{
			mList->mHiliteIdx = -1;
			LayoutBar();
			int selected = mList->mSelectIdx;
			if (selected >= 0)
				ScrollTo(std::clamp((int)mList->mPosition, selected - Range().mRows + 1, selected));
		}

		void Draw(Sexy::Graphics* g) override
		{
			auto range = Range();
			if (!range.mLast) return;
			int top = range.Top((int)mList->mPosition);
			int h = range.mThumbHeight;
			auto old = g->GetColor();
			g->SetColor(Sexy::Color(27, 27, 27));
			g->FillRect(0, 0, mWidth, mHeight);
			g->SetColor(Sexy::Color(150, 150, 150));
			for (int i = 0; i < 4; ++i)
			{
				g->FillRect(6 - i, 4 + i, 2 + 2 * i, 1);
				g->FillRect(6 - i, mHeight - 5 - i, 2 + 2 * i, 1);
			}
			int shade = mIsDown ? 168 : mIsOver ? 134 : 96;
			g->SetColor(Sexy::Color(shade, shade, shade));
			g->FillRect(3, top + 2, 8, h - 4);
			g->FillRect(4, top + 1, 6, 1);
			g->FillRect(4, top + h - 2, 6, 1);
			g->FillRect(5, top, 4, 1);
			g->FillRect(5, top + h - 1, 4, 1);
			g->SetColor(old);
		}

		void MouseWheel(int theDelta) override
		{
			if (theDelta && mVisible && !mIsDown)
				ScrollTo((int)mList->mPosition + (theDelta > 0 ? -1 : 1));
		}

		void MouseDown(int x, int y, int theClickCount) override
		{
			mGrab = -1;
			if (theClickCount <= 0) return;
			auto range = Range();
			int first = (int)mList->mPosition;
			int top = range.Top(first);
			if (y < ScrollRange::Arrow) ScrollTo(first - 1);
			else if (y >= mHeight - ScrollRange::Arrow) ScrollTo(first + 1);
			else if (y < top) ScrollTo(first - range.mRows);
			else if (y >= top + range.mThumbHeight) ScrollTo(first + range.mRows);
			else
			{
				mGrab = y - top;
				mStartY = y;
				mStartRow = first;
			}
			MarkDirty();
		}

		void MouseDrag(int x, int y) override
		{
			if (mGrab >= 0)
				ScrollTo(y == mStartY ? mStartRow : Range().First(y - mGrab));
		}

		void MouseUp(int x, int y, int theClickCount) override
		{
			mGrab = -1;
			MarkDirty();
		}
	};

	class UserListUI : public IUIExtension
	{
	public:
		ScrollBar* mBar = nullptr;
		Sexy::Widget* CreateWidget(const UIScreenContext& theScreen) override
		{
			auto list = static_cast<UserDialog*>(theScreen.mHost)->mUserList;
			if (!list || list->GetLineCount() <= list->mPageSize) return nullptr;
			mBar = new ScrollBar(list);
			return mBar;
		}
		void OnRemoved(const UIScreenContext&, Sexy::Widget* theWidget) override
		{
			if (theWidget == mBar) mBar = nullptr;
		}
	};

	static UserListUI gUserList;

	bool Init()
	{
		DataArrayHooks::Installer hooks;
		// ProfileMgr::SyncState 读写计数。保留原版的存档版本、用户 ID 和详情文件。
		hooks.Add(0x46A8EA, [](Register& r) {
			auto reader = (DataReader*)r.esi;
			if (r.eax == MaxShortCount && reader->mData && reader->mDataLen >= reader->mDataPos)
				r.eax = ReadCount(r.eax, reader->mData, reader->mDataLen - reader->mDataPos);
		}, OriginalCodeLocation_Front);
		hooks.Add(0x46A9C3, [](Register& r) {
			unsigned int count = *(unsigned int*)(r.esi + 0xC);
			r.edx = (std::min)(count, MaxShortCount);
		}, OriginalCodeLocation_Front);
		// AddProfile 在第 201 人加入时会循环删除旧用户。跳到 PlayerSave 也使用的正常收尾。
		hooks.Add(0x46B493, [](Register& r) { r.eip = 0x46B4AC; });
		// 构造时保留「新建用户」。从 8 人删到 7 人时不再补第二行。
		hooks.Add(0x51CB1A, [](Register& r) { r.eip = 0x51CB23; });
		hooks.Add(0x51CEDE, [](Register& r) { r.eip = 0x51CF36; });
		hooks.Add(0x51CF36, [](Register& r) {
			auto bar = gUserList.mBar;
			if (bar && bar->mParent == (UserDialog*)r.esi) bar->AfterDelete();
		});
		// 部分 SDL 布局会压缩弹窗高度。等按钮排好后按实际间距避让，原版间距足够时保持原位。
		hooks.Add(0x51CD0E, [](Register& r) {
			auto dialog = (UserDialog*)r.esi;
			auto list = dialog->mUserList;
			int bottom = (std::min)(dialog->mRenameButton->mY, dialog->mDeleteButton->mY) - 4;
			if (list->GetLineCount() > list->mPageSize && list->mY + list->mHeight > bottom)
				list->Move(list->mX, bottom - list->mHeight);
			auto bar = gUserList.mBar;
			if (bar && bar->mParent == dialog) bar->LayoutBar();
		}, OriginalCodeLocation_Front);
		// 1051 将滚轮交给焦点控件（通常是对话框）。不穿透改名、创建或删除确认框。
		hooks.Add(0x5395F0, [](Register& r) {
			auto bar = gUserList.mBar;
			auto manager = (Sexy::WidgetManager*)r.eax;
			if (!bar || !bar->mVisible || bar->mWidgetManager != manager || !manager->mHasFocus ||
				!manager->mMouseIn || manager->mBaseModalWidget != bar->mParent) return;
			auto dialog = static_cast<UserDialog*>(bar->mParent);
			if (manager->mOverWidget != dialog->mUserList && manager->mOverWidget != bar) return;
			manager->mLastInputUpdateCnt = manager->mUpdateCnt;
			bar->MouseWheel(*(int*)(r.esp + 4));
			r.eip = Asm_Ret(4);
		});
		return hooks.Finish();
	}
}
