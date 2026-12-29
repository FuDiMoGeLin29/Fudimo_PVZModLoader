#pragma once

// ModAPI 6。复用起伏草坪的地形、方向键和地图滚轮缩放。
namespace BoardApiTest
{
	// 只释放 Mod 自己的对象。槽位被复用后，旧 ID 既不能查到也不能删除新对象。
	bool TestDataArray()
	{
		DataArray<int> pool;
		pool.DataArrayInitialize(1, "ExampleMod");
		auto first = pool.DataArrayAlloc();
		if (!first) return false;
		auto oldId = pool.DataArrayGetID(first);
		if (!pool.DataArrayFreeByID(oldId)) return false;

		auto next = pool.DataArrayAlloc();
		if (!next) return false;
		auto newId = pool.DataArrayGetID(next);
		return first == next && oldId != newId && !pool.DataArrayTryToGet(oldId) && !pool.DataArrayFreeByID(oldId) &&
			pool.DataArrayTryToGet(newId) == next && pool.DataArrayFreeByID(newId);
	}

	// 跟踪一发寒冰豌豆和它的拖尾。对象会陆续消失，跨帧只保留完整 ID。
	struct Sample
	{
		ProjectileID mPea = PROJECTILEID_NULL;
		CoinID mSun = COINID_NULL;
		LawnMowerID mMower = LAWNMOWERID_NULL;
		GridItemID mLadder = GRIDITEMID_NULL;
		AttachmentID mTrail = ATTACHMENTID_NULL;
		ParticleEmitterID mEmitter = PARTICLEEMITTERID_NULL;
		ParticleID mParticle = PARTICLEID_NULL;

		void Start(Board* b)
		{
			*this = {};
			const int row = 2;
			int x = b->GridToPixelX(1, row);
			int y = b->GridToPixelY(1, row);
			int order = Board::MakeRenderOrder(RENDER_LAYER_PROJECTILE, row, 0);
			if (b->mProjectiles.CanAlloc())
				mPea = b->ProjectileGetID(b->AddProjectile(x, y + 25, order, row, PROJECTILE_SNOWPEA));
			if (b->mCoins.CanAlloc())
				mSun = b->CoinGetID(b->AddCoin(x + 100, y, COIN_SUN, COIN_MOTION_COIN));

			LawnMower* mower = nullptr;
			while (b->IterateLawnMowers(mower))
				if (mower->mRow == row) { mMower = b->LawnMowerGetID(mower); break; }

			auto ladder = b->GetLadderAt(4, row);
			if (!ladder && b->mGridItems.CanAlloc()) ladder = b->AddALadder(4, row);
			mLadder = b->GridItemGetID(ladder);
		}

		// 刚生成子弹时不一定已有粒子。等原版发射第一颗后固定 ID，不追踪替代它的新粒子。
		void Observe(Board* b)
		{
			if (mParticle != PARTICLEID_NULL) return;
			auto pea = b->ProjectileTryToGet(mPea);
			if (!pea || pea->mDead) return;
			auto app = b->mApp;
			auto trail = app->AttachmentTryToGet(pea->mAttachmentID);
			if (!trail || trail->mDead) return;
			mTrail = app->AttachmentGetID(trail);
			for (int i = 0; i < trail->mNumEffects; ++i)
			{
				const auto& effect = trail->mEffectArray[i];
				if (effect.mEffectType != EFFECT_PARTICLE) continue;
				auto system = app->ParticleTryToGet((ParticleSystemID)effect.mEffectID);
				if (!system || system->mDead) continue;
				for (auto node = system->mEmitterList.mHead; node; node = node->mNext)
				{
					auto emitter = app->ParticleEmitterTryToGet(node->mValue);
					if (!emitter || emitter->mDead) continue;
					mEmitter = app->ParticleEmitterGetID(emitter);
					if (!emitter->mParticleList.mHead) continue;
					auto particle = app->TodParticleTryToGet(emitter->mParticleList.GetHead());
					if (!particle) continue;
					mParticle = app->TodParticleGetID(particle);
					return;
				}
			}
		}
	};

	// IBoardEvent 是全局事件，先用注册返回的 GameMode 限定作用范围。
	class Events : public IBoardEvent
	{
	public:
		int mMode = -1;
		int mFrom = -1;
		int mTo = -1;

		bool Turn(SeedBank* bank, int step)
		{
			SeedBankPage page;
			if (!gIModInformation->getSeedBankPage(bank, page) || page.mPageCount <= 1) return false;
			int next = (page.mPage + step + page.mPageCount) % page.mPageCount;
			return gIModInformation->setSeedBankPage(bank, next);
		}

		bool MouseWheel(Board* b, int x, int y, int delta) override
		{
			if (b->mApp->mGameMode != mMode || !delta) return false;
			auto bank = b->mSeedBank;
			// 草坪上的滚轮交给小游戏的 MapMouseWheel 处理。
			return bank && bank->mVisible && bank->ContainsPoint(x, y) && Turn(bank, delta > 0 ? -1 : 1);
		}

		void SeedBankPageChanged(Board* b, SeedBank* bank, int from, int to) override
		{
			if (b->mApp->mGameMode != mMode || bank != b->mSeedBank) return;
			mFrom = from;
			mTo = to; // 只记录已发生的翻页。这里不能再调用 setSeedBankPage。
		}
	};

	// 不要把 64 位偏移转换成指针。测试只提交边界附近的页面，结束后释放两块数据。
	const char* TestMemory64()
	{
		auto resource = gIModInformation->getIModResource();
		auto memory = resource ? resource->GetMemory64() : nullptr;
		if (!memory) return "64 位内存扩展未启用或不可用";

		constexpr uint64_t boundary = 1ULL << 32;
		constexpr uint64_t value = 0x123456789ABCDEF0ULL;
		uint64_t result = 0;
		auto id = memory->Allocate(boundary + 4096);
		if (!id) return "64 位共享区分配失败";
		bool ok = memory->Write(id, boundary - 4, &value, sizeof(value)) &&
			memory->Read(id, boundary - 4, &result, sizeof(result)) && result == value;
		if (!memory->Release(id) || !ok) return "跨 4 GB 读写或释放失败";

		auto image = memory->OpenResource("images\\fudimo_terraces.png");
		if (!image) return "跨 4 GB 读写正常，未找到测试背景";
		unsigned char header[4]{};
		ok = memory->Read(image, 0, header, sizeof(header)) && header[0] == 0x89 &&
			header[1] == 'P' && header[2] == 'N' && header[3] == 'G';
		if (!memory->Release(image) || !ok) return "跨 4 GB 读写正常，背景文件读取或释放失败";
		return "64 位内存扩展正常    跨 4 GB 读写和背景资源读取通过";
	}

	class Game : public MyHillsGame
	{
		Sample mSample;
		bool mPoolOK = false;
		const char* mMemoryResult = nullptr;
		int mMemoryTime = 0;
		bool mFinished = false;
		bool mShowPanel = true;
		int mMouseX = -1, mMouseY = -1;

		void Reset()
		{
			mSample = {};
			mPoolOK = TestDataArray();
			mMemoryTime = 0;
			mFinished = false;
			mShowPanel = true;
			mMouseX = mMouseY = -1;
			mEvents.mFrom = mEvents.mTo = -1;
		}

	public:
		Events mEvents;
		const char* GetLevelId() override { return "BoardApiTest"; }

		MiniGameDefinition GetMiniGameDefinition() override
		{
			static const int cards[] = {
				SEED_SUNFLOWER, SEED_PEASHOOTER, SEED_SNOWPEA, SEED_WALLNUT, SEED_CHERRYBOMB,
				SEED_POTATOMINE, SEED_REPEATER, SEED_SQUASH, SEED_CHOMPER, SEED_THREEPEATER,
				SEED_TALLNUT, SEED_SPIKEWEED, SEED_TORCHWOOD, SEED_CACTUS, SEED_STARFRUIT,
				SEED_SPLITPEA, SEED_PUMPKINSHELL, SEED_GARLIC, SEED_UMBRELLA, SEED_MARIGOLD,
				SEED_CABBAGEPULT, SEED_KERNELPULT, SEED_MELONPULT
			};
			MiniGameDefinition d;
			d.mName = "场地接口测试";
			d.mIconIndex = 4;
			d.mBackground = BACKGROUND_1_DAY;
			d.mStartingSun = 5000;
			d.mConveyorBelt = 0;
			d.mSeedTypes = cards;
			d.mSeedCount = _countof(cards);
			d.mFlags = MINIGAME_MANUAL_SPAWN | MINIGAME_NO_SUN;
			return d;
		}

		void GetLevelSettings(MiniGameSettings& s) override
		{
			s.mChooseSeeds = 0;
			s.mSeedSlots = GetMiniGameDefinition().mSeedCount;
		}

		void StartLevel(Board* b) override
		{
			Reset();
			mSample.Start(b);
		}

		void OnLoaded(Board*) override
		{
			// 读档时原版已恢复场地。不要重复添加对象，也不要沿用上局的 ID。
			Reset();
		}

		bool KeyDown(Board* b, int key) override
		{
			if (b->mPaused || b->mApp->mGameScene != SCENE_PLAYING || mFinished) return false;
			switch (key)
			{
			case VK_PRIOR: return mEvents.Turn(b->mSeedBank, -1);
			case VK_NEXT: return mEvents.Turn(b->mSeedBank, 1);
			case 'H': mShowPanel = !mShowPanel; return true;
			case 'M':
				mMemoryResult = TestMemory64();
				mMemoryTime = 350;
				mShowPanel = true;
				return true;
			case 'R':
				if (!b->ProjectileTryToGet(mSample.mPea)) mSample.Start(b);
				return true;
			case VK_RETURN:
				mFinished = true;
				return true;
			}
			return MyHillsGame::KeyDown(b, key);
		}

		MiniGameResult Update(Board* b) override
		{
			if (mFinished) return MINIGAME_WIN;
			if (mMemoryTime > 0) --mMemoryTime;
			mSample.Observe(b);
			return MyHillsGame::Update(b);
		}

		void MouseMove(Board*, int x, int y) override
		{
			mMouseX = x;
			mMouseY = y;
		}

	private:
		// 鼠标在屏幕上。先找世界坐标和格子，再用格子两端的高度画出斜坡。
		void DrawCursor(IMiniGameMap* map, Fudimo::GraphicsEx& pen, char (&text)[160])
		{
			int wx, wy, bx, by;
			MiniGameCell cell;
			if (!map->ScreenToWorld(mMouseX, mMouseY, wx, wy) ||
				!map->ScreenToBoard(mMouseX, mMouseY, bx, by) || !map->WorldToCell(wx, wy, cell))
			{
				strcpy_s(text, "将鼠标移到草坪上查看坐标");
				return;
			}
			sprintf_s(text, "第%d行 第%d列    世界 (%d, %d)    场地 (%d, %d)    缩放 %.0f%%",
				cell.mRow + 1, cell.mCol + 1, wx, wy, bx, by, map->GetZoom() * 100);
			auto point = [map](int x, int y) {
				int sx, sy;
				map->WorldToScreen(x, y, sx, sy);
				return Sexy::FPoint(sx, sy);
			};
			int left = cell.mX, right = left + cell.mWidth;
			Sexy::FPoint outline[] = { point(left, cell.mY), point(right, cell.mRightY),
				point(right, cell.mRightY + cell.mHeight), point(left, cell.mY + cell.mHeight) };
			pen.DrawPolygonFilledF(outline, 4, Sexy::Color(255, 225, 92, 46));
			pen.DrawPolygonF(outline, 4, Sexy::Color(255, 244, 160), 2);
			// Board 坐标投回屏幕。缩放时会有整数像素取整。
			int x, y;
			map->BoardToScreen(bx, by, x, y);
			pen.DrawCircleF(Sexy::FPoint(x, y), 7, Sexy::Color(255, 244, 160), 2);
		}

		void DrawBank(SeedBank* bank, char (&text)[160])
		{
			SeedBankPage page;
			if (!gIModInformation->getSeedBankPage(bank, page))
			{
				strcpy_s(text, "没有可用卡槽");
				return;
			}
			// 无论翻到哪一页，始终查最后一个逻辑槽。确认 [] 和接口拿到同一个对象。
			int last = page.mTotalSlots - 1;
			auto card = gIModInformation->getSeedPacket(bank, last);
			const char* status = !card || card != &bank->mSeedPackets[last] ? "读取异常" :
				page.Contains(last) ? "在本页" : "跨页可读";
			char event[48] = {};
			if (mEvents.mFrom >= 0)
				sprintf_s(event, "    翻页 %d 到 %d", mEvents.mFrom + 1, mEvents.mTo + 1);
			sprintf_s(text, "第%d/%d页    卡槽 %d-%d/%d    末槽%s%s    对象池%s",
				page.mPage + 1, page.mPageCount, page.mFirstSlot + 1, page.mFirstSlot + page.mSlotCount,
				page.mTotalSlots, status, event, mPoolOK ? "正常" : "复用异常");
		}

		// 绿灯表示仍能按 ID 找到对象，金色表示曾记录、现已释放，灰色表示尚未取样。
		void DrawObjects(Board* b, Fudimo::GraphicsEx& pen, int x, int y)
		{
			auto light = [&](const char* name, unsigned id, const void* object) {
				auto color = !id ? Sexy::Color(163, 170, 166) : object ?
					Sexy::Color(135, 238, 130) : Sexy::Color(255, 199, 84);
				pen.DrawCircleFilledF(Sexy::FPoint(x, y - 5), 5, color, 12);
				TodDrawStringFix(&pen, std_string_PVZ(name), x + 10, y, Sexy::FONT_BRIANNETOD12, color, DS_ALIGN_LEFT);
				x += 92;
			};
			auto app = b->mApp;
			const auto& s = mSample;
			light("冰豌豆", s.mPea, b->ProjectileTryToGet(s.mPea));
			light("阳光", s.mSun, b->CoinTryToGet(s.mSun));
			light("推车", s.mMower, b->LawnMowerTryToGet(s.mMower));
			light("梯子", s.mLadder, b->GridItemTryToGet(s.mLadder));
			light("附件", s.mTrail, app->AttachmentTryToGet(s.mTrail));
			light("发射器", s.mEmitter, app->ParticleEmitterTryToGet(s.mEmitter));
			light("粒子", s.mParticle, app->TodParticleTryToGet(s.mParticle));
		}

	public:
		void Draw(Board* b, Sexy::Graphics* g) override
		{
			auto map = gIModInformation->getBoardMap(b);
			if (!map || !mShowPanel || !Sexy::FONT_BRIANNETOD12) return;
			const Fudimo::RectEx view(map->GetViewRect());
			int cx = view.getCenter().mX;
			int y = view.getBottomCenter().mY - 114;
			// 复制绘图状态。格子裁剪到地图视口，面板使用原来的屏幕裁剪。
			Fudimo::GraphicsEx pen(*g);
			char text[160];
			pen.PushState();
			pen.ClipRect(view.mX, view.mY, view.mWidth, view.mHeight);
			DrawCursor(map, pen, text);
			pen.PopState();

			auto line = [&](const char* label, int dy, Sexy::Color color) {
				TodDrawStringFix(&pen, std_string_PVZ(label), cx, y + dy, Sexy::FONT_BRIANNETOD12, color, DS_ALIGN_CENTER);
			};
			pen.SetColor(Sexy::Color(19, 43, 33, 232));
			pen.FillRect(cx - 350, y, 700, 102);
			const Sexy::Color gold(255, 228, 136);
			pen.DrawLineF(Sexy::FPoint(cx - 350, y), Sexy::FPoint(cx + 350, y), gold, 2);
			line(text, 43, Sexy::Color(237, 246, 215));
			DrawBank(b->mSeedBank, text);
			line(text, 21, gold);
			DrawObjects(b, pen, cx - 314, y + 66);
			line(mMemoryTime ? mMemoryResult : "卡槽滚轮翻页   草坪滚轮缩放   方向键移动   M 内存   R 重测   H 隐藏   回车完成", 91, gold);
		}
	};

	bool Register(IObjectRegistry* registry)
	{
		if (!registry->getIModInformation()->hasBoardExtensions()) return true;
		static Game game;
		game.mEvents.mMode = registry->RegisterNewMiniGame(&game);
		return game.mEvents.mMode >= 0 && registry->RegisterBoardEvent(&game.mEvents);
	}
}
