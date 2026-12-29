#ifndef MODLISTDIALOGWIDGET_H
#define MODLISTDIALOGWIDGET_H

#include "../PVZ/SexyAppFramework/Widget.h"
#include "../PVZ/SexyAppFramework/Dialog.h"
#include "../PVZ/SexyAppFramework/ButtonListener.h"
#include "../PVZ/SexyAppFramework/ListListener.h"
#include "../PVZ/Lawn/GameButton.h"
#include "../PVZ/TodLib/TodStringFile.h"

#include <string>
#include <vector>

class LawnApp;
class ModInformation;

namespace Sexy
{
    class ButtonWidget;
    class EditWidget;
    class Checkbox;
    class Slider;
    class DialogButton;
    class ScrollbuttonWidget;
    class HyperlinkWidget;
    class ListWidget;
    class TextWidget;
}

class GameButton;
class LawnStoneButton;
class NewLawnButton;
class LawnDialog;
class LawnEditWidget;

class ModListDialogWidget : public Sexy::Dialog, public Sexy::ListListener
{
public:
    LawnApp* mApp;

    static const int INTERFACE_ID = 5321;

    ModListDialogWidget(LawnApp* theApp, int theId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode);
    virtual ~ModListDialogWidget();

    virtual void Draw(Sexy::Graphics* g) override;
    virtual void Update() override;
    virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;
    virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;
    virtual void MouseMove(int x, int y) override;
    virtual void MouseDown(int x, int y, int theBtnNum, int theClickCount) override;
    virtual void MouseUp(int x, int y, int theBtnNum, int theClickCount) override;
    virtual void MouseWheel(int theDelta) override;
    virtual void ListClicked(int theId, int theIndex, int theClickCount) override;
    virtual void ListClosed(int theId) override {}
    virtual void ListHiliteChanged(int theId, int theOldIndex, int theNewIndex) override {}
    virtual void ButtonPress(int theId) override;
    virtual void ButtonDepress(int theId) override;

private:
    std::vector<std::string> mLoadedResourceNames;
    Sexy::ListWidget* mModList;
    GameButton* mCloseButton;

    // [[[USER_DECLARATIONS]]]
    void UpdateDetails(int theIndex, const ModInformation& theMod, Sexy::Font* theFont);
    void DrawDescription(Sexy::Graphics* g);
    SexyString mNameText;
    SexyString mAuthorText;
    SexyString mVersionText;
    TodWrappedText mDescription;
    Sexy::Font* mDetailsFont = nullptr;
    int mDetailsIndex = -1;
    int mDescriptionTop = 0;
    int mDescriptionMax = 0;
    // [[[END_USER_DECLARATIONS]]]
};

#endif // MODLISTDIALOGWIDGET_H
