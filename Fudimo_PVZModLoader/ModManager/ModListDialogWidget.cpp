#include "ModListDialogWidget.h"
#include "../PVZ/LawnApp.h"
#include "../PVZ/Resources.h"
//#include "../../GameConstants.h"
#include "../PVZ/TodCommon.h"
#include "../PVZ/TodStringFile.h"
#include "../PVZ/Graphics.h"
#include "../PVZ/WidgetManager.h"
#include "../PVZ/ListWidget.h"
#include "../PVZ/GameButton.h"
#include "ModManager.h"
#include "../GameNewOperator.h"

using namespace Sexy;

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

    mModList = new ListWidget(500, FONT_BRIANNETOD16, this);
    mModList->mItemHeight = 20;
    mModList->Resize(30, 93, 218, 449);
    mModList->mVisible = true;
    mModList->mDisabled = false;
    mModList->mHasTransparencies = false;
    mModList->mClip = false;
    mModList->mHasAlpha = false;
    mModList->mDoFinger = false;
    mModList->mWantsFocus = false;
    mModList->mJustify = ListWidget::JUSTIFY_LEFT;
    mModList->mHiliteIdx = -1;
    mModList->mSelectIdx = -1;

    std::vector<ModInformation>& aMods = gModManager->getMods();
    for (size_t i = 0; i < aMods.size(); i++)
    {
        mModList->AddLine(aMods[i].mModName.c_str(), false);
    }

    mCloseButton = new GameButton(501);
    mCloseButton->mApp = mApp;
    mCloseButton->mParentWidget = this;
    mCloseButton->Resize(20, 560, Sexy::IMAGE_ALMANAC_INDEXBUTTON->GetWidth(), Sexy::IMAGE_ALMANAC_INDEXBUTTON->GetHeight());
    mCloseButton->mLabel = "关闭";
    mCloseButton->mFont = Sexy::FONT_BRIANNETOD16;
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
    if (mModList) delete mModList;

    // [[[USER_DESTROY]]]
    // 在此添加清理代码
    // [[[END_USER_DESTROY]]]
}

void ModListDialogWidget::Draw(Graphics* g)
{
    if (Sexy::IMAGE_CHALLENGE_BACKGROUND)
        g->DrawImage(Sexy::IMAGE_CHALLENGE_BACKGROUND, 0, 0);
    if (mCloseButton) mCloseButton->Draw(g);
    Widget::Draw(g);

    std::vector<ModInformation>& aMods = gModManager->getMods();
    if (mModList->mSelectIdx != -1)
    {
        TodDrawString(g, (std::string("Mod名称：") + aMods[mModList->mSelectIdx].mModName).c_str(), 280, 110, FONT_BRIANNETOD16, Color::Black, DrawStringJustification::DS_ALIGN_LEFT_VERTICAL_MIDDLE);
        TodDrawStringWrapped(g, (std::string("Mod介绍：") + aMods[mModList->mSelectIdx].mModDescription).c_str(), Sexy::Rect(280, 130, 500, 380), FONT_BRIANNETOD16, Color::Black, DrawStringJustification::DS_ALIGN_LEFT);
        TodDrawString(g, (std::string("Mod作者：") + aMods[mModList->mSelectIdx].mModAuthor).c_str(), 280, 530, FONT_BRIANNETOD16, Color::Black, DrawStringJustification::DS_ALIGN_LEFT_VERTICAL_MIDDLE);
        TodDrawString(g, (std::string("Mod版本：") + aMods[mModList->mSelectIdx].mModVersion).c_str(), 540, 530, FONT_BRIANNETOD16, Color::Black, DrawStringJustification::DS_ALIGN_LEFT_VERTICAL_MIDDLE);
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
    mModList->mPosition -= theDelta / 2.0;
    std::vector<ModInformation>& aMods = gModManager->getMods();
    double aMaxPosition = (double)aMods.size() - ((double)mModList->mHeight / (double)mModList->mItemHeight);
    if (mModList->mPosition > aMaxPosition)
    {
        mModList->mPosition = aMaxPosition;
    }
    if (mModList->mPosition < 0)
    {
        mModList->mPosition = 0;
    }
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
