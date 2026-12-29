// Compile and link only. Constructors use the original game at runtime.
#include <cstddef>
#include <type_traits>
#include <utility>
#include "PVZ/TodLib/TodStringFile.h"
#include "PVZ/Lawn/LawnCommon.h"
static_assert(NUM_GAME_MODES == 73 && NUM_CHALLENGE_MODES == 72);
#include "PVZ/PVZ.h"
#include "PVZ/Lawn/ChallengeScreen.h"

// Check public signatures as well as object sizes. Counts and seed types use all of EAX.
static_assert(std::is_same_v<decltype(std::declval<Board&>().TotalZombiesHealthInWave(0)), int>);
static_assert(std::is_same_v<decltype(std::declval<Board&>().GetSurvivalFlagsCompleted()), int>);
static_assert(std::is_same_v<decltype(std::declval<Challenge&>().BeghouledPickSeed(0, 0, nullptr, false)), SeedType>);
static_assert(std::is_same_v<decltype(std::declval<Sexy::WidgetContainer&>().GetAbsPos()), Sexy::Point>);
static_assert(std::is_same_v<decltype(std::declval<Plant&>().GetPlantAttackRect()), Sexy::Rect>);
static_assert(std::is_same_v<decltype(std::declval<Zombie&>().GetZombieAttackRect()), Sexy::Rect>);
static_assert(sizeof(std_string_PVZ) == 0x1C && sizeof(Sexy::Point) == 8);
static_assert(Sexy::RESOURCE_ID_MAX == 0x272 && Sexy::IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_UPPER2_ID == 253);
static_assert(Sexy::SOUND_TAP_ID == 399 && Sexy::IMAGE_CHALLENGE_WINDOW_ID == 558);

// 1051: ShowGameSelector (44F8E0), GameSelector (448CB0), MakeNewButton (448BC0).
static_assert(sizeof(GameSelector) == 0x130 && sizeof(NewLawnButton) == 0x170);
static_assert(offsetof(GameSelector, mApp) == 0x8C);
static_assert(std::is_same_v<decltype(GameSelector::mMinigameButton), NewLawnButton*>);
static_assert(offsetof(GameSelector, mMinigameButton) == 0x94);
static_assert(offsetof(GameSelector, mChangeUserButton) == 0xB8);
static_assert(offsetof(GameSelector, mOverlayWidget) == 0xBC);
static_assert(offsetof(GameSelector, mToolTip) == 0x128);
static_assert(offsetof(GameSelector, mHasTrophy) == 0x12C);
static_assert(offsetof(GameSelector, mUnlockSelectorCheat) == 0x12D);
static_assert(sizeof(GameSelectorOverlay) == 0x8C && offsetof(GameSelectorOverlay, mParent) == 0x88);

// 42DAE0 and 42E920 use a 24-byte record and an inline bank of 72 buttons.
static_assert(sizeof(ChallengeDefinition) == 0x18);
static_assert(offsetof(ChallengeDefinition, mChallengeIconIndex) == 4);
static_assert(offsetof(ChallengeDefinition, mPage) == 8);
static_assert(offsetof(ChallengeDefinition, mChallengeName) == 0x14);
static_assert(offsetof(ChallengeScreen, mChallengeButtons) == 0xA0);
static_assert(offsetof(ChallengeScreen, mApp) == 0x1C0 && offsetof(ChallengeScreen, mPageIndex) == 0x1C8);
// IsFlagWave (409080), Challenge (41F1B0) and PickZombieType (40D8A0).
static_assert(offsetof(LawnApp, mGameMode) == 0x7F8 && offsetof(Board, mNumWaves) == 0x5564);
static_assert(offsetof(Challenge, mChallengeState) == 0x54 && offsetof(Challenge, mRainCounter) == 0xB4);
static_assert(sizeof(ZombieDefinition) == 0x1C && offsetof(ZombieDefinition, mZombieName) == 0x18);
static_assert(std::is_same_v<decltype(ZombieDefinition::mZombieName), const SexyChar*>);
static_assert(offsetof(ZombieDefinition, mFirstAllowedWave) == 0x10 && offsetof(ZombieDefinition, mPickWeight) == 0x14);

// 4528E0 initializes 104 definitions. 515020 indexes separate 0x34 and 0xA4 byte records.
static_assert(NUM_FOLEY == 104 && NUM_FOLEY <= MAX_FOLEY_TYPES);
static_assert((1u << FOLEYFLAGS_MUTE_ON_PAUSE) == 4 && (1u << FOLEYFLAGS_DONT_REPEAT) == 0x10);
static_assert(sizeof(FoleyParams) == 0x34 && offsetof(FoleyParams, mPitchRange) == 4);
static_assert(offsetof(FoleyParams, mSfxID) == 8 && offsetof(FoleyParams, mFoleyFlags) == 0x30);
static_assert(sizeof(FoleyInstance) == 0x14 && sizeof(FoleyTypeData) == 0xA4);
static_assert(offsetof(FoleyTypeData, mLastVariationPlayed) == 0xA0);
// 5197B0 reads each text format as eight consecutive 32-bit words.
static_assert(sizeof(TodStringListFormat) == 0x20 && offsetof(TodStringListFormat, mNewColor) == 8);
static_assert(offsetof(TodStringListFormat, mFormatFlags) == 0x1C);

struct MyBoard : Board
{
	using Board::Board;
	void Update() override
	{
		Board::Update();
	}
	void MouseDown(int, int, int, int) override
	{
	}
	void MouseUp(int, int, int) override
	{
	}
};
struct MyAlmanac : AlmanacDialog
{
	using AlmanacDialog::AlmanacDialog;
	void Draw(Sexy::Graphics*) override
	{
	}
};
struct MyScreen : ChallengeScreen
{
	using ChallengeScreen::ChallengeScreen;
	void ButtonPress(int) override
	{
	}
};
struct MyChooser : SeedChooserScreen
{
	void Update() override
	{
	}
};
void calls(Sexy::Widget* w, Sexy::ButtonListener* b, SeedChooserScreen* s)
{
	w->MouseDown(1, 2, 3);
	w->MouseDown(1, 2, 3, 4);
	w->MouseUp(1, 2);
	w->MouseUp(1, 2, 3);
	w->MouseUp(1, 2, 3, 4);
	w->Draw(nullptr);
	w->Update();
	b->ButtonPress(1);
	b->ButtonDepress(1);
	s->ButtonPress(1);
	s->ButtonDepress(1);
}
void construct(LawnApp* a)
{
	new MyBoard(a);
	new MyAlmanac(a);
	new MyScreen(a, (ChallengePage)0);
	new MyChooser;
}

#include "PVZ/SexyAppFramework/Font.h"
struct MyFont : Sexy::Font
{
	MyFont* Duplicate() override
	{
		return new MyFont(*this);
	}
};
MyFont* mkFont()
{
	return new MyFont;
}

// New bindings for 1051. These calls are compiled only.
#include "PVZ/Lawn/TitleScreen.h"
#include "PVZ/SexyAppFramework/MemoryImage.h"
#include "PVZ/ImageLib/ImageLib.h"
#include "PVZ1051Layout.inl"
static_assert(sizeof(Sexy::Buffer) == 0x20);
static_assert(offsetof(Sexy::Buffer, mData) == 4);
static_assert(offsetof(SaveGameContext, mFailed) == 0x20);
static_assert(!std::is_abstract_v<LawnApp>);
static_assert(!std::is_abstract_v<Sexy::MemoryImage>);
static_assert(!std::is_abstract_v<TitleScreen>);
static_assert(!std::is_same_v<ImageLib::Image, Sexy::Image>);

struct MyTitleScreen : TitleScreen
{
	using TitleScreen::TitleScreen;
	void MouseDown(int x, int y, int clicks) override
	{
		TitleScreen::MouseDown(x, y, clicks);
	}
	void ButtonPress(int id) override
	{
		TitleScreen::ButtonPress(id);
	}
};
struct MyGameSelector : GameSelector
{
	using GameSelector::GameSelector;
	void ButtonPress(int id, int clicks) override
	{
		GameSelector::ButtonPress(id, clicks);
	}
};
struct MyMemoryImage : Sexy::MemoryImage
{
	void SetBits(unsigned long* pixels, int width, int height, bool commit) override
	{
		Sexy::MemoryImage::SetBits(pixels, width, height, commit);
	}
};
void calls1051(Sexy::MemoryImage* image, Sexy::ResourceManager* resources,
               Sexy::SoundManager* sound, TitleScreen* title, GameSelector* selector,
               const std_string_PVZ& name)
{
	image->SetBits(nullptr, 10, 20, true);
	resources->LoadResources(name);
	sound->LoadSound(5, name);
	sound->LoadSound(name);
	title->MouseDown(1, 2, 3);
	title->ButtonPress(1);
	selector->ButtonPress(1, 2);
}
void construct1051(LawnApp* app)
{
	new MyTitleScreen(app);
	new MyGameSelector(app);
	new MyMemoryImage;
}
