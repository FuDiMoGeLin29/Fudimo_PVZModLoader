#pragma once

// 独立小游戏。戴夫的步骤由框架保存，本关只记录最后一句是否已正常结束。
namespace DaveLesson
{
	static CrazyDaveDialogType gDialog = CRAZY_DAVE_DIALOG_NONE;
	static int gMode = -1;
	static bool gCompleted = false;
	constexpr int COL = 2;
	constexpr int ROW = 2;

	class Guide : public INewCrazyDaveDialog
	{
	public:
		enum Step { Welcome, Collect, Select, PlantPea, Explain, Defend, Pick, Remove, Finish, Count };
		const char* GetTypeId() override { return "FirstLesson"; }
		int GetStepCount() override { return Count; }

		CrazyDaveStep GetStep(Board*, int step) override
		{
			using Action = CrazyDaveAction;
			switch (step)
			{
			case Welcome: return { Action::Say, "嘿，邻居！先收下这颗阳光。" };
			case Collect: return { Action::CollectSun, "点击阳光，等它飞到阳光槽。" };
			case Select: return { Action::SelectSeed, "拿起豌豆射手。", SEED_PEASHOOTER };
			case PlantPea: return { Action::Plant, "把它种在箭头指着的格子上。", SEED_PEASHOOTER, COL, ROW };
			case Explain: return { Action::Say, "看仔细了！这株豌豆射手会发射寒冰豌豆。" };
			case Defend: return { Action::Custom, "观察寒冰豌豆，等僵尸倒下。" };
			case Pick: return { Action::PickShovel, "拿起铲子。" };
			case Remove: return { Action::Shovel, "铲掉刚才种下的豌豆射手。", SEED_PEASHOOTER, COL, ROW };
			default: return { Action::Say, "干得漂亮！这片草坪就交给你了。" };
			}
		}

		void OnStepBegin(Board* b, int step, bool restored) override
		{
			// 续关时场上的阳光和僵尸已由游戏恢复。
			if (restored) return;
			if (step == Collect) b->AddCoin(355, 145, COIN_SUN, COIN_MOTION_FROM_SKY);
			if (step == Defend) b->AddZombieInRow(ZOMBIE_NORMAL, ROW, 0);
		}

		void OnEnd(Board* b, bool completed) override
		{
			if (b->mApp->mGameMode == gMode) gCompleted = completed;
		}

		bool UpdateStep(Board* b, int step, int ticks) override
		{
			// 阳光过期后补一颗，玩家离开一会儿也能继续。
			if (step == Collect && ticks % 100 == 0)
			{
				Coin* coin = nullptr;
				while (b->IterateCoins(coin))
					if (!coin->mDead && coin->mType == COIN_SUN) return false;
				b->AddCoin(355, 145, COIN_SUN, COIN_MOTION_FROM_SKY);
			}
			if (step != Defend) return false;
			Zombie* zombie = nullptr;
			while (b->IterateZombies(zombie))
				if (!zombie->IsDeadOrDying()) return false;
			return true;
		}
	};

	class IcePea : public IPlantEvent
	{
	public:
		int getPlantType() override { return SEED_PEASHOOTER; }
		bool OnPlantStage(Plant* plant, IExtraClass*, const PlantEventContext& event) override
		{
			// 只在本关接管。原版已计算发射点、播放音效，尚未调用 AddProjectile。
			if (event.mStage != PlantEventStage::FireBeforeProjectile ||
				!plant->mBoard || plant->mApp->mGameMode != gMode) return false;
			auto shot = plant->mBoard->AddProjectile(event.mX, event.mY, plant->mRenderOrder - 1, event.mRow, PROJECTILE_SNOWPEA);
			if (shot)
			{
				shot->mDamageRangeFlags = plant->GetDamageRangeFlags(event.mWeapon);
				shot->mMotionType = MOTION_STRAIGHT;
			}
			return true; // 到这里结束本次 Fire，避免再多发一颗普通豌豆。
		}
	};

	class Game : public INewMiniGame, public IMiniGameSave
	{
	public:
		const char* GetLevelId() override { return "DaveLesson"; }
		MiniGameDefinition GetMiniGameDefinition() override
		{
			static const int cards[] = { SEED_PEASHOOTER, SEED_SUNFLOWER };
			static const int zombies[] = { ZOMBIE_NORMAL };
			MiniGameDefinition def;
			def.mName = "戴夫的第一课";
			def.mIconIndex = 0;
			def.mBackground = BACKGROUND_1_DAY;
			def.mConveyorBelt = 0;
			def.mSeedTypes = cards;
			def.mSeedCount = 2;
			def.mStartingSun = 75;
			def.mZombieTypes = zombies;
			def.mZombieTypeCount = 1;
			def.mFlags = MINIGAME_MANUAL_SPAWN | MINIGAME_NO_SUN;
			return def;
		}
		void GetLevelSettings(MiniGameSettings& settings) override
		{
			settings.mChooseSeeds = 0;
			settings.mShowShovel = 1;
		}
		void StartLevel(Board* b) override
		{
			gCompleted = false;
			b->StartCrazyDaveDialog(gDialog);
		}
		// 最后一句结束到戴夫退场之间也可以保存。手动停止或清理不兼容脚本不算通关。
		IMiniGameSave* GetMiniGameSave() override { return this; }
		void SavingData(uint8_t*& data, int& size, Board*, IExtraClass*) override
		{
			size = 1;
			data = new uint8_t[1]{ (uint8_t)gCompleted };
		}
		void SavingDataFree(uint8_t* data) override { delete[] data; }
		void ReadingData(uint8_t* data, int size, Board*, IExtraClass*) override
		{
			gCompleted = size == 1 && data && data[0] == 1;
		}
		bool OnBoardStage(Board* b, const BoardEventContext& event) override
		{
			// 防守期间禁止提前拿走铲子。命中检测已完成，原版还没处理这次点击。
			return event.mStage == BoardEventStage::MouseDownAfterHitTest && event.mHit &&
				event.mHit->mObjectType == OBJECT_TYPE_SHOVEL && b->GetCrazyDaveDialogStep() == Guide::Defend;
		}
		MiniGameResult Update(Board* b) override
		{
			if (b->GetCrazyDaveDialogType() != CRAZY_DAVE_DIALOG_NONE || b->mApp->mCrazyDaveState != CRAZY_DAVE_OFF)
				return MINIGAME_PLAYING;
			return gCompleted ? MINIGAME_WIN : MINIGAME_LOSE;
		}
	};

	bool Register(IObjectRegistry* registry)
	{
		static Guide guide;
		static Game game;
		static IcePea pea;
		gDialog = registry->RegisterNewCrazyDaveDialog(&guide);
		if (gDialog <= CRAZY_DAVE_DIALOG_NONE) return false;
		gMode = registry->RegisterNewMiniGame(&game);
		if (gMode < 0) return false;
		registry->RegisterPlantEvent(&pea);
		return true;
	}
}
