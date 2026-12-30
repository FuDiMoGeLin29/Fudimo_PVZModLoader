#pragma once

namespace EventStageTests
{
	struct PlantListener : IPlantEvent
	{
		int calls = 0;
		int nested = 0;
		bool stop = false;
		Plant* other = nullptr;
		int getPlantType() override { return SEED_PEASHOOTER; }
		bool OnPlantStage(Plant* plant, IExtraClass*, const PlantEventContext& e) override
		{
			if (e.mStage == PlantEventStage::DamageRangeBegin)
			{
				++nested;
				*e.mDamageFlags = 0;
				return true;
			}
			++calls;
			if (other && plant != other)
			{
				// 同一发射的后续阶段不能递归进入，同一对象的其他操作和另一株植物仍可触发。
				CHECK(!EventStages::Dispatch(plant, { PlantEventStage::FireAfterType }));
				int flags = 19;
				CHECK(EventStages::Dispatch(plant, { .mStage = PlantEventStage::DamageRangeBegin, .mDamageFlags = &flags }));
				CHECK(!flags && EventStages::Dispatch(other, { PlantEventStage::FireBegin }));
			}
			return stop;
		}
	};

	struct OldListener : PlantListener
	{
		int GetVTableVersion() override { return IPlantEvent::StageVersion - 1; }
	};

	struct CardListener : ISeedPacketEvent
	{
		int calls = 0;
		bool OnSeedPacketStage(SeedPacket* card, const SeedPacketEventContext& e) override
		{
			CHECK(!card && e.mValue);
			++calls;
			int base = 50;
			auto next = e;
			next.mValue = &base;
			if (e.mSeedType == SEED_PEASHOOTER)
			{
				next.mSeedType = SEED_SUNFLOWER;
				CHECK(!EventStages::Dispatch(card, next));
				*e.mValue = 17;
				return true;
			}
			CHECK(e.mSeedType == SEED_SUNFLOWER);
			next.mSeedType = SEED_PEASHOOTER;
			CHECK(EventStages::Dispatch(card, next) && base == 17);
			*e.mValue = 0;
			return true;
		}
	};

	struct AnimationListener : IReanimationEvent
	{
		ReanimationEventStage stop = ReanimationEventStage::InitializeBegin;
		int getReanimationType() override { return REANIM_SUNFLOWER; }
		bool OnReanimationStage(Reanimation*, IExtraClass*, const ReanimationEventContext& e) override
		{
			return e.mStage == stop;
		}
	};

	static void TestCanceledAnimation(ModManager& manager)
	{
		AnimationListener event;
		auto& events = manager.getIReanimationEvents();
		CHECK(events.empty());
		events.push_back(&event);
		auto a = (Reanimation*)calloc(1, sizeof(Reanimation));
		CHECK(EventStages::TakeAnimationDeath(a) && a->mDead);
		ReanimatorDefinition def{};
		def.mTrackCount = 1;
		ReanimatorTrackInstance track{};
		for (auto stage : { ReanimationEventStage::InitializeBegin, ReanimationEventStage::InitializeAfterLoad })
		{
			a->mReanimationType = REANIM_SUNFLOWER;
			a->mDefinition = stage == ReanimationEventStage::InitializeBegin ? nullptr : &def;
			a->mDead = false;
			a->mFrameCount = 10;
			event.stop = stage;
			CHECK(EventStages::TakeAnimationInitialization(a, { .mStage = stage, .mReanimationType = REANIM_SUNFLOWER }));
			CHECK(a->mDead && !a->mFrameCount && a->mDefinition && !a->mDefinition->mTrackCount && !a->mTrackInstances);
			CHECK(!EventStages::TakeAnimationDeath(a));
		}
		a->mDead = false;
		a->mDefinition = &def;
		a->mTrackInstances = &track;
		a->mFrameCount = 12;
		event.stop = ReanimationEventStage::InitializeAfterTracks;
		CHECK(EventStages::TakeAnimationInitialization(a, { event.stop }));
		CHECK(a->mDefinition == &def && a->mTrackInstances == &track && !a->mDead && a->mFrameCount == 12);
		CHECK(!EventStages::TakeAnimationDeath(a));
		event.stop = ReanimationEventStage::DieBegin;
		CHECK(EventStages::TakeAnimationDeath(a) && !a->mDead);
		events.clear();
		free(a);
		puts("PASS: canceled reanimation, uninitialized destructor, and Mod-owned tracks");
	}

	struct BoardListener : IBoardEvent
	{
		int calls = 0;
		bool OnBoardStage(Board*, const BoardEventContext& e) override
		{
			if (e.mStage != BoardEventStage::CanPlantAtBegin) return false;
			++calls;
			*e.mReason = PLANTING_OK;
			return true;
		}
	};

	static void Run(ModManager& manager)
	{
		TestCanceledAnimation(manager);
		auto& plants = manager.getIPlantEvents();
		auto& cards = ModEventManager::gSeedPacketEvents;
		auto& boards = ModEventManager::gBoardEvents;
		CHECK(plants.empty() && cards.empty() && boards.empty());
		auto p = (Plant*)calloc(2, sizeof(Plant));
		p[0].mSeedType = p[1].mSeedType = SEED_PEASHOOTER;
		OldListener old;
		PlantListener first, last;
		plants = { &old, &first, &last };
		first.stop = true;
		first.other = p + 1;
		CHECK(EventStages::Dispatch(p, { PlantEventStage::FireBeforeProjectile }));
		CHECK(!old.calls && !old.nested && first.calls == 2 && first.nested == 1 && !last.calls);
		first.other = nullptr;
		first.stop = false;
		CHECK(!EventStages::Dispatch(p, { PlantEventStage::FireBeforeProjectile }));
		CHECK(first.calls == 3 && last.calls == 1);
		CHECK(!EventStages::Dispatch(p, { .mStage = PlantEventStage::InitializeBegin, .mSeedType = SEED_SUNFLOWER }));
		CHECK(first.calls == 3 && last.calls == 1);
		plants.clear();
		free(p);

		ModInformation mod;
		mod.mModId = "Stages";
		CardListener card, skipped;
		cards = { { &mod, &card, EventPriority::High }, { &mod, &skipped, EventPriority::Low } };
		int value = 50;
		CHECK(EventStages::Dispatch((SeedPacket*)nullptr, { .mStage = SeedPacketEventStage::CostAfterBase,
			.mSeedType = SEED_SUNFLOWER, .mValue = &value }));
		CHECK(card.calls == 2 && !skipped.calls && !value);
		cards.clear();

		auto b = (Board*)calloc(2, sizeof(Board));
		BoardEvents::Begin(b);
		BoardListener board;
		boards = { { &mod, &board, EventPriority::Normal } };
		PlantingReason result = PLANTING_NOT_HERE;
		BoardEventContext test{ .mStage = BoardEventStage::CanPlantAtBegin, .mReason = &result };
		CHECK(!EventStages::Dispatch(b + 1, test) && !board.calls && result == PLANTING_NOT_HERE);
		CHECK(EventStages::Dispatch(b, test) && board.calls == 1 && result == PLANTING_OK);
		boards.clear();
		BoardEvents::Begin(nullptr);
		free(b);
		puts("PASS: staged callbacks, legacy version gate, dispatch order, nested Fire, null packet and zero result");
	}
}
