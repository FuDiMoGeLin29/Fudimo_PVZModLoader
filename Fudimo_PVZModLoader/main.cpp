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
#include "ModManager/Memory64.h"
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
#include "ModManager/ExtendedState.h"
#include "ModManager/FudimoIModInformation.h"
#include "ModManager/GridItemHook.h"
#include "ModManager/LawnMowerHook.h"
#include "ModManager/CoinHook.h"
#include "ModManager/NewZombieManager.h"
#include "ModManager/NewObjectManager.h"
#include "ModManager/NewEffectManager.h"
#include "ModManager/NewStoreManager.h"
#include "ModManager/NewSceneManager.h"
#include "ModManager/NewTypingCheckManager.h"
#include "ModManager/NewStringManager.h"
#include "ModManager/NewEmitterManager.h"
#include "ModManager/NewScreenManager.h"
#include "ModManager/NewPlantNeedManager.h"
#include "ModManager/NewPotManager.h"
#include "ModManager/ShadowHooks.h"
#include "ModManager/NewVariationManager.h"
#include "ModManager/NewAttachmentManager.h"
#include "ModManager/NewMotionManager.h"
#include "ModManager/NewEquipmentManager.h"
#include "ModManager/NewMessageManager.h"
#include "ModManager/NewGardenManager.h"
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
#include "ModManager/UserProfiles.inl"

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

class ModListButton : public IUIExtension, public Sexy::ButtonListener
{
public:
	Sexy::Widget* CreateWidget(const UIScreenContext&) override
	{
		auto button = MakeButton(0, this, "模组");
		if (button) button->Resize(90, 550, 117, 46);
		return button;
	}

	void ButtonPress(int theId) override
	{
		if (theId == 0)
			(ReadPtr(LawnApp*, 0x6A9EC0))->PlaySample(Sexy::SOUND_GRAVEBUTTON);
	}

	void ButtonDepress(int theId) override
	{
		if (theId != 0) return;
		auto app = ReadPtr(LawnApp*, 0x6A9EC0);
		auto dialog = new ModListDialogWidget(app, 114514, true, "ModList", "", "", Sexy::Dialog::BUTTONS_NONE);
		app->AddDialog(dialog);
		app->mWidgetManager->SetFocus(dialog);
	}
};

static bool StartGroupedMemory64(const wchar_t* server, const wchar_t* gameFile, const wchar_t* group, Memory64::Reporter report)
{
	// 启动器为本局创建空目录，只接受它传入的 32 位十六进制标识。始终从游戏目录的原助手复制。
	if (wcslen(group) != 32 || wcsspn(group, L"0123456789abcdef") != 32) return false;
	wchar_t path[MAX_PATH]{};
	auto folder = wcsrchr(server, L'\\') + 1 - server;
	if (_snwprintf_s(path, _TRUNCATE, L"%.*sFudimo_Memory64-%s", int(folder), server, group) < 0) return false;
	auto flags = GetFileAttributesW(path);
	if (flags == INVALID_FILE_ATTRIBUTES || !(flags & FILE_ATTRIBUTE_DIRECTORY) || (flags & FILE_ATTRIBUTE_REPARSE_POINT))
		return false;

	// Windows 11 的任务管理器可将父子进程中同名的 x86 和 x64 组件显示在一起。
	if (wcslen(path) + 1 + wcslen(gameFile) >= _countof(path)) return false;
	wcscat_s(path, L"\\");
	wcscat_s(path, gameFile);
	if (!CopyFileW(server, path, TRUE)) return false;
	// CopyFile 也会继承只读标志，仅清除新副本上的这一位，便于启动器回收。
	auto attributes = GetFileAttributesW(path);
	if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY))
		SetFileAttributesW(path, attributes & ~FILE_ATTRIBUTE_READONLY);
	return Memory64::Start(path, report, LoadImageHook::OpenSharedResource);
}

static void StartMemory64()
{
	wchar_t option[2]{}, group[33]{};
	bool enabled = GetEnvironmentVariableW(L"FUDIMO_PVZ_MEMORY64", option, 2) == 1 && option[0] == L'1';
	bool grouped = GetEnvironmentVariableW(L"FUDIMO_PVZ_MEMORY64_GROUP", group, _countof(group)) == 32;
	SetEnvironmentVariableW(L"FUDIMO_PVZ_MEMORY64_GROUP", nullptr);
	SetEnvironmentVariableW(L"FUDIMO_PVZ_MEMORY64", nullptr);
	SetEnvironmentVariableW(L"FUDIMO_PVZ_LAA_COPY", nullptr);
	if (!enabled) return;

	wchar_t path[MAX_PATH]{};
	auto length = GetModuleFileNameW(nullptr, path, MAX_PATH);
	auto file = length && length < MAX_PATH ? wcsrchr(path, L'\\') : nullptr;
	constexpr wchar_t name[] = L"Fudimo_Memory64.exe";
	if (file && file - path + 1 + _countof(name) <= _countof(path))
	{
		wchar_t gameFile[MAX_PATH]{};
		wcscpy_s(gameFile, file + 1);
		wcscpy_s(file + 1, _countof(path) - (file + 1 - path), name);
		auto report = [](const char* message, DWORD value) {
			gModManager->getLogger().Log(LogLevel::WARNING, "%s (%lu)", message, value);
		};
		bool inGroup = grouped && StartGroupedMemory64(path, gameFile, group, report);
		if (grouped && !inGroup)
			gModManager->getLogger().Log(LogLevel::WARNING, "Memory64: process grouping unavailable, trying Fudimo_Memory64.exe");
		if (inGroup || Memory64::Start(path, report, LoadImageHook::OpenSharedResource))
		{
			Memory64Stats stats;
			Memory64::gHost.load()->Stats(stats);
			gModManager->getLogger().Log(LogLevel::INFO, "Memory64: started x64 shared storage, PID %u, game PID %lu, grouped launch %s",
				stats.mProcessId, GetCurrentProcessId(), inGroup ? "yes" : "no");
			return;
		}
	}
	MessageBoxW(nullptr, L"64 位内存扩展启动失败。本次将使用游戏自身的内存，请检查 Fudimo_Memory64.exe 和加载器日志。",
		L"Fudimo", MB_ICONWARNING);
}

__declspec(dllexport) void _stdcall ModLoaderInit(HMODULE hModule)
{
	gModManager = new ModManager();
	StartMemory64();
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
	if (!NewEffectManager::Init())
	{
		MessageBoxA(nullptr, "粒子和拖尾接口初始化失败，请检查游戏版本和其他 Mod。", "Fudimo", MB_ICONERROR);
		exit(1);
	}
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
	// 内置控件和 Mod 控件共用挂接、移除和延迟释放流程。
	static ModInformation aFramework;
	static ModListButton aModButton;
	ModUIManager::Register(UIScreen::GameSelectorOverlay, &aModButton, &aFramework);
	bool aUserListRegistered = ModUIManager::Register(UIScreen::UserDialog, &UserProfiles::gUserList, &aFramework);
	if (!ModUIManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "Mod 界面扩展初始化失败，请检查游戏版本或 Hook 冲突");
	else if (!aUserListRegistered || !UserProfiles::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "用户列表扩展初始化失败，请检查游戏版本或 Hook 冲突");
	ModResourceManager::Init();
	NewObjectManager::InitDefinitions();
	GridItemHook::InitHooks();
	LawnMowerHook::InitHooks();
	CoinHook::InitHooks();
	NewZombieManager::InitNewZombie();
	ZombieHook::InitHooks();
	if (!ShadowHooks::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "阴影绘制接口初始化失败，请检查游戏版本或 Hook 冲突");
	ModDataManager::ApplyDefinitions();
	if (!NewGardenManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "花园扩展初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewMessageManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "消息样式与关卡提示初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewEquipmentManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "头盔、护盾与磁力菇吸附物初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewMotionManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "子弹弹道和掉落物运动初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewAttachmentManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "注册可放入原版附件槽的效果初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewVariationManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "图像滤镜和植物外观初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewPotManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "砸罐子的内容初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewPlantNeedManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "禅境花园的盆栽需求初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewScreenManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "图鉴页、奖励界面和对话框初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewEmitterManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "粒子发射器、粒子场和插值曲线初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewStringManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "富文本格式初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewTypingCheckManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "口令初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewSceneManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "水面效果和过场初始化失败，请检查游戏版本或 Hook 冲突");
	if (!NewStoreManager::Init())
		gModManager->getLogger().Log(LogLevel::WARNING, "商店扩展初始化失败，请检查游戏版本或 Hook 冲突");
	if (!ExtendedState::InitHooks())
		gModManager->getLogger().Log(LogLevel::WARNING, "额外数据的槽位移动处理初始化失败，请检查游戏版本或 Hook 冲突");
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
	if (!ReanimatorCacheHook::InitHooks())
		gModManager->getLogger().Log(LogLevel::WARNING, "植物、小推车和僵尸预览缓存初始化失败，请检查游戏版本或 Hook 冲突");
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
				LoadImageHook::AddModPak();
			}
		}
        _chdir(theDeafultPath);
		});
	// 清单使用各 Mod 的完整路径。解析时只登记相对资源名，实际取图可在之后的任意资源组发生。
	HookBegin((LPVOID)0x00451A0D, [](Register& reg) {
		auto app = (LawnApp*)reg.ebp;
		ExtendedState::AttachApp(app);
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
		NewStringManager::Load();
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
		// DLL 卸载时不能在加载器锁下等待子进程。
		Memory64::gHost.store(nullptr);

	}
}