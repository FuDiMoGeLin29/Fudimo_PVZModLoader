#include "../../ModInterface/Internal/PVZArray.h"
#ifndef __CHALLENGESCREEN_H__
#define __CHALLENGESCREEN_H__

#include "LawnCommon.h"
#include "../SexyAppFramework/Dialog.h"
#include "../SexyAppFramework/Widget.h"
#include "../SexyAppFramework/ButtonWidget.h"
#include "../SexyAppFramework/ButtonListener.h"

class LawnApp;
class ToolTipWidget;
class NewLawnButton;

enum ChallengePage : int
{
	CHALLENGE_PAGE_SURVIVAL,
	CHALLENGE_PAGE_CHALLENGE,
	CHALLENGE_PAGE_LIMBO,
	CHALLENGE_PAGE_PUZZLE,
	MAX_CHALLANGE_PAGES
};

enum UnlockingState
{
	UNLOCK_OFF,
	UNLOCK_SHAKING,
	UNLOCK_FADING
};

class ChallengeScreen : public Sexy::Widget, public Sexy::ButtonListener
{
private:
	enum
	{
		ChallengeScreen_Back = 100,
		ChallengeScreen_Mode = 200,
		ChallengeScreen_Page = 300
	};

public:
	NewLawnButton*				mBackButton;								//+0x8C
	PVZArray::List<PVZArray::Member::ChallengePages, Sexy::ButtonWidget*, MAX_CHALLANGE_PAGES> mPageButton;	//+0x90
	PVZArray::List<PVZArray::Member::ChallengeButtons, Sexy::ButtonWidget*, NUM_CHALLENGE_MODES> mChallengeButtons;		//+0xA0
	LawnApp*					mApp;										//+0x1C0
	ToolTipWidget*				mToolTip;									//+0x1C4
	ChallengePage				mPageIndex;									//+0x1C8
	bool						mCheatEnableChallenges;						//+0x1CC
	UnlockingState				mUnlockState;								//+0x1D0
	int							mUnlockStateCounter;						//+0x1D4
	int							mUnlockChallengeIndex;						//+0x1D8
	float						mLockShakeX;								//+0x1DC
	float						mLockShakeY;								//+0x1E0

public:
	ChallengeScreen(LawnApp* theApp, ChallengePage thePage);
	~ChallengeScreen() override;
	using Sexy::ButtonListener::ButtonPress;
	void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;
	void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;
	void Update() override;
	void Draw(Sexy::Graphics* g) override;
	void KeyChar(SexyChar theChar) override;
	void ButtonPress(int theId) override;
	void ButtonDepress(int theId) override;

	// 原版 mPageIndex 在 Mod 页暂存原版按钮模板。这里返回实际关卡页号。
	MODLOADOR_API ChallengePage GetCurrentPage() const;
	MODLOADOR_API bool SetPage(ChallengePage thePage);
	void						SetUnlockChallengeIndex(ChallengePage thePage, bool theIsIZombie = false);
	int							MoreTrophiesNeeded(int theChallengeIndex);
	bool						ShowPageButtons();
	void						UpdateButtons();
	int							AccomplishmentsNeeded(int theChallengeIndex);
	void						DrawButton(Sexy::Graphics* g, int theChallengeIndex);
	void						UpdateToolTip();

	bool						IsScaryPotterLevel(GameMode theGameMode);
	bool						IsIZombieLevel(GameMode theGameMode);
};

class ChallengeDefinition
{
public:
	GameMode					mChallengeMode;
	int							mChallengeIconIndex;
	ChallengePage				mPage;
	int							mRow;
	int							mCol;
	const SexyChar*				mChallengeName;
};

// 原版 72 项后接 Mod 注册的关卡，索引为 GameMode - 1。
extern ChallengeDefinition* const& gChallengeDefs;

ChallengeDefinition& GetChallengeDefinition(int theChallengeMode);

// Layout guards: they fail the build if the restored base classes ever change
// size, which would silently shift every member offset of ChallengeScreen.
static_assert(sizeof(Sexy::Widget) == 0x88, "Sexy::Widget layout mismatch");
static_assert(sizeof(ChallengeScreen) == 0x1E4, "ChallengeScreen layout mismatch");

#endif // __CHALLENGESCREEN_H__
