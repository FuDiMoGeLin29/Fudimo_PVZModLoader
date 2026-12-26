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
#include "ModManager/ModResourceFiles.h"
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
#include "ModManager/ModUIManager.h"
#include "ModManager/NewCursorManager.h"
#include "ModManager/ModLoaderLogger.h"
#include "ModManager/ModResourceManager.h"
#include "ModManager/ModEventManager.h"
#include "ModManager/ModDataManager.h"
#include "ModManager/PlayerSave.h"
#include "ModManager/FudimoIModInformation.h"
#include "ModManager/GridItemHook.h"
#include "ModManager/LawnMowerHook.h"
#include "ModManager/CoinHook.h"
#include "ModManager/NewZombieManager.h"
#include "ModManager/NewObjectManager.h"
#include "ModManager/ZombieHook.h"
#include "ModManager/ChallengeHook.h"
#include <direct.h>
#include <fstream>
#include <vector>
#include <cstring>
#include "ModManager/MiniGameManager.h"
#include "ModManager/MiniGameMap.h"
#include "ModManager/DataArrayHooks.inl"
#include "ModManager/RenderQueue.inl"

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
	if (!DataArrayHooks::Init())
		MessageBoxW(nullptr, L"对象池和绘制队列扩容未能启用，请检查游戏版本和 Hook 冲突。", L"Fudimo", MB_ICONWARNING);
	// ModInit 也可以直接调用原版资源函数。
	LoadImageHook::Init();
	gModManager->LoadMods();
	//GameSave IsWarning Hook
	HasWarning::InitHook();
	//-----------------------------------扩类-----------------------------------
	ExtraClassManager::Init();
	//-----------------------------------新增子弹-----------------------------------
	NewProjectileManager::InitNewProjectile();
	ProjectileHook::InitHooks();
	//-----------------------------------新增贴图存档-----------------------------------
	NewImageSaveHook::Init();
	//-----------------------------------新增动画-----------------------------------
	NewReanimationManager::InitNewReanimation();
	ReanimationHook::InitHooks();
	//-----------------------------------新增植物-----------------------------------
	NewPlantManager::InitNewPlant();
	PlantHook::InitHooks();
	//-----------------------------------新增特殊卡牌-----------------------------------
	if (!SeedCardHook::InitHooks())
		gModManager->getLogger().Log(LogLevel::WARNING, "特殊卡牌或卡槽事件初始化失败，请检查游戏版本和 Hook 冲突");
	//-----------------------------------选卡界面相关Hook-----------------------------------
	SeedChooserScreenHook::InitHooks();
	AlmanacHook::InitHooks();
	if (!gModManager->getIModResource()->Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "新增音频或资源加载钩子初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewCursorManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "新增工具光标初始化失败，请检查游戏版本或 Hook 冲突");
	if (!ModUIManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "Mod 界面扩展初始化失败，请检查游戏版本或 Hook 冲突");
	ModResourceManager::Init();
	NewObjectManager::InitDefinitions();
	GridItemHook::InitHooks();
	LawnMowerHook::InitHooks();
	CoinHook::InitHooks();
	NewZombieManager::InitNewZombie();
	ZombieHook::InitHooks();
	ModDataManager::ApplyDefinitions();
	if (!PlayerSave::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "玩家扩展存档初始化失败，本次不读写扩展存档");
	ModEventManager::AfterDefinitions(gModManager->getIModInformation());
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
			if (_chdir(mod.mDllDirectory.c_str()) != 0) continue;
			if (FileExists("main.pak"))
			{
				PakInterface::AddPakFile("main.pak");
			}
		}
        _chdir(theDeafultPath);
		});
	// 清单使用各 Mod 的完整路径。解析时只登记相对资源名，实际取图可在之后的任意资源组发生。
	HookBegin((LPVOID)0x00451A0D, [](Register& reg) {
		auto app = (LawnApp*)reg.ebp;
		for (const auto& mod : gModManager->getMods())
		{
			auto path = mod.mDllDirectory + "\\properties\\resources.xml";
			if (!FileExists(path.c_str())) continue;
			ModResourceFiles::Scope scope(mod);
			if (!app->mResourceManager->ParseResourcesFile(path.c_str()))
			{
				app->ShowResourceError(true);
				reg.eip = 0x004519F7;
				return;
			}
		}
		});
	HookBegin((LPVOID)0x00452976, [](Register& reg) {
		for (const auto& mod : gModManager->getMods())
		{
			auto path = mod.mDllDirectory + "\\properties\\LawnStrings.txt";
			if (const char* text = ReadFileContent(path.c_str()))
			{
				TodStringListReadItems(text);
				delete[] text;
			}
		}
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