#pragma once

namespace CrazyDaveDialogTests
{
	namespace D = NewCrazyDaveManager;

	class Guide : public INewCrazyDaveDialog
	{
	public:
		const char* name = "Lesson";
		int version = 1;
		int lastTicks = 0, restored = 0, ends = 0, cancelled = 0, completed = 0;
		bool changeDuringUpdate = false;
		const char* GetTypeId() override { return name; }
		int GetStepCount() override { return 5; }
		int GetSaveVersion() override { return version; }
		CrazyDaveStep GetStep(Board*, int step) override
		{
			using A = CrazyDaveAction;
			switch (step)
			{
			case 0: return { A::Say, "Hello" };
			case 1: return { A::Plant, nullptr, SEED_PEASHOOTER, 2, 3 };
			case 2: return { .mAction = A::CollectSun, .mSun = 35 };
			case 3: return { .mAction = A::Wait, .mTicks = 2 };
			default: return { A::Custom };
			}
		}
		void OnStepBegin(Board*, int, bool resume) override { if (resume) ++restored; }
		void OnStepEnd(Board*, int) override { ++ends; }
		void OnEnd(Board*, bool done) override { if (done) ++completed; else ++cancelled; }
		bool UpdateStep(Board* b, int, int ticks) override
		{
			lastTicks = ticks;
			if (!changeDuringUpdate) return false;
			b->AdvanceCrazyDaveDialog();
			return true;
		}
	};

	struct PageListener : IBoardEvent
	{
		BoardEventStage stop = BoardEventStage::ChangeSeedBankPageBegin;
		int attempts = 0, changes = 0;
		bool cancel = false;
		bool OnBoardStage(Board* b, const BoardEventContext& e) override
		{
			if (e.mStage == BoardEventStage::ChangeSeedBankPageBegin)
			{
				++attempts;
				if (cancel) b->StopCrazyDaveDialog();
			}
			return e.mStage == stop;
		}
		void SeedBankPageChanged(Board*, SeedBank*, int, int) override { ++changes; }
	};

	static void CheckPages(Board* b, ModInformation& mod, CrazyDaveDialogType script)
	{
		namespace Pages = SeedBankPages;
		auto enabled = Pages::gHooksReady;
		Pages::gHooksReady = true;
		auto bank = b->mSeedBank = (SeedBank*)calloc(1, sizeof(SeedBank));
		bank->mNumPackets = 12;
		CHECK(Pages::Prepare(b, 12));
		auto target = Pages::Packet(bank, 10);
		target->mPacketType = SEED_SUNFLOWER;
		bank->mSeedPackets[0].mPacketType = SEED_PEASHOOTER;
		auto& events = ModEventManager::gBoardEvents;
		CHECK(events.empty());
		PageListener listener;
		events.push_back({ &mod, &listener, EventPriority::High });

		CHECK(b->StartCrazyDaveDialog(script, 4));
		D::Update(b);
		D::gStep = { .mAction = CrazyDaveAction::SelectSeed, .mSeedIndex = 10 };
		D::Update(b);
		D::Update(b);
		CHECK(!b->mTutorialParticleID && !Pages::First(bank) && listener.attempts == 1);
		listener.stop = BoardEventStage::ChangeSeedBankPageAfterChange;
		CHECK(Pages::SetPage(bank, 1) && Pages::First(bank) == 10 && !listener.changes);
		D::Update(b);
		CHECK(b->mTutorialParticleID);
		D::gStep = { CrazyDaveAction::SelectSeed };
		D::Update(b);
		CHECK(!b->mTutorialParticleID && Pages::First(bank) == 10);
		listener.stop = {};
		CHECK(Pages::SetPage(bank, 0) && listener.changes == 1);
		CHECK(b->StopCrazyDaveDialog());

		// 翻页回调里可以终止任务。之后不能再为原任务显示箭头或执行 UpdateStep。
		CHECK(b->StartCrazyDaveDialog(script, 4));
		D::Update(b);
		D::gStep = { .mAction = CrazyDaveAction::SelectSeed, .mSeedIndex = 10 };
		listener.cancel = true;
		D::Update(b);
		CHECK(!b->mTutorialParticleID && b->GetCrazyDaveDialogStep() < 0);
		events.clear();
		Pages::Clear(b);
		Pages::gHooksReady = enabled;
		b->mSeedBank = nullptr;
		free(bank);
	}

	static void Run()
	{
		auto table = ModTypeManager::gRegisteredTypes;
		ModInformation mod;
		mod.mModId = "Guide";
		Guide script, other;
		other.name = "Other";
		CHECK(D::Register(nullptr, &mod) < 0);
		auto id = D::Register(&script, &mod);
		CHECK(id > 0 && D::Register(&script, &mod) < 0);
		CHECK(D::Register(&other, &mod) == id + 1);
		ModTypeManager::Init();
		CHECK(ModTypeManager::Find(ModType::CrazyDaveDialog, "Guide:Lesson") == id);

		auto b = (Board*)calloc(1, sizeof(Board));
		auto app = b->mApp = (LawnApp*)calloc(1, sizeof(LawnApp));
		app->mBoard = b;
		app->mGameScene = SCENE_LEVEL_INTRO;
		BoardEvents::Begin(b);
		CHECK(!b->StartCrazyDaveDialog(CRAZY_DAVE_DIALOG_NONE) && !b->StartCrazyDaveDialog(id, 5));
		CHECK(b->StartCrazyDaveDialog(id) && !b->StartCrazyDaveDialog(id));
		CHECK(!D::Update(b) && app->mCrazyDaveState == CRAZY_DAVE_OFF);
		app->mGameScene = SCENE_PLAYING;
		BoardEvents::Start(b);
		CHECK(D::Update(b) && app->mCrazyDaveState == CRAZY_DAVE_ENTERING);
		CHECK(D::MouseDown(b, 1) && b->GetCrazyDaveDialogStep() == 0);
		CHECK(D::Update(b) && app->mCrazyDaveState == CRAZY_DAVE_TALKING);
		CHECK(!D::MouseDown(b, -1));
		CHECK(D::KeyDown(b, VK_RETURN) && b->GetCrazyDaveDialogStep() == 1);
		CHECK(D::MouseDown(b, 1) && D::KeyDown(b, VK_SPACE) && b->GetCrazyDaveDialogStep() == 1);
		CHECK(!D::Update(b) && !D::KeyDown(b, VK_SPACE));
		CHECK(D::BlockPlant(b, 1, 3, SEED_PEASHOOTER));
		CHECK(D::BlockPlant(b, 2, 3, SEED_WALLNUT));
		CHECK(!D::BlockPlant(b, 2, 3, SEED_PEASHOOTER));
		auto plant = (Plant*)calloc(1, sizeof(Plant));
		plant->mSeedType = SEED_PEASHOOTER;
		plant->mPlantCol = 2;
		D::Planted(b, plant);
		D::Update(b);
		CHECK(b->GetCrazyDaveDialogStep() == 1);
		plant->mRow = 3;

		// 开始教程时，光标可能已拿着另一页的同种卡片。
		auto cursor = b->mCursorObject = (CursorObject*)calloc(1, sizeof(CursorObject));
		cursor->mCursorType = CURSOR_TYPE_PLANT_FROM_BANK;
		cursor->mType = SEED_PEASHOOTER;
		cursor->mSeedBankIndex = 0;
		D::gStep.mSeedIndex = 10;
		CHECK(D::BlockPlant(b, 2, 3, SEED_PEASHOOTER));
		D::Planted(b, plant);
		CHECK(!D::gDialog.mCompleted);
		D::gStep.mRestrictInput = false;
		CHECK(!D::BlockPlant(b, 2, 3, SEED_PEASHOOTER));
		D::gStep.mRestrictInput = true;
		cursor->mSeedBankIndex = 10;
		CHECK(!D::BlockPlant(b, 2, 3, SEED_PEASHOOTER));
		cursor->mCursorType = CURSOR_TYPE_PLANT_FROM_USABLE_COIN;
		CHECK(D::BlockPlant(b, 2, 3, SEED_PEASHOOTER));
		cursor->mCursorType = CURSOR_TYPE_PLANT_FROM_BANK;
		D::Planted(b, plant);
		free(cursor);
		b->mCursorObject = nullptr;
		D::Update(b);
		free(plant);
		CHECK(b->GetCrazyDaveDialogStep() == 2 && script.ends == 2);
		D::Update(b);
		b->mPaused = true;
		D::AddSun(b, 100);
		D::Update(b);
		CHECK(script.lastTicks == 1 && b->GetCrazyDaveDialogStep() == 2);
		b->mPaused = false;
		b->mSunMoney = 9980;
		D::AddSun(b, 80); // 只有 10 点能存入阳光槽。
		b->mSunMoney = 150;
		D::AddSun(b, -10);
		D::Update(b);
		CHECK(script.lastTicks == 2 && b->GetCrazyDaveDialogStep() == 2);

		bytes.clear();
		SaveGameContext writer = {};
		CHECK(D::Sync(&writer, b) && !bytes.empty());
		auto saved = bytes;
		BoardEvents::End(b);
		CHECK(!b->GetCrazyDaveDialogType() && script.cancelled == 1);

		// 换注册顺序后，原先编号 1 的脚本应当解析到 2。
		auto& entries = D::gDialogs.mEntries;
		std::swap(entries[0], entries[1]);
		auto key = ModTypeManager::TypeName(ModType::CrazyDaveDialog, "Guide:Lesson");
		ModTypeManager::gRegisteredTypes[key] = id + 1;
		ModTypeManager::gRegisteredTypes[{ ModType::CrazyDaveDialog, "Guide:Other" }] = id;
		ModTypeManager::Init();
		auto read = Reader();
		CHECK(D::Sync(&read, b));
		D::Restore(b);
		BoardEvents::Loaded(b);
		CHECK(b->GetCrazyDaveDialogType() == id + 1 && b->GetCrazyDaveDialogStep() == 2);
		D::Update(b);
		CHECK(script.restored == 1 && !other.restored && script.lastTicks == 3);
		D::AddSun(b, 24);
		D::Update(b);
		CHECK(b->GetCrazyDaveDialogStep() == 2);
		int ticks = script.lastTicks;
		D::AddSun(b, 1);
		D::Update(b);
		CHECK(script.lastTicks == ticks);
		CHECK(b->GetCrazyDaveDialogStep() == 3);
		D::Update(b);
		D::Update(b);
		CHECK(b->GetCrazyDaveDialogStep() == 4);
		script.changeDuringUpdate = true;
		D::Update(b);
		CHECK(b->GetCrazyDaveDialogStep() == -1 && script.completed == 1 && script.ends == 5);
		CHECK(!b->StopCrazyDaveDialog() && !b->AdvanceCrazyDaveDialog());

		script.changeDuringUpdate = false;
		CheckPages(b, mod, (CrazyDaveDialogType)(id + 1));

		// 没有对话时不改变原档布局，读到旧关卡的标记也不能吞掉。
		bytes.clear();
		CHECK(D::Sync(&writer, b) && bytes.empty());
		int magic = 0x3130474D;
		writer.SyncInt(magic);
		read = Reader();
		CHECK(D::Sync(&read, b) && !read.mBuffer.mReadBitPos);
		for (size_t n = 4; n < saved.size(); ++n)
		{
			bytes.assign(saved.begin(), saved.begin() + n);
			read = Reader();
			CHECK(!D::Sync(&read, b));
		}
		bytes = saved;
		// 不兼容的剧本和卸载的 Mod 都需要确认，拒绝清理时由整局读档流程中止。
		for (bool removed : { false, true })
		{
			if (removed) ModTypeManager::gTypes.erase(key);
			else ++script.version;
			for (bool accept : { false, true })
			{
				HasWarning::Reset();
				acceptCleanup = accept;
				read = Reader();
				CHECK(D::Sync(&read, b) && HasWarning::Cancelled() == !accept && HasWarning::Cleaning() == accept);
				if (accept)
				{
					D::Restore(b);
					CHECK(b->GetCrazyDaveDialogType() == CRAZY_DAVE_DIALOG_NONE);
				}
			}
		}
		HasWarning::Reset();
		acceptCleanup = false;
		bytes.clear();
		BoardEvents::End(b);
		entries.clear();
		ModTypeManager::gRegisteredTypes = std::move(table);
		ModTypeManager::Init();
		free(b);
		free(app);
		puts("PASS: Dave guide, pause, target, cleanup, stable names, partial sun, single advance, truncation and missing scripts");
	}
}
