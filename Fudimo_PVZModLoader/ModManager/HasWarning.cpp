#include "HasWarning.h"
#include "GameCalls.h"
#include "../PVZ/Lawn/Music.h"
#include "../PVZ/Lawn/SaveGame.h"
#include "../HookAsm/HookAsm.h"

using namespace HookAsm;

namespace
{
	bool gLoadFailed = false;

	// 1051 在 SyncBoard 末尾直接同步整个 Music。读档失败后 SyncBytes 会清空目标，
	// 而失败分支不经过 FixBoardAfterLoad。菜单和场地共用同一个 Music，不能提前覆盖它。
	static_assert(sizeof(Music) == 0x4C && offsetof(Music, mCurMusicTune) == 8);
	struct PendingMusic
	{
		Music* target = nullptr;
		unsigned char bytes[sizeof(Music)];
	};
	thread_local PendingMusic gPendingMusic;

	void ReturnToSelection(LawnApp* theApp)
	{
		if (theApp->mGameMode == GAMEMODE_ADVENTURE)
		{
			GameCalls::ShowGameSelector(theApp);
			return;
		}
		int aPage = CHALLENGE_PAGE_CHALLENGE;
		if (theApp->mGameMode > GAMEMODE_ADVENTURE && theApp->mGameMode < NUM_GAME_MODES)
			aPage = gChallengeDefs[(int)theApp->mGameMode - 1].mPage;
		GameCalls::ShowChallengeScreen(theApp, aPage);
	}
}

bool HasWarning::AskCleanup(bool theLoadFailed)
{
	const char* aMessage = theLoadFailed ?
		"关卡存档读取失败，无法安全清理异常数据。是否重新开始本关？\r\n\r\n"
		"选择“是”将删除本关的中途存档，从头开始。\r\n"
		"选择“否”将保留原存档，返回选择界面。" :
		"存档中存在缺失或不兼容的 Mod 数据。是否清理并继续？\r\n\r\n"
		"选择“是”将清理异常数据并继续读档。如果仍无法读取，将删除本关的中途存档并重新开始。\r\n"
		"选择“否”将保留原存档，返回选择界面。";
	return MessageBoxA(nullptr, aMessage, "Fudimo", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}

void HasWarning::InitHook()
{
	auto Install = [](LPVOID address, HookCallBack callback) {
		if (HookBegin(address, callback) != ErrorOk)
		{
			MessageBoxA(nullptr, "存档保护初始化失败，请检查游戏版本和其他 Mod。", "Fudimo", MB_ICONERROR);
			exit(1);
		}
	};

	// TryLoadGame 找到文件后才会走到这里。文件头损坏时可能根本不进入 SyncBoard。
	Install((LPVOID)0x44F7FD, [](Register&) {
		Reset();
		gLoadFailed = false;
	});
	Install((LPVOID)0x4819D0, [](Register&) {
		Reset();
		gPendingMusic.target = nullptr;
	});
	// EAX 为 Music 的同步地址，EBX 为 SaveGameContext。写档仍走原版格式。
	Install((LPVOID)0x481C50, [](Register& reg) {
		if (!((SaveGameContext*)reg.ebx)->mReading) return;
		gPendingMusic.target = (Music*)reg.eax;
		reg.eax = (int)gPendingMusic.bytes;
	});
	// LawnLoadGame 已检查 SyncBoard 和文件尾，即将进入 FixBoardAfterLoad。
	// 只提交播放状态，保留本进程的 mApp 和 mMusicInterface。
	Install((LPVOID)0x482073, [](Register& reg) {
		auto music = ((LawnApp*)reg.ebp)->mMusic;
		if (music && music == gPendingMusic.target)
		{
			constexpr auto offset = offsetof(Music, mCurMusicTune);
			memcpy((unsigned char*)music + offset, gPendingMusic.bytes + offset, sizeof(Music) - offset);
		}
		gPendingMusic.target = nullptr;
	});
	// 只有 Board::LoadGame 返回失败才会从这里释放场地。没有存档时跳过此处。
	Install((LPVOID)0x44F851, [](Register&) {
		gPendingMusic.target = nullptr;
		gLoadFailed = true;
	});
	// PreNewGame 即将删除本关中途存档并开新局。复用清理时的选择，避免二次询问。
	Install((LPVOID)0x44F593, [](Register& reg) {
		if (!gLoadFailed) return;
		gLoadFailed = false;
		bool aRestart = ConfirmCleanup(true);
		Reset();
		if (aRestart) return;
		reg.eip = 0x44F5DE;
		ReturnToSelection((LawnApp*)reg.esi);
	});
}
