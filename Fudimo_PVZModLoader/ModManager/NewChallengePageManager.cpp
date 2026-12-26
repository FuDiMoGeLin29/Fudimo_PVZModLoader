#include "../PVZ/PVZ.h"
#include "NewChallengePageManager.h"

namespace NewChallengePageManager
{
	static NewTypeTable<INewChallengePage, ModType::ChallengePage, MAX_CHALLANGE_PAGES> gPages;
	struct Text { std::string mTitle, mLabel; };
	static std::vector<Text> gText;

	ChallengePage Register(INewChallengePage* page, ModInformation* mod)
	{
		if (!mod || !page || page->GetVTableVersion() != 1 || gPages.Size() >= INT_MAX / 20) return (ChallengePage)-1;
		ModResourceFiles::Scope scope(*mod);
		const char* title = page->GetTitle();
		if (!title || !*title) return (ChallengePage)-1;
		Text text;
		text.mTitle = title;
		if (const char* label = page->GetTabLabel()) text.mLabel = label;
		int type = gPages.Register(mod, page);
		if (type >= 0) gText.push_back(std::move(text));
		return (ChallengePage)type;
	}

	int Count() { return gPages.Size() - MAX_CHALLANGE_PAGES; }
	bool Registered(int page) { return gPages.Find(page) != nullptr; }

	const char* Title(int page)
	{
		return Registered(page) ? gText[page - MAX_CHALLANGE_PAGES].mTitle.c_str() : nullptr;
	}

	const char* Label(int page)
	{
		if (!Registered(page)) return nullptr;
		auto& label = gText[page - MAX_CHALLANGE_PAGES].mLabel;
		return label.empty() ? nullptr : label.c_str();
	}

	// Enter/Leave 期间不允许对同一个窗口再次 SetPage。Leave 中关闭窗口也只触发一次离开。
	static ChallengeScreen* gNotifying;
	static ChallengeScreen* gOpen;
	static int gCurrent = -1;

	bool Notifying(const ChallengeScreen* screen) { return gNotifying == screen; }

	void Notify(ChallengeScreen* screen, int page, bool entering)
	{
		auto e = gPages.Find(page);
		if (!screen || !e) return;
		bool active = gOpen == screen && gCurrent == page;
		if (entering == active) return;
		gOpen = entering ? screen : nullptr;
		gCurrent = entering ? page : -1;
		auto previous = gNotifying;
		gNotifying = screen;
		ModResourceFiles::Scope scope(*e->mMod);
		if (entering) e->mObject->Enter(screen);
		else e->mObject->Leave(screen);
		gNotifying = previous;
	}
}
