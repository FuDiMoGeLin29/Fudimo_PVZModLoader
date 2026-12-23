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
#include "ModManager/SeedCardHook.h"
#include "ModManager/SeedChooserScreenHook.h"
#include "ModManager/AlmanacHook.h"
#include "ModManager/FudimoIModResource.h"
#include "ModManager/ModResourceManager.h"
#include "ModManager/GridItemHook.h"
#include "ModManager/LawnMowerHook.h"
#include "ModManager/CoinHook.h"
#include "ModManager/NewZombieManager.h"
#include "ModManager/ZombieHook.h"
#include "ModManager/ChallengeHook.h"
#include <direct.h>
#include <fstream>
#include <vector>
#include <cstring>

bool FileExists(const char* path) {
	DWORD attr = GetFileAttributesA(path);
	return (attr != INVALID_FILE_ATTRIBUTES &&
		!(attr & FILE_ATTRIBUTE_DIRECTORY));
}

const char* ReadFileContent(const char* filePath) {
	FILE* file = nullptr;
	errno_t err = fopen_s(&file, filePath, "rb");
	if (err != 0 || !file) {
		return nullptr;
	}

	// 获取文件大小
	if (fseek(file, 0, SEEK_END) != 0) {
		fclose(file);
		return nullptr;
	}
	long size = ftell(file);
	if (size < 0) {
		fclose(file);
		return nullptr;
	}
	rewind(file);

	char* buffer = new char[static_cast<size_t>(size) + 1];
	if (!buffer) { // new 失败会抛出 std::bad_alloc，但检查无害
		fclose(file);
		return nullptr;
	}

	size_t readCount = fread(buffer, 1, static_cast<size_t>(size), file);
	fclose(file);

	if (readCount != static_cast<size_t>(size)) {
		delete[] buffer;
		return nullptr;
	}

	buffer[size] = '\0';
	return buffer;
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
	//-----------------------------------新增特殊卡牌-----------------------------------
	SeedCardHook::InitHooks();
	//-----------------------------------选卡界面相关Hook-----------------------------------
	SeedChooserScreenHook::InitHooks();
	AlmanacHook::InitHooks();
	FudimoIModResource::Init();
	ModResourceManager::Init();
	GridItemHook::InitHooks();
	LawnMowerHook::InitHooks();
	CoinHook::InitHooks();
	NewZombieManager::InitNewZombie();
	ZombieHook::InitHooks();
	//无音频设备的调试环境
	char aNoMusic[8] = {};
	if (GetEnvironmentVariableA("FUDIMO_DEBUG_NOMUSIC", aNoMusic, sizeof(aNoMusic)) > 0)
	{
		HookBegin((LPVOID)0x45AC70, [](Register& reg) {
			reg.eip = Asm_Ret(0x14);
			});
		// CI machines without an audio device also crash while looking up the
		// BASS handle; return 0 for the "no handle" path.
		HookBegin((LPVOID)0x45AC20, [](Register& reg) {
			reg.eax = 0;
			reg.eip = Asm_Ret(0);
			});
	}
	ChallengeHook::InitHooks();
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
	//多LawnStrings.txt Hook
	HookBegin((LPVOID)0x00452976, [](Register& reg) {
		LawnApp* theApp = (LawnApp*)reg.ebp;
		char theDeafultPath[MAX_PATH];
		_getcwd(theDeafultPath, MAX_PATH);
		std::vector<ModInformation>& aMods = gModManager->getMods();
		for (auto& mod : aMods)
		{
			_chdir(mod.mDllDirectory.c_str());
			if (FileExists("properties\\LawnStrings.txt"))
			{
				 const char* aFileText = ReadFileContent("properties\\LawnStrings.txt");
				 TodStringListReadItems(aFileText);
				 delete[] aFileText;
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