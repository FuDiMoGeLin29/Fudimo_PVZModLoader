// 顶部卡槽和下方植物列表各自翻页。这里的下标始终是卡槽的全局下标。
namespace SeedChooserBank
{
	using namespace SeedBankPages;

	static SeedBank* Bank(SeedChooserScreen* theScreen)
	{
		return theScreen->mBoard->mSeedBank;
	}

	static ChosenSeed& Chosen(SeedChooserScreen* theScreen, int theType)
	{
		if (theType < NUM_SEED_TYPES) return theScreen->mChosenSeeds[theType];
		return reinterpret_cast<ChosenSeed*>(theScreen + 1)[theType - NUM_SEED_TYPES];
	}

	static bool Visible(SeedChooserScreen* theScreen, const ChosenSeed& theSeed, int theType)
	{
		if (theSeed.mSeedState == SEED_IN_BANK || theSeed.mSeedState == SEED_FLYING_TO_BANK)
		{
			auto aBank = Bank(theScreen);
			return !Paged(aBank) || OnPage(aBank, theSeed.mSeedIndexInBank);
		}
		return gPages.IsVisible(theType, theSeed.mSeedState);
	}

	static bool Allowed(SeedChooserScreen* theScreen, SeedType theType)
	{
		auto aApp = theScreen->mApp;
		if (theType != SEED_IMITATER && gPages.GetSlot(theType) < 0) return false;
		// 1051 的 Draw、SeedHitTest、FindSeedInBank 对机枪射手单独检查商店购买记录。
		if (theType == SEED_GATLINGPEA)
		{
			if (!aApp->mPlayerInfo || aApp->mPlayerInfo->mPurchases[STORE_ITEM_PLANT_GATLINGPEA] <= 0) return false;
		}
		else if (!aApp->SeedTypeAvailable(theType)) return false;
		if (aApp->mGameMode == GAMEMODE_CHALLENGE_LAST_STAND && theScreen->SeedNotAllowedToPick(theType)) return false;
		return !theScreen->SeedNotAllowedDuringTrial(theType);
	}

	static SeedType ImitaterTarget(SeedChooserScreen* theScreen)
	{
		// 模仿者弹窗的第一页是普通植物，后续页是隐藏植物和 Mod 植物，功能卡不能被模仿。
		int aEnd = SeedChooserPages::FIRST_MOD_SEED + (int)gModManager->getINewPlants().size();
		for (int i = 0; i < aEnd; ++i)
		{
			if (i >= SEED_GATLINGPEA && i < SEED_EXPLODE_O_NUT) continue;
			if (Allowed(theScreen, (SeedType)i)) return (SeedType)i;
		}
		return SEED_NONE;
	}

	static bool Available(SeedChooserScreen* theScreen, SeedType theType)
	{
		auto aState = Chosen(theScreen, theType).mSeedState;
		if (theType == SEED_IMITATER)
			return aState == SEED_PACKET_HIDDEN && Allowed(theScreen, theType) && ImitaterTarget(theScreen) != SEED_NONE;
		return aState == SEED_IN_CHOOSER && Allowed(theScreen, theType);
	}

	static bool CanStart(SeedChooserScreen* theScreen)
	{
		if (theScreen->mSeedsInFlight) return false;
		if (theScreen->mSeedsInBank >= Bank(theScreen)->mNumPackets) return true;
		// 选不满时遍历所有页，不能把隐藏卡、未解锁卡或中间保留的 SeedType 算作可选卡。
		for (int i = 0; i < gSeedCount; ++i)
			if (Available(theScreen, (SeedType)i)) return false;
		return true;
	}

	static void UpdateStart(SeedChooserScreen* theScreen)
	{
		if (!Paged(Bank(theScreen)) || !theScreen->mStartButton || theScreen->mChooseState != CHOOSE_NORMAL) return;
		bool aCanStart = CanStart(theScreen);
		if (theScreen->mStartButton->mDisabled == aCanStart)
			theScreen->EnableStartButton(aCanStart);
	}

	// 只挪动实际选中的卡。移到上一页最后一列时从右侧补入，不从这一页第一列横穿卡槽。
	static void ShiftSeeds(SeedChooserScreen* theScreen, int theRemoved)
	{
		for (int i = 0; i < gSeedCount; ++i)
		{
			auto& s = Chosen(theScreen, i);
			if (s.mSeedState != SEED_IN_BANK || s.mSeedIndexInBank <= theRemoved) continue;
			--s.mSeedIndexInBank;
			theScreen->GetSeedPositionInBank(s.mSeedIndexInBank, s.mEndX, s.mEndY);
			s.mTimeStartMotion = theScreen->mSeedChooserAge;
			s.mTimeEndMotion = s.mTimeStartMotion + 15;
			s.mStartX = s.mSeedIndexInBank % SEEDBANK_MAX == SEEDBANK_MAX - 1 ? s.mEndX + 51 : s.mX;
			s.mStartY = s.mY;
			s.mSeedState = SEED_FLYING_TO_BANK;
			++theScreen->mSeedsInFlight;
		}
	}

	static void BeginRepick(SeedChooserScreen* theScreen)
	{
		auto bank = Bank(theScreen);
		for (int i = 0; i < bank->mNumPackets; ++i)
		{
			auto p = Packet(bank, i);
			if (p->mPacketType >= 0 && p->mPacketType < gSeedCount)
			{
				auto& s = Chosen(theScreen, p->mPacketType);
				s.mRefreshing = p->mRefreshing;
				s.mRefreshCounter = p->mRefreshCounter;
			}
			p->mPacketType = p->mImitaterType = SEED_NONE;
		}
		ShowSlot(bank, 0);
	}

	static void FillBank(SeedChooserScreen* theScreen)
	{
		auto bank = Bank(theScreen);
		for (int i = 0; i < bank->mNumPackets; ++i)
		{
			auto p = Packet(bank, i);
			p->mPacketType = p->mImitaterType = SEED_NONE;
			p->mRefreshing = false;
		}
		// 选不满时保留空槽，不将 FindSeedInBank 返回的 SEED_NONE 当作下标。
		for (int i = 0; i < gSeedCount; ++i)
		{
			auto& s = Chosen(theScreen, i);
			if (s.mSeedState != SEED_IN_BANK) continue;
			auto p = Packet(bank, s.mSeedIndexInBank);
			if (!p) continue;
			p->SetPacketType((SeedType)i, s.mImitaterType);
			if (!s.mRefreshing) continue;
			p->mRefreshCounter = s.mRefreshCounter;
			p->mRefreshTime = Plant::GetRefreshTime(p->mPacketType, p->mImitaterType);
			p->mRefreshing = true;
			p->mActive = false;
		}
		ShowSlot(bank, 0);
	}

	static void PickRandom(SeedChooserScreen* theScreen)
	{
		// 按剩余候选数抽取，避免原版在可选种类少于槽数时重复抽取同一批卡。
		std::vector<SeedType> aCandidates;
		for (int i = 0; i < gSeedCount; ++i)
		{
			auto& s = Chosen(theScreen, i);
			if (s.mSeedState == SEED_FLYING_TO_CHOOSER || s.mSeedState == SEED_FLYING_TO_BANK)
				theScreen->LandFlyingSeed(s);
		}
		for (int i = 0; i < gSeedCount; ++i)
			if (i != SEED_IMITATER && Available(theScreen, (SeedType)i)) aCandidates.push_back((SeedType)i);
		while (theScreen->mSeedsInBank < Bank(theScreen)->mNumPackets)
		{
			SeedType aType = SEED_IMITATER;
			if (!aCandidates.empty())
			{
				int n = Sexy::Rand((int)aCandidates.size());
				aType = aCandidates[n];
				aCandidates[n] = aCandidates.back();
				aCandidates.pop_back();
			}
			else if (!Available(theScreen, aType)) break;
			auto& s = Chosen(theScreen, aType);
			if (aType == SEED_IMITATER) s.mImitaterType = ImitaterTarget(theScreen);
			s.mSeedState = SEED_IN_BANK;
			s.mSeedIndexInBank = theScreen->mSeedsInBank++;
			theScreen->GetSeedPositionInBank(s.mSeedIndexInBank, s.mX, s.mY);
			s.mEndX = s.mStartX = s.mX;
			s.mEndY = s.mStartY = s.mY;
			s.mTimeStartMotion = s.mTimeEndMotion = 0;
		}
		if (CanStart(theScreen)) theScreen->CloseSeedChooser();
	}

	// 菜单按钮底边 y=36，十槽时铲子右边界 x=680。绘制和命中共用这两块屏幕区域。
	static Sexy::Rect ButtonRect(bool theNext)
	{
		return Sexy::Rect(theNext ? 765 : 683, 40, 32, 32);
	}

	static bool ShowButtons(SeedBank* theBank)
	{
		if (!Paged(theBank) || !theBank->mVisible || !theBank->mApp) return false;
		auto app = theBank->mApp;
		if (app->mGameScene == SCENE_PLAYING) return true;
		auto screen = app->mSeedChooserScreen;
		return app->mGameScene == SCENE_LEVEL_INTRO && screen && screen->mMouseVisible &&
			screen->mChooseState == CHOOSE_NORMAL && theBank->mBoard->mCutScene &&
			theBank->mBoard->mCutScene->mSeedChoosing;
	}

	static int Direction(SeedBank* theBank, int x, int y)
	{
		if (!ShowButtons(theBank)) return 0;
		y -= theBank->mY;
		if (ButtonRect(false).Contains(x, y)) return -1;
		if (ButtonRect(true).Contains(x, y)) return 1;
		return 0;
	}

	static bool Click(SeedBank* theBank, int x, int y, int theClickCount)
	{
		if (theClickCount <= 0) return false;
		int direction = Direction(theBank, x, y);
		if (!direction) return false;
		TurnPage(theBank, direction);
		theBank->mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
		return true;
	}
}

bool SeedChooserScreenHook::InitBankHooks()
{
	using namespace HookAsm;
	using namespace SeedChooserBank;
	bool aSuccess = true;
	auto Install = [&](LPVOID theAddress, HookCallBack theCallback) {
		if (aSuccess && HookBegin(theAddress, theCallback) != ErrorOk) aSuccess = false;
	};

	// SeedBank::Draw 在选卡时已经抵消了镜头偏移，进关后卡槽同样在 HUD 坐标系中。
	Install((LPVOID)0x489933, [](Register& r) {
		auto bank = (SeedBank*)r.edi;
		if (ShowButtons(bank)) DrawBankButtons(bank, (Sexy::Graphics*)r.ebp);
	});
	Install((LPVOID)0x40E5DD, [](Register& r) {
		auto board = (Board*)r.edi;
		if (!Direction(board->mSeedBank, r.esi, r.ebx)) return;
		r.ebx = Sexy::CURSOR_HAND;
		r.eip = 0x40E715;
	});
	Install((LPVOID)0x411F60, [](Register& r) {
		auto board = (Board*)r.edi;
		auto args = (int*)r.ebp;
		if (board->mPaused || board->mApp->mGameScene != SCENE_PLAYING ||
			!Click(board->mSeedBank, args[2], args[3], r.ebx)) return;
		board->mIgnoreMouseUp = true;
		r.eip = 0x412325;
	});

	// 上方空槽轮廓、选中卡和飞行中的卡都只绘制当前页。
	Install((LPVOID)0x4848FA, [](Register& r) {
		auto bank = (SeedBank*)r.edx;
		if (!Paged(bank)) return;
		r.edi = First(bank);
		r.ebx = r.edi + VisibleCount(bank);
		r.eip = 0x4848FF;
	});
	Install((LPVOID)0x484B48, [](Register& r) {
		auto s = (ChosenSeed*)r.eax;
		if (s->mSeedState == SEED_FLYING_TO_BANK && !Visible((SeedChooserScreen*)r.esi, *s, s->mSeedType))
			r.eip = 0x484B7A;
	});
	Install((LPVOID)0x486030, [](Register& r) {
		auto screen = (SeedChooserScreen*)r.eax;
		ShowSlot(Bank(screen), screen->mSeedsInBank);
	});
	Install((LPVOID)0x485E9F, [](Register& r) {
		auto screen = (SeedChooserScreen*)r.esi;
		auto bank = Bank(screen);
		if (!Paged(bank)) return;
		ShiftSeeds(screen, r.ebx);
		// 后面的原版循环从下一槽开始。已完成补位，让它直接执行最后一张退卡的流程。
		r.ebx = bank->mNumPackets - 1;
	});

	// 保留原版的开局提示、升级植物检查以及 EndSeedChooser 的收尾。
	Install((LPVOID)0x485D30, [](Register& r) {
		auto screen = (SeedChooserScreen*)r.esi;
		if (!Paged(Bank(screen))) return;
		r.eip = r.edi == 101 || CanStart(screen) ? 0x485D41 : 0x485D6C;
	});
	Install((LPVOID)0x4859B0, [](Register& r) {
		auto screen = *(SeedChooserScreen**)(r.esp + 4);
		if (!Paged(Bank(screen))) return;
		PickRandom(screen);
		r.eip = Asm_Ret(4);
	});
	Install((LPVOID)0x486D29, [](Register& r) {
		auto screen = (SeedChooserScreen*)r.ebx;
		if (!Paged(Bank(screen))) return;
		FillBank(screen);
		r.eip = 0x486E39;
	});
	Install((LPVOID)0x483E47, [](Register& r) {
		auto screen = (SeedChooserScreen*)r.ebp;
		if (!Paged(Bank(screen))) return;
		BeginRepick(screen);
		r.eip = 0x483EB6;
	});
	return aSuccess;
}
