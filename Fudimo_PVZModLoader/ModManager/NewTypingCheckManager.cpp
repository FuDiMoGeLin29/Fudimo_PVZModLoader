#include "../PVZ/PVZ.h"
#include "../ModInterface/INewTypingCheck.h"
#include "NewTypingCheckManager.h"
#include "ModResourceFiles.h"
#include "HookInstaller.h"
#include <memory>

namespace NewTypingCheckManager
{
	struct Entry
	{
		ModInformation* mMod;
		INewTypingCheck* mObject;
		std::string mPhrase;
		std::unique_ptr<TypingCheck> mCheck;
	};

	static std::vector<Entry> gChecks;
	static const void* gOwner;
	static bool gChecking;

	bool Enabled() { return !gChecks.empty(); }

	bool Register(INewTypingCheck* check, ModInformation* mod)
	{
		if (!mod || !check || check->GetVTableVersion() != 1) return false;
		ModResourceFiles::Scope scope(*mod);
		auto p = check->GetPhrase();
		if (!p || !*p) return false;
		std::string phrase(p);
		for (auto& c : phrase)
		{
			if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
			if ((c < 'A' || c > 'Z') && (c < '0' || c > '9') && c != ' ') return false;
		}
		for (auto& e : gChecks)
			if (phrase == e.mPhrase) return false;
		gChecks.push_back({ mod, check, std::move(phrase) });
		return true;
	}

	void Reset()
	{
		gOwner = nullptr;
		for (auto& e : gChecks) e.mCheck.reset();
	}

	static bool Check(LawnApp* app, Board* board, Sexy::KeyCode key)
	{
		if (!app || gChecking) return false;
		auto menu = app->mGameSelector;
		const void* owner = board ? (void*)board : (void*)menu;
		if (owner != gOwner)
		{
			Reset();
			gOwner = owner;
		}

		gChecking = true;
		struct Guard { ~Guard() { gChecking = false; } } guard;
		for (auto& e : gChecks)
		{
			ModResourceFiles::Scope scope(*e.mMod);
			if (!e.mObject->IsEnabled(board))
			{
				e.mCheck.reset();
				continue;
			}
			if (!e.mCheck)
			{
				// 1051 的 GetKeyCodeFromName(" ") 返回 0。直接写入已规范化的按键码，
				// 让空格和数字也参与原版的滑动匹配和清空逻辑。
				e.mCheck = std::make_unique<TypingCheck>(std_string_PVZ(""));
				e.mCheck->mPhrase = std_string_PVZ(e.mPhrase.c_str());
			}
			if (!e.mCheck->Check(key)) continue;
			if (e.mObject->OnMatch(app, board) || (board ? app->mBoard != board : app->mGameSelector != menu))
				return true;
		}
		return false;
	}

	bool Init()
	{
		if (gChecks.empty()) return true;
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		hooks.Add(0x41B1D0, [](R& r) {
			auto board = (Board*)r.edx;
			if (Check(board->mApp, board, (Sexy::KeyCode)r.ecx)) r.eip = Asm_Ret(0);
		});
		hooks.Add(0x44BE60, [](R& r) {
			auto menu = (GameSelector*)r.ecx;
			if (Check(menu->mApp, nullptr, *(Sexy::KeyCode*)(r.esp + 4))) r.eip = Asm_Ret(4);
		});
		return hooks.Finish();
	}
}
