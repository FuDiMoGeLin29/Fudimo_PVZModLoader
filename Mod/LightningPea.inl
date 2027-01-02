#pragma once
#include <vector>

// 教程关「闪电接力」。只替换本关豌豆射手使用的弹种，保留原版瞄准、开火和首击结算。
namespace LightningPea
{
	constexpr int MaxJumps = 3;       // 首击之外，最多再命中几只
	constexpr int JumpRange = 170;    // 每次从上一个目标重新量距离（像素）
	constexpr int JumpDamage = 35;
	constexpr int FlashTicks = 32;
	int gMode = -1;
	int gZap = -1;
	ProjectileType gBolt = (ProjectileType)-1;

	class Shooter : public IPlantEvent
	{
	public:
		int getPlantType() override { return SEED_PEASHOOTER; }

		ProjectileType GetFireProjectileType(Plant* plant, IExtraClass*) override
		{
			if (gMode >= 0 && plant->mApp && plant->mApp->mGameMode == gMode)
				return gBolt;
			return (ProjectileType)-1; // 不改其他关卡或其他 Mod 已选的子弹
		}
	};

	// 每颗电豌豆记录自己的发射位置，拖尾不会伸到枪口后面。
	struct ShotData
	{
		float mLaunchX;
	};

	class Bolt : public INewProjectile
	{
	public:
		const char* GetTypeId() override { return "TestProjectile"; }
		ProjectileDefinition GetProjectileDef() override { return { gBolt, 0, 40 }; }
		Sexy::Image* GetProjectileImage(Projectile*, IExtraClass*) override
		{
			return Sexy::IMAGE_PROJECTILESNOWPEA;
		}
		void Initialize(Projectile* shot, IExtraClass* extra) override
		{
			auto data = (ShotData*)extra->getProjectileExtraClassPointer(shot);
			if (data) data->mLaunchX = shot->mPosX;
		}
		void Draw(Projectile* shot, IExtraClass* extra, Sexy::Graphics* g) override;
	};

	struct Flash
	{
		Sexy::FPoint mFrom;
		Sexy::FPoint mTo;
		int mTick;
	};

	class Game : public INewMiniGame
	{
	public:
		std::vector<Flash> mFlashes;
		int mLastZap = -12;

		void ClearEffects()
		{
			mFlashes.clear();
			mLastZap = -12;
		}

		const char* GetLevelId() override { return "LightningRelay"; }
		MiniGameDefinition GetMiniGameDefinition() override
		{
			static const int cards[] = { SEED_PEASHOOTER, SEED_SUNFLOWER, SEED_WALLNUT, SEED_CHERRYBOMB };
			static const int zombies[] = { ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE, ZOMBIE_PAIL };
			MiniGameDefinition def;
			def.mName = "闪电接力";
			def.mBackground = BACKGROUND_2_NIGHT;
			def.mStartingSun = 400;
			def.mConveyorBelt = 0;
			def.mSeedTypes = cards;
			def.mSeedCount = (int)std::size(cards);
			def.mZombieTypes = zombies;
			def.mZombieTypeCount = (int)std::size(zombies);
			def.mWaveCount = 10;
			return def;
		}

		void GetLevelSettings(MiniGameSettings& settings) override
		{
			settings.mChooseSeeds = 0;
			settings.mShowShovel = 1;
			settings.mGraveStones = 0;
			settings.mFirstWaveDelay = 850;
			settings.mWavesPerFlag = 5;
		}

		// 第一发就能跨行接力。续关时框架会还原场上对象，不会再布阵一次。
		void StartLevel(Board* board) override
		{
			board->AddPlant(1, 2, SEED_PEASHOOTER);
			const Sexy::Point group[] = { { 355, 2 }, { 448, 1 }, { 551, 2 }, { 649, 3 } };
			for (auto pos : group)
			{
				auto zombie = board->AddZombieInRow(ZOMBIE_NORMAL, pos.mY, Zombie::ZOMBIE_WAVE_DEBUG);
				if (!zombie) continue;
				zombie->mX = pos.mX;
				zombie->mPosX = (float)pos.mX;
			}
		}

		// 闪电只存命中瞬间的坐标，不保留会失效的僵尸指针，也不用写进存档。
		void Initialize(Board*) override { ClearEffects(); }
		void OnLoaded(Board*) override { ClearEffects(); }
		void EndLevel(Board*, bool) override { ClearEffects(); }
		MiniGameResult Update(Board* board) override
		{
			std::erase_if(mFlashes, [board](const Flash& flash) {
				return board->mMainCounter - flash.mTick >= FlashTicks;
			});
			return MINIGAME_PLAYING;
		}
		void Draw(Board* board, Sexy::Graphics* g) override;
	};
	static Game gGame;

	static Sexy::FPoint Center(Zombie* zombie)
	{
		auto rect = zombie->GetZombieRect();
		return { rect.mX + rect.mWidth * 0.5f, rect.mY + rect.mHeight * 0.5f };
	}

	static Zombie* FindNext(Projectile* shot, Sexy::FPoint from, const ZombieID* hit, int count)
	{
		Board* board = shot->mBoard;
		Zombie* nearest = nullptr;
		double range = JumpRange * JumpRange;
		Zombie* zombie = nullptr;
		while (board->IterateZombies(zombie))
		{
			if (zombie->mDead || zombie->mMindControlled || zombie->IsDeadOrDying() ||
				!zombie->IsOnBoard() || !zombie->EffectedByDamage(shot->mDamageRangeFlags)) continue;
			if (std::find(hit, hit + count, board->ZombieGetID(zombie)) != hit + count) continue;
			auto pos = Center(zombie);
			if (pos.mX < 0 || pos.mX >= 800) continue;
			double dx = pos.mX - from.mX, dy = pos.mY - from.mY;
			double distance = dx * dx + dy * dy;
			if (distance > range) continue;
			range = distance;
			nearest = zombie;
		}
		return nearest;
	}

	class Chain : public IProjectileEvent
	{
	public:
		int getProjectileType() override { return gBolt; }

		bool OnImpact(Projectile* shot, IExtraClass*, Zombie* first) override
		{
			if (!first || !shot->mBoard || !shot->mApp || shot->mApp->mGameMode != gMode) return true;
			Board* board = shot->mBoard;
			ZombieID hit[MaxJumps + 1] = { board->ZombieGetID(first) };
			auto from = Center(first);
			gGame.mFlashes.push_back({ from, from, board->mMainCounter });
			for (int i = 1; i <= MaxJumps; ++i)
			{
				Zombie* next = FindNext(shot, from, hit, i);
				if (!next) break;
				hit[i] = board->ZombieGetID(next);
				auto to = Center(next);
				gGame.mFlashes.push_back({ from, to, board->mMainCounter + 3 * i });
				from = to;
				// 同时命中多发时，避免音效叠在一起。
				if (i == 1 && gZap >= 0 && board->mMainCounter - gGame.mLastZap >= 12)
				{
					shot->mApp->PlaySample(gZap);
					gGame.mLastZap = board->mMainCounter;
				}
				next->TakeDamage(JumpDamage, 0);
			}
			return true; // 首个目标由原版命中流程处理一次，随后销毁子弹。
		}
	};

	bool Register(IObjectRegistry* registry)
	{
		static Bolt bolt;
		static Shooter shooter;
		static Chain chain;
		gBolt = (ProjectileType)registry->getIModInformation()->getNewProjectileStartType();
		registry->RegisterNewSound("sounds\\fudimo_zap.wav", gZap, "RelayZap");
		registry->RegisterNewProjectile(&bolt);
		registry->RegisterProjectileExtraClass(sizeof(ShotData));
		gMode = registry->RegisterNewMiniGame(&gGame);
		if (gMode < 0) return false;
		registry->RegisterPlantEvent(&shooter);
		registry->RegisterProjectileEvent(&chain);
		return true;
	}

	void Bolt::Draw(Projectile* shot, IExtraClass* extra, Sexy::Graphics* g)
	{
		auto data = (ShotData*)extra->getProjectileExtraClassPointer(shot);
		if (!data) return;
		Fudimo::GraphicsEx pen(*g);
		float length = std::clamp(shot->mPosX - data->mLaunchX, 0.0f, 58.0f);
		Sexy::FPoint head(13, 13);
		if (length > 1)
		{
			pen.DrawLineF({ 13 - length, 13 }, head, { 54, 135, 255, 115 }, 9);
			pen.DrawLineF({ 13 - length, 13 }, head, { 113, 248, 255, 240 }, 3);
		}
		pen.DrawCircleFilledF(head, 16, { 38, 199, 255, 82 });
		pen.DrawCircleF(head, 13, { 165, 255, 255, 240 }, 2);
		pen.DrawCircleFilledF(head, 6, { 240, 255, 255, 235 });
	}

	void Game::Draw(Board* board, Sexy::Graphics* g)
	{
		if (mFlashes.empty()) return;
		Fudimo::GraphicsEx pen(*g);
		for (const auto& flash : mFlashes)
		{
			int age = board->mMainCounter - flash.mTick;
			if (age < 0 || age >= FlashTicks) continue;
			int alpha = 255 * (FlashTicks - age) / FlashTicks;
			auto a = flash.mFrom, b = flash.mTo;
			double dx = b.mX - a.mX, dy = b.mY - a.mY;
			// 根据游戏时钟改变折线。暂停时不闪动，绘制也不消耗游戏的随机数。
			if (dx * dx + dy * dy > 1)
			{
				const float jitter[] = { -0.05f, 0.03f, -0.09f, 0.06f, 0.01f, 0.08f, -0.04f };
				Sexy::FPoint arc[9];
				arc[0] = a;
				arc[8] = b;
				for (int i = 1; i < 8; ++i)
				{
					float offset = jitter[(i + age / 4) % 7];
					arc[i] = { a.mX + dx * i / 8 - dy * offset, a.mY + dy * i / 8 + dx * offset };
				}
				// 细小分叉先消退，主电弧再消失。
				for (int i : { 2, 5 })
				{
					double side = i == 2 ? 0.14 : -0.14;
					Sexy::FPoint fork[] = {
						arc[i],
						{ arc[i].mX + 0.12 * dx - side * dy, arc[i].mY + 0.12 * dy + side * dx },
						{ arc[i].mX + 0.08 * dx - side * dy, arc[i].mY + 0.08 * dy + side * dx },
						{ arc[i].mX + 0.17 * dx - 1.6 * side * dy, arc[i].mY + 0.17 * dy + 1.6 * side * dx }
					};
					pen.DrawPolylineF(fork, 4, { 144, 244, 255, alpha * alpha / 255 }, 2);
				}
				pen.DrawPolylineF(arc, 9, { 63, 102, 255, alpha / 3 }, 16);
				pen.DrawPolylineF(arc, 9, { 38, 222, 255, alpha }, 7);
				pen.DrawPolylineF(arc, 9, { 255, 255, 255, alpha }, 3);
			}
			if (age < 18)
			{
				const Sexy::FPoint sparks[] = { { -0.6,-0.8 }, { 0.8,-0.6 }, { 0.6,0.8 }, { -0.8,0.6 } };
				double start = 10 + age * 1.9, end = start + (18 - age) * 0.65;
				for (auto dir : sparks)
					pen.DrawLineF({ b.mX + start * dir.mX, b.mY + start * dir.mY },
						{ b.mX + end * dir.mX, b.mY + end * dir.mY }, { 184, 250, 255, alpha }, 2);
			}
			pen.DrawCircleF(b, 12.0f + age, { 89, 232, 255, alpha }, 2, 20);
			pen.DrawCircleFilledF(b, 20, { 62, 183, 255, alpha / 2 }, 20);
			float r = 4 + alpha / 15.0f;
			pen.DrawLineF({ b.mX - r, b.mY }, { b.mX + r, b.mY }, { 211, 255, 255, alpha }, 3);
			pen.DrawLineF({ b.mX, b.mY - r }, { b.mX, b.mY + r }, { 211, 255, 255, alpha }, 3);
			pen.DrawCircleFilledF(b, r * 0.4f, { 255, 255, 255, alpha }, 12);
		}
	}
}
