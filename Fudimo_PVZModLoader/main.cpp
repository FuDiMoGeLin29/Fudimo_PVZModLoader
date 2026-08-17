#include "main.h"
#include "HookAsm/HookAsm.h"
#include "PVZ/PVZ.h"
#include <thread>
#include "ModManager/ModManager.h"
#include "ModManager/NewProjectileManager.h"
#include "ModManager/ExtraClassManager.h"
#include "ModManager/ProjectileHook.h"
#include "ModManager/ModListDialogWidget.h"
#include "PtrAPI.h"
#include "GameNewOperator.h"
#include "ModManager/LoadImageHook.h"
#include "ModManager/NewImageSaveHook.h"
#include "ModManager/HasWarning.h"
#include "ModManager/NewReanimationManager.h"
#include "ModManager/ReanimationHook.h"
#include "ModManager/NewPlantManager.h"
#include "ModManager/PlantHook.h"
#include "ModManager/ReanimatorCacheHook.h"
#include <direct.h>

bool FileExists(const char* path) {
	DWORD attr = GetFileAttributesA(path);
	return (attr != INVALID_FILE_ATTRIBUTES &&
		!(attr & FILE_ATTRIBUTE_DIRECTORY));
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
			//if (gModListDialog)
			//{
			//	delete gModListDialog;
			//}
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

__declspec(dllexport) void _stdcall ModLoaderInit(HMODULE hModule)
{
	gModManager = new ModManager();
	gModManager->LoadMods();
	//GameSave IsWarning Hook
	HasWarning::InitHook();
	//-----------------------------------扩类-----------------------------------
	ExtraClassManager::Init();
	//-----------------------------------新增子弹-----------------------------------
	NewProjectileManager::InitNewProjectile();
	ProjectileHook::InitHooks();
	//-----------------------------------新增贴图-----------------------------------
	LoadImageHook::Init();
	//-----------------------------------新增贴图存档-----------------------------------
	NewImageSaveHook::Init();
	//-----------------------------------新增动画-----------------------------------
	NewReanimationManager::InitNewReanimation();
	ReanimationHook::InitHooks();
	//-----------------------------------新增植物-----------------------------------
	NewPlantManager::InitNewPlant();
	PlantHook::InitHooks();
	//-----------------------------------ReantmatorCache相关Hook-----------------------------------
	ReanimatorCacheHook::InitHooks();
	//初始化常规Hook
	//多Pak Hook
	HookBegin((LPVOID)0x00553D9F, [](Register& reg) {
		char theDeafultPath[MAX_PATH];
		_getcwd(theDeafultPath, MAX_PATH);
		std::vector<ModInformation>& aMods = gModManager->getMods();
        for (auto& mod : aMods)
		{
			_chdir(mod.mDllDirectory.c_str());
			if (FileExists("main.pak"))
			{
				PakInterface::AddPakFile("main.pak");
			}
		}
        _chdir(theDeafultPath);
		});
	//多properties\\resources.xml Hook
	HookBegin((LPVOID)0x00451A0D, [](Register& reg) {
		LawnApp* theApp = (LawnApp*)reg.ebp;
		char theDeafultPath[MAX_PATH];
		_getcwd(theDeafultPath, MAX_PATH);
		std::vector<ModInformation>& aMods = gModManager->getMods();
		for (auto& mod : aMods)
		{
			_chdir(mod.mDllDirectory.c_str());
			if (FileExists("properties\\resources.xml"))
			{
				if (!theApp->mResourceManager->ParseResourcesFile("properties\\resources.xml"))
				{
					theApp->ShowResourceError(true);
					reg.eip = 0x004519F7;
					return;
				}
			}
		}
		_chdir(theDeafultPath);
		});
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

namespace Main
{
	void init_hook(HMODULE hModule)
	{
		//这里写初始化Hook的代码
		//例如：HookBegin((LPVOID)0x114514,Hookcallback);
	}

	void run(HMODULE hModule)
	{
		//这里写运行的代码
		//char theStr[100];
		//sprintf_s(theStr, "0x%X", offsetof(Board, mApp));
		//MessageBoxA(0, theStr, "information", MB_OK | MB_ICONINFORMATION);
		//Sleep(1);
	}

	void dll_exit()
	{
		//这里写退出Hook的代码

	}
}