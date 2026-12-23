// Compile and link only. Constructors use the original game at runtime.
#include "PVZ/PVZ.h"
#include "PVZ/ChallengeScreen.h"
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

#include "PVZ/Font.h"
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
