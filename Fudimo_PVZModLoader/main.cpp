#include "main.h"
#include "HookAsm/HookAsm.h"
#include "PVZ/PVZ.h"
#include <thread>
#include "ModManager/ModManager.h"
#include "ModManager/NewProjectileManager.h"
#include "ModManager/ProjectileHook.h"
#include "ModManager/ModListDialogWidget.h"
#include "PtrAPI.h"

namespace Main
{
	void ModLoaderInit(HMODULE hModule)
	{
		
	}

	ModListDialogWidget* gModListDialog = nullptr;
	
	class ModListButtonListener : public Sexy::ButtonListener
	{
	public:
		void ButtonPress(int theId) override
		{
			if (theId == 0)
			{
				LawnApp* theApp = ReadPtr(LawnApp*, 0x6A9EC0);
				theApp->PlaySample(Sexy::SOUND_GRAVEBUTTON);
			}
		}
		void ButtonDepress(int theId) override
		{
			if (theId == 0)
			{
				LawnApp* theApp = ReadPtr(LawnApp*, 0x6A9EC0);
				gModListDialog = new ModListDialogWidget(theApp, 114514, true, "ModList", "", "", Sexy::Dialog::BUTTONS_NONE);
				//theApp->KillGameSelector();
				theApp->AddDialog(gModListDialog);
				theApp->mWidgetManager->SetFocus(gModListDialog);
				//gModListDialog->WaitForResult(false);
			}
		}
	};

	LawnStoneButton* gModListButton = nullptr;
	ModListButtonListener* gModListButtonListener = new ModListButtonListener();

	void init_hook(HMODULE hModule)
	{
		//这里写初始化Hook的代码
		//例如：HookBegin((LPVOID)0x114514,Hookcallback);
		gModManager = new ModManager();
		gModManager->LoadMods();

		//-----------------------------------新增子弹-----------------------------------
		NewProjectileManager::InitNewProjectile();
		ProjectileHook::InitHooks();
		//初始化常规Hook
		//Hook GameSelector::GameSelector
		HookBegin((LPVOID)0x0044979A, [](Register& reg) {
			gModListButton = MakeButton(0, gModListButtonListener, "模组");
			gModListButton->Resize(90, 560, 120, 50);
			});
		//Hook GameSelector::~GameSelector
		HookBegin((LPVOID)0x00449E2E, [](Register& reg) {
			if (gModListButton)
			{
				delete gModListButton;
			}
			});
		//Hook GameSelector::AddedToManager
		HookBegin((LPVOID)0x0044BC8E, [](Register& reg) {
			Sexy::WidgetManager* manager = (Sexy::WidgetManager*)reg.esi;
			manager->AddWidget(gModListButton);
			});
		//Hook GameSelector::RemovedFromManager
		HookBegin((LPVOID)0x0044BD6E, [](Register& reg) {
			Sexy::WidgetManager* manager = (Sexy::WidgetManager*)reg.esi;
			manager->RemoveWidget(gModListButton);
			});

	}

	void run(HMODULE hModule)
	{
		//这里写运行的代码
		/*char theStr[100];
		sprintf_s(theStr, "%X,%X,%X,%X,%X,%X,%X,%X", sizeof(Sexy::Widget), sizeof(Sexy::Slider), sizeof(Sexy::Checkbox), sizeof(Sexy::DialogButton), sizeof(NewLawnButton), sizeof(Sexy::Dialog), sizeof(LawnDialog), sizeof(Sexy::ButtonWidget));
		MessageBoxA(0, theStr, "information", MB_OK | MB_ICONINFORMATION);
		Sleep(1);
		FreeLibraryAndExitThread(hModule, 0);*/
	}

	void dll_exit()
	{
		//这里写退出Hook的代码

	}
}