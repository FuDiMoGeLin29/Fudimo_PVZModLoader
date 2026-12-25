// Exercise MSVC x86 virtual dispatch without loading PlantsVsZombies.exe.
#include "PVZ/SexyAppFramework/ButtonListener.h"
#include "PVZ/SexyAppFramework/CheckboxListener.h"
#include "PVZ/SexyAppFramework/SliderListener.h"
#include <cassert>
#include <cstdio>

class TestButtonListener : public Sexy::CheckboxListener, public Sexy::ButtonListener
{
public:
	int mButtonId = -1;
	int mPresses = 0;

	using ButtonListener::ButtonPress;
	void ButtonPress(int theId) override
	{
		mButtonId = theId;
		++mPresses;
	}
};

class TestClickListener : public TestButtonListener
{
public:
	int mClicks = 0;

	using TestButtonListener::ButtonPress;
	void ButtonPress(int theId, int theClickCount) override
	{
		mButtonId = theId;
		mClicks += theClickCount;
	}
};

__declspec(noinline) void TestPress(Sexy::ButtonListener& theListener)
{
	theListener.ButtonPress(17, 2);
	theListener.ButtonMouseMove(17, 50, 60);
	theListener.ButtonDepress(17);
}

int main()
{
	static_assert(sizeof(void*) == 4);
	TestButtonListener aButton;
	TestPress(aButton);
	assert(aButton.mButtonId == 17 && aButton.mPresses == 1);

	TestClickListener aClick;
	TestPress(aClick);
	assert(aClick.mButtonId == 17 && aClick.mClicks == 2 && aClick.mPresses == 0);

	// The game calls the two overloads at +0 and +4 on the ButtonListener subobject.
	Sexy::ButtonListener* aListener = &aClick;
	auto aTable = *reinterpret_cast<void***>(aListener);
	using PressWithCount = void(__thiscall*)(Sexy::ButtonListener*, int, int);
	using Press = void(__thiscall*)(Sexy::ButtonListener*, int);
	reinterpret_cast<PressWithCount>(aTable[0])(aListener, 28, 3);
	assert(aClick.mButtonId == 28 && aClick.mClicks == 5 && aClick.mPresses == 0);
	reinterpret_cast<Press>(aTable[1])(aListener, 32);
	assert(aClick.mButtonId == 32 && aClick.mClicks == 5 && aClick.mPresses == 1);

	// Also exercise the base bodies with different argument sizes.
	aButton.CheckboxChecked(1, true);
	Sexy::SliderListener aSlider;
	aSlider.SliderVal(2, 0.5);
	std::puts("Listener virtual dispatch passed.");
}
