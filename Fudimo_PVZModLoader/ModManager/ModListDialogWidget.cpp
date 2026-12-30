#include "ModListDialogWidget.h"
#include <algorithm>
#include "../PVZ/Lawn/LawnApp.h"
#include "../PVZ/Lawn/Resources.h"
#include "../PVZ/Lawn/ReanimationLawn.h"
#include "../PVZ/SexyAppFramework/MemoryImage.h"
#include "ModArtwork.h"
#include "../PVZ/TodLib/TodCommon.h"
#include "../PVZ/SexyAppFramework/Graphics.h"
#include "../PVZ/SexyAppFramework/WidgetManager.h"
#include "../PVZ/SexyAppFramework/ListWidget.h"
#include "../PVZ/Lawn/GameButton.h"
#include "ModManager.h"
#include "../GameNewOperator.h"

using namespace Sexy;

namespace
{
    constexpr int ICON_SIZE = 40;
    constexpr int COVER_TOP = 142;
    constexpr int SCROLL_MARGIN = 10;

    std::unique_ptr<MemoryImage> MakeImage(const ModArtwork::Picture& thePicture)
    {
        std::unique_ptr<MemoryImage> anImage(ReanimatorCache::MakeBlankMemoryImage(thePicture.mWidth, thePicture.mHeight));
        if (!anImage) return nullptr;
        auto aBits = anImage->GetBits();
        if (!aBits) return nullptr;
        std::copy(thePicture.mPixels.begin(), thePicture.mPixels.end(), aBits);
        anImage->BitsChanged();
        return anImage;
    }

    int LabelBaseline(Font* theFont, int theMiddle)
    {
        // TodDrawStringFix 接收的是基线坐标。
        return theMiddle + (theFont->GetAscent() - theFont->GetAscentPadding() - theFont->GetDescent()) / 2;
    }

    void DrawLabel(Graphics* g, const SexyString& theText, Font* theFont, const Color& theColor, const Rect& r)
    {
        GraphicsAutoState aState(g);
        g->ClipRect(r.mX, r.mY, r.mWidth, r.mHeight);
        TodDrawStringFix(g, theText, r.mX, LabelBaseline(theFont, r.mY + r.mHeight / 2), theFont, theColor, DS_ALIGN_LEFT);
    }
}

// 保留原版列表的悬停和点击处理，绘制时只读取进入可视区域的图标。
class ModListWidget final : public ListWidget
{
    struct Icon
    {
        bool mTried = false;
        std::unique_ptr<MemoryImage> mImage;
    };

    std::vector<Icon> mIcons;
    std::unique_ptr<MemoryImage> mDefaultIcon;

public:
    explicit ModListWidget(ListListener* theListener) : ListWidget(500, FONT_BRIANNETOD16, theListener)
    {
        mItemHeight = ICON_SIZE + 4;
        Resize(24, 93, 232, 10 * mItemHeight + 8);
        mMouseInsets.mTop = mMouseInsets.mBottom = 4;
        mDoFingerWhenHilited = true;
        mWantsFocus = false;

        auto& aMods = gModManager->getMods();
        mIcons.resize(aMods.size());
        for (const auto& aMod : aMods)
            AddLine(aMod.mModName.c_str(), false);
        mSelectIdx = aMods.empty() ? -1 : 0;
        ModArtwork::Picture aPicture;
        if (ModArtwork::LoadDefaultIcon(aPicture))
            mDefaultIcon = MakeImage(aPicture);
    }

    void DrawIcon(Graphics* g, int theIndex, int x, int y)
    {
        auto& anIcon = mIcons[theIndex];
        if (!anIcon.mTried)
        {
            const auto& aMod = gModManager->getMods()[theIndex];
            ModArtwork::Picture aPicture;
            if (ModArtwork::Load(aMod, aMod.mModIcon, ICON_SIZE, ICON_SIZE, aPicture))
                anIcon.mImage = MakeImage(aPicture);
            anIcon.mTried = true;
        }
        auto anImage = anIcon.mImage ? anIcon.mImage.get() : mDefaultIcon.get();
        if (anImage)
            g->DrawImage(anImage, x + (ICON_SIZE - anImage->GetWidth()) / 2, y + (ICON_SIZE - anImage->GetHeight()) / 2);
    }

    void Draw(Graphics* g) override
    {
        GraphicsAutoState aState(g);
        g->SetColor(Color(109, 56, 23, 30));
        g->FillRect(0, 0, mWidth, mHeight);
        g->SetColor(Color(133, 81, 49));
        g->DrawRect(0, 0, mWidth - 1, mHeight - 1);

        const auto& aMods = gModManager->getMods();
        int aStart = (int)mPosition;
        int aCount = (int)aMods.size();
        for (int i = aStart; i < aCount && i < aStart + (int)mPageSize; ++i)
        {
            int y = 4 + (i - aStart) * mItemHeight;
            bool isSelected = i == mSelectIdx;
            if (isSelected || i == mHiliteIdx)
            {
                g->SetColor(isSelected ? Color(108, 66, 42) : Color(255, 235, 173));
                g->FillRect(3, y, mWidth - 10, mItemHeight);
            }
            DrawIcon(g, i, 7, y + 2);
            DrawLabel(g, aMods[i].mModName.c_str(), mFont, isSelected ? Color(255, 244, 199) : Color(56, 34, 23),
                Rect(54, y, mWidth - 64, mItemHeight));
        }
        if (aCount > (int)mPageSize)
        {
            int aHeight = (std::max)(12, (int)((mHeight - 8) * mPageSize / aCount));
            int y = 4 + (int)((mHeight - 8 - aHeight) * mPosition / (aCount - mPageSize));
            g->SetColor(Color(113, 62, 34, 166));
            g->FillRect(mWidth - 6, y, 4, aHeight);
        }
    }

    void MouseWheel(int theDelta) override
    {
        double aMax = (std::max)(0.0, (double)mIcons.size() - mPageSize);
        mPosition = std::clamp(mPosition - theDelta, 0.0, aMax);
        if (mWidgetManager && mIsOver)
        {
            auto aPos = GetAbsPos();
            MouseMove(mWidgetManager->mLastMouseX - aPos.mX, mWidgetManager->mLastMouseY - aPos.mY);
        }
        MarkDirty();
    }

    void MouseDown(int x, int y, int theBtnNum, int theClickCount) override
    {
        MouseMove(x, y);
        ListWidget::MouseDown(x, y, theBtnNum, theClickCount);
    }
};

ModListDialogWidget::ModListDialogWidget(LawnApp* theApp, int theId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode)
    : Dialog( theId, isModal, theDialogHeader, theDialogLines, theDialogFooter, theButtonMode), Sexy::ListListener()
{
    mApp = theApp;
    mWidth = 800;
    mHeight = 600;

    mLoadedResourceNames.push_back("DelayLoad_Almanac");
    mLoadedResourceNames.push_back("DelayLoad_ChallengeScreen");
    for (std::string& resource : mLoadedResourceNames)
        TodLoadResources(resource.c_str());

    mModList = new ModListWidget(this);

    mCloseButton = new GameButton(501);
    mCloseButton->mApp = mApp;
    mCloseButton->mParentWidget = this;
    mCloseButton->Resize(20, 560, Sexy::IMAGE_ALMANAC_INDEXBUTTON->GetWidth(), Sexy::IMAGE_ALMANAC_INDEXBUTTON->GetHeight());
    mCloseButton->mLabel = "关闭";
    mCloseButton->SetFont(Sexy::FONT_BRIANNETOD16);
    mCloseButton->mButtonImage = Sexy::IMAGE_ALMANAC_INDEXBUTTON;
    mCloseButton->mOverImage = Sexy::IMAGE_ALMANAC_INDEXBUTTONHIGHLIGHT;
    mCloseButton->mDownImage = Sexy::IMAGE_ALMANAC_INDEXBUTTONHIGHLIGHT;
    mCloseButton->mDrawStoneButton = false;
    mCloseButton->mDisabled = false;

    // [[[USER_INIT]]]
    // 在此添加自定义初始化代码
    // [[[END_USER_INIT]]]
}

ModListDialogWidget::~ModListDialogWidget()
{
    delete mModList;
    delete mCloseButton;
}

void ModListDialogWidget::UpdateDetails(int theIndex, const ModInformation& theMod, Font* theFont)
{
    if (mDetailsIndex == theIndex && mDetailsFont == theFont) return;

    if (mDetailsIndex != theIndex)
    {
        mCover.reset();
        ModArtwork::Picture aPicture;
        if (ModArtwork::Load(theMod, theMod.mModCover, 490, 164, aPicture))
            mCover = MakeImage(aPicture);
    }
    int aTop = mCover ? COVER_TOP + mCover->GetHeight() + 10 : COVER_TOP;
    mDescriptionRect = Rect(280, aTop, 500, 510 - aTop);
    mNameText = theMod.mModName.c_str();
    mAuthorText = ("Mod作者：" + theMod.mModAuthor).c_str();
    mVersionText = ("Mod版本：" + theMod.mModVersion).c_str();
    mDetailsIndex = theIndex;
    mDetailsFont = theFont;
    mDescriptionTop = 0;

    int aHeight = mDescription.SetText(("Mod介绍：" + theMod.mModDescription).c_str(),
        mDescriptionRect.mWidth - SCROLL_MARGIN, theFont, Color::Black);
    // 封面高度随宽高比变化。正文只显示完整的行，滚到末尾也对齐行首。
    int aStep = (std::max)(1, theFont->GetLineSpacing());
    if (aStep <= mDescriptionRect.mHeight)
        mDescriptionRect.mHeight -= mDescriptionRect.mHeight % aStep;
    int anOverflow = (std::max)(0, aHeight - mDescriptionRect.mHeight);
    mDescriptionMax = ((anOverflow + aStep - 1) / aStep) * aStep;
}

void ModListDialogWidget::DrawDescription(Graphics* g)
{
    const auto& r = mDescriptionRect;
    GraphicsAutoState aState(g);
    g->ClipRect(r.mX, r.mY, r.mWidth, r.mHeight);

    // 外层裁剪固定在面板内，正文随滚轮上下移动。
    Rect aTextRect(r.mX, r.mY - mDescriptionTop, r.mWidth - SCROLL_MARGIN, r.mHeight + mDescriptionTop);
    TodDrawStringWarppedFix(g, mDescription, aTextRect, DS_ALIGN_LEFT);

    if (mDescriptionMax > 0)
    {
        int x = r.mX + r.mWidth - 4;
        int aHeight = (std::max)(12, r.mHeight * r.mHeight / (r.mHeight + mDescriptionMax));
        int aTop = (int)((long long)mDescriptionTop * (r.mHeight - aHeight) / mDescriptionMax);
        g->SetColor(Color(100, 53, 21, 42));
        g->FillRect(x, r.mY, 4, r.mHeight);
        g->SetColor(Color(100, 53, 21, 155));
        g->FillRect(x, r.mY + aTop, 4, aHeight);
    }
}

void ModListDialogWidget::Draw(Graphics* g)
{
    if (Sexy::IMAGE_CHALLENGE_BACKGROUND)
        g->DrawImage(Sexy::IMAGE_CHALLENGE_BACKGROUND, 0, 0);
    if (mCloseButton) mCloseButton->Draw(g);
    Widget::Draw(g);

    const auto& aMods = gModManager->getMods();
    int aIndex = mModList->mSelectIdx;
    auto aFont = FONT_BRIANNETOD16;
    if (!aFont) return;
    auto aTitleFont = GetFontById(FONT_HOUSEOFTERROR28_ID);
    TodDrawStringFix(g, "模组列表", 400, 58, aTitleFont ? aTitleFont : aFont, Color(220, 220, 220), DS_ALIGN_CENTER);
    if (aMods.empty())
        TodDrawStringFix(g, "当前没有已加载的模组", 520, LabelBaseline(aFont, 295), aFont, Color(104, 64, 41), DS_ALIGN_CENTER);
    if ((size_t)aIndex < aMods.size())
    {
        UpdateDetails(aIndex, aMods[aIndex], aFont);
        mModList->DrawIcon(g, aIndex, 280, 92);
        DrawLabel(g, mNameText, aFont, Color(69, 37, 19), Rect(330, 92, 440, ICON_SIZE));
        if (mCover)
            g->DrawImage(mCover.get(), 280 + (490 - mCover->GetWidth()) / 2, COVER_TOP);
        DrawDescription(g);
        DrawLabel(g, mAuthorText, aFont, Color::Black, Rect(280, 514, 250, 32));
        DrawLabel(g, mVersionText, aFont, Color::Black, Rect(540, 514, 232, 32));
    }

    // [[[USER_DRAW]]]
    // 在此添加自定义绘制代码
    // [[[END_USER_DRAW]]]
}

void ModListDialogWidget::Update()
{
    Widget::Update();
    if (mCloseButton) mCloseButton->Update();
    MarkDirty();

    // [[[USER_UPDATE]]]
    // 在此添加自定义更新代码
    // [[[END_USER_UPDATE]]]
}

void ModListDialogWidget::MouseMove(int x, int y)
{
    Widget::MouseMove(x, y);
    if (mCloseButton && x >= mCloseButton->mX && x < mCloseButton->mX + mCloseButton->mWidth && y >= mCloseButton->mY && y < mCloseButton->mY + mCloseButton->mHeight)
    {
        mCloseButton->mIsOver = true;
        mApp->SetCursor(CURSOR_HAND);
    }
    else if (mCloseButton)
    {
        mCloseButton->mIsOver = false;
        mApp->SetCursor(CURSOR_POINTER);
    }
}

void ModListDialogWidget::MouseDown(int x, int y, int theBtnNum, int theClickCount)
{
    Widget::MouseDown(x, y, theBtnNum, theClickCount);
    if (mCloseButton && mCloseButton->mIsOver && !mCloseButton->mDisabled)
    {
        ButtonPress(mCloseButton->mId);
        mCloseButton->mIsDown = true;
    }
}

void ModListDialogWidget::MouseUp(int x, int y, int theBtnNum, int theClickCount)
{
    Widget::MouseUp(x, y, theBtnNum, theClickCount);
    if (mCloseButton && mCloseButton->mIsDown && mCloseButton->mIsOver && !mCloseButton->mDisabled)
        ButtonDepress(mCloseButton->mId);
    if (mCloseButton)
        mCloseButton->mIsDown = false;
}

void ModListDialogWidget::MouseWheel(int theDelta)
{
    if (mWidgetManager && mDescriptionMax > 0 && mDetailsIndex == mModList->mSelectIdx)
    {
        auto aPos = GetAbsPos();
        if (mDescriptionRect.Contains(mWidgetManager->mLastMouseX - aPos.mX, mWidgetManager->mLastMouseY - aPos.mY))
        {
            int aStep = (std::max)(1, mDetailsFont->GetLineSpacing());
            mDescriptionTop = (int)std::clamp<long long>(mDescriptionTop - (long long)theDelta * aStep, 0, mDescriptionMax);
            MarkDirty();
            return;
        }
    }
    mModList->MouseWheel(theDelta);
}

void ModListDialogWidget::AddedToManager(WidgetManager* theWidgetManager)
{
    Dialog::AddedToManager(theWidgetManager);
    AddWidget(mModList);
}

void ModListDialogWidget::RemovedFromManager(WidgetManager* theWidgetManager)
{
    RemoveWidget(mModList);
    Dialog::RemovedFromManager(theWidgetManager);
}

void ModListDialogWidget::ButtonPress(int theId)
{
    mApp->PlaySample(Sexy::SOUND_TAP);
}

void ModListDialogWidget::ButtonDepress(int theId)
{
    switch (theId) {
    case 501:
        {
        // CloseButton
        // [[[HANDLER_4c53b63c]]]
        mApp->KillDialog(mId);
        // [[[END_HANDLER_4c53b63c]]]
        break;
        }
    }
}

void ModListDialogWidget::ListClicked(int theId, int theIndex, int theClickCount)
{
    switch (theId) {
    case 500:
        // ModList
        // [[[LIST_500]]]
        // mModList 列表项点击
        mModList->mSelectIdx = theIndex;

        // [[[END_LIST_500]]]
        break;
    }
}


// [[[USER_FUNCTIONS]]]
// 在此添加自定义函数实现
// [[[END_USER_FUNCTIONS]]]
