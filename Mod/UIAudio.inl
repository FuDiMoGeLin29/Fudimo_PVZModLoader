#pragma once

// 主菜单按住“试听”播放 Sample，松开后播放随机变调的 Foley。
// 「音乐测试」与「守住左三列」共用本 Mod 的曲目。注册编号每次启动都要重新取得。
namespace UIAudio
{
	int gClick = -1;
	int gTap = -1;
	int gTap2 = -1;
	FoleyType gTapFoley = FOLEY_NONE;
	MusicTune gTune = MUSIC_TUNE_NONE;
	MusicTune gOnceTune = MUSIC_TUNE_NONE;

	class AudioButton : public IUIExtension, public Sexy::ButtonListener
	{
		LawnApp* mApp = nullptr;

	public:
		Sexy::Widget* CreateWidget(const UIScreenContext& theScreen) override
		{
			mApp = theScreen.mApp;
			auto aButton = MakeButton(0, this, "试听");
			if (aButton)
				aButton->Resize(220, 550, 117, 46); // 原版石头按钮，左 36 + 中 46 + 右 35
			return aButton; // 挂在菜单前景层，按钮在草叶动画之后绘制。
		}

		void OnRemoved(const UIScreenContext& theScreen, Sexy::Widget* theWidget) override
		{
			mApp = nullptr;
		}

		void ButtonPress(int theId) override
		{
			if (mApp && gClick >= 0)
				mApp->PlaySample(gClick);
		}

		void ButtonDepress(int theId) override
		{
			if (mApp && gTapFoley != FOLEY_NONE)
				mApp->PlayFoley(gTapFoley);
		}
	};

	bool Register(IObjectRegistry* registry)
	{
		// 用游戏资源演示，换成 sounds\my_click.wav 等独立文件名即可加载 Mod 自带音效。
		// 原版先查 pak，编号由加载器在音效管理器初始化后写入，不能用局部变量接收。
		if (!registry->RegisterNewSound("sounds\\buttonclick", gClick) ||
			!registry->RegisterNewSound("sounds\\tap", gTap) ||
			!registry->RegisterNewSound("sounds\\tap2", gTap2))
			return false;

		FoleyParams aFoley = {};
		aFoley.mPitchRange = 2.0f;
		aFoley.mSfxID[0] = &gTap;
		aFoley.mSfxID[1] = &gTap2;
		aFoley.mFoleyFlags = 1u << FOLEYFLAGS_DONT_REPEAT;
		gTapFoley = registry->RegisterNewFoley(aFoley);
		// 两种播放方式由原版 Music 按曲目选择。同一文件只加载一次。
		const char* aFile = "music\\fudimo_marimba.ogg";
		gTune = registry->RegisterNewMusic(aFile);
		gOnceTune = registry->RegisterNewMusic(aFile, false, 0, "MarimbaOnce");

		static AudioButton aButton;
		return gTapFoley != FOLEY_NONE && gTune != MUSIC_TUNE_NONE && gOnceTune != MUSIC_TUNE_NONE &&
			registry->RegisterNewUI(UIScreen::GameSelectorOverlay, &aButton);
	}
}
