// Included once by AlmanacDemo.cpp. This world is never added to WidgetManager.
// Native objects reach their board and effect holders through both LawnApp and
// globals. Enter this scope for construction, updates, draws AND destruction.
namespace AlmanacDemo
{
	struct Damage
	{
		int x, y, value, age;
	};

	class World final : public IAlmanacDemoFrame
	{
		LawnApp* app;
		Board* board = nullptr;
		EffectSystem fx;
		DemoAudio audio;
		PlayerInfo player;
		GameMode mode = GAMEMODE_ADVENTURE;
		ExtraClassManager storage[7];
		std::vector<unsigned char> defeated;
		std::vector<unsigned> ids;
		std::vector<StandaloneAttachment> attachments;
		int poolTime = 0;
		unsigned random[625];
		size_t next = 0;
		struct Sample { ZombieID id; int health; };
		std::vector<Sample> samples;

		// PVZ 1051 has a single MTRand (624 words and an index).
		static unsigned* Generator() { return reinterpret_cast<unsigned*>(0x75A910); }
		static EffectSystem*& NativeEffects() { return *reinterpret_cast<EffectSystem**>(0x6A9EB8); }

		void Exchange()
		{
			gModManager->getPlantExtraClass().SwapStorage(storage[0]);
			gModManager->getZombieExtraClass().SwapStorage(storage[1]);
			gModManager->getProjectileExtraClass().SwapStorage(storage[2]);
			gModManager->getCoinExtraClass().SwapStorage(storage[3]);
			gModManager->getReanimationExtraClass().SwapStorage(storage[4]);
			gModManager->getGridItemExtraClass().SwapStorage(storage[5]);
			gModManager->getLawnMowerExtraClass().SwapStorage(storage[6]);
			MiniGameManager::SwapAlmanacMap();
			ExtendedState::SwapAlmanacStorage();
			NewZombieManager::SwapDefeated(defeated);
			if (app->mPoolEffect) std::swap(poolTime, app->mPoolEffect->mPoolCounter);
			std::swap_ranges(std::begin(random), std::end(random), Generator());
		}

		struct Scope
		{
			World& w;
			LawnApp* a = w.app;
			Board* previous = a->mBoard;
			EffectSystem* effects = a->mEffectSystem;
			TodFoley* sound = a->mSoundSystem;
			bool cutsceneMute = a->mMuteSoundsForCutscene;
			EffectSystem* native = NativeEffects();
			PlayerInfo* profile = a->mPlayerInfo;
			GameMode mode = a->mGameMode;
			GameScenes scene = a->mGameScene;
			BoardResult result = a->mBoardResult;
			bool yeti = a->mSawYeti;
			GameSelector* selector = a->mGameSelector;
			SeedChooserScreen* chooser = a->mSeedChooserScreen;
			int seed = a->mAppRandSeed;

			explicit Scope(World& world) : w(world)
			{
				w.Exchange();
				gBoard = a->mBoard = w.board;
				gAttachments = &w.attachments;
				a->mEffectSystem = NativeEffects() = &w.fx;
				a->mSoundSystem = w.audio.System();
				a->mMuteSoundsForCutscene = false;
				a->mGameMode = w.mode;
				a->mGameScene = SCENE_PLAYING;
				a->mPlayerInfo = &w.player;
				a->mGameSelector = nullptr;
				a->mSeedChooserScreen = nullptr;
			}

			~Scope()
			{
				w.Exchange();
				gBoard = nullptr;
				gAttachments = nullptr;
				a->mBoard = previous;
				a->mEffectSystem = effects;
				a->mSoundSystem = sound;
				a->mMuteSoundsForCutscene = cutsceneMute;
				NativeEffects() = native;
				a->mPlayerInfo = profile;
				a->mGameMode = mode;
				a->mGameScene = scene;
				a->mBoardResult = result;
				a->mSawYeti = yeti;
				a->mGameSelector = selector;
				a->mSeedChooserScreen = chooser;
				a->mAppRandSeed = seed;
			}
		};

		void PrepareLawn()
		{
			const auto terrain = ModResourceManager::GetTerrain(s.background);
			static const int level[] = { 6, 16, 26, 36, 46, 46 };
			bool pool = terrain == BACKGROUND_3_POOL || terrain == BACKGROUND_4_FOG;
			// Several native checks (notably the bungee cord) read the player's
			// level instead of Board::mLevel. A moonlit roof alone is not a boss fight.
			const auto& subject = s.actors.front();
			bool bowling = subject.kind == ActorKind::Plant && (subject.type == SEED_EXPLODE_O_NUT || subject.type == SEED_GIANT_WALLNUT);
			player.mLevel = board->mLevel = bowling ? 5 : level[terrain];
			board->mBackground = s.background;
			board->mBoardFadeOutCounter = -1;
			board->mNumWaves = 10;
			board->mCurrentWave = 1;
			board->mPaused = false;
			board->mSeedBank->mNumPackets = 0;
			memset(board->mZombiesInWave, 0xff, sizeof(board->mZombiesInWave));
			for (int y = 0; y < MAX_GRID_SIZE_Y; ++y)
			{
				bool water = pool && (y == 2 || y == 3);
				bool dirt = y == 5 && !pool;
				board->mPlantRow[y] = dirt ? PLANTROW_DIRT : water ? PLANTROW_POOL : PLANTROW_NORMAL;
				board->mWaveRowGotLawnMowered[y] = -100;
				board->mIceTimer[y] = 0;
				board->mIceMinX[y] = 800;
				for (int x = 0; x < MAX_GRID_SIZE_X; ++x)
				{
					board->mGridSquareType[x][y] = dirt ? GRIDSQUARE_DIRT : water ? GRIDSQUARE_POOL : GRIDSQUARE_GRASS;
					board->mGridCelLook[x][y] = (x * 17 + y * 13) % 20;
				}
			}
			MiniGameManager::BindAlmanacMap(board, s.layout);
			board->LoadBackgroundImages();
			auto bg = ModResourceManager::GetBackground(s.background);
			if (bg && bg->GetVTableVersion() >= 7) bg->Initialize(board);

			// Version 1 scenes could only add the buster. An explicit grave controls its own timing.
			std::set<std::pair<int, int>> graves;
			for (const auto& a : s.actors)
				if (a.kind == ActorKind::GridItem && a.type == GRIDITEM_GRAVESTONE)
					graves.emplace(s.Column(s.X() + a.xOffset), s.row + a.rowOffset);
			for (const auto& a : s.actors)
			{
				if (a.kind != ActorKind::Plant || a.type != SEED_GRAVEBUSTER) continue;
				int col = s.Column(s.X() + a.xOffset), row = s.row + a.rowOffset;
				if (graves.emplace(col, row).second && !board->GetGraveStoneAt(col, row) &&
					!CreateGridItem(board, GRIDITEM_GRAVESTONE, col, row)) failed = true;
			}
		}

		void PrepareSwimmer(Zombie* z)
		{
			// The native snorkel and dolphin transitions only fire at x=701..720.
			// Actors placed directly in a pool must start in the corresponding
			// swimming phase, without changing the configured X or the actor type.
			if (z->mInPool || z->mX > 700 || !board->IsPoolSquare(s.Column(z->mX), z->mRow)) return;
			switch (z->mZombieType)
			{
			case ZOMBIE_DUCKY_TUBE:
				// The almanac-only type is excluded by ZombieTypeCanGoInPool.
				z->mInPool = true;
				z->mAltitude = -40.0f * z->mScaleZombie;
				z->StartWalkAnim(0);
				break;
			case ZOMBIE_SNORKEL:
				z->mInPool = true;
				z->mAltitude = 10.0f;
				z->mVelX = 0.2f;
				z->mZombiePhase = PHASE_SNORKEL_WALKING_IN_POOL;
				z->PlayZombieReanim("anim_swim", REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
				break;
			case ZOMBIE_DOLPHIN_RIDER:
				z->mInPool = true;
				z->mZombiePhase = PHASE_DOLPHIN_RIDING;
				z->mZombieAttackRect = Sexy::Rect(-29, 0, 70, 115);
				z->PlayZombieReanim("anim_ride", REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
				break;
			}
		}

		void Position(Zombie* z, int x, int row)
		{
			if (z->mZombieType == ZOMBIE_BOSS) return; // The native boss spans the whole roof.
			if (z->mRow != row) z->SetRow(row);
			if (z->mZombieType == ZOMBIE_BUNGEE) z->mTargetCol = s.Column(x);
			z->mPosX = (float)x;
			z->mX = x;
			z->mPosY = z->GetPosYBasedOnRow(row);
			z->mY = (int)z->mPosY;
			PrepareSwimmer(z);
			if (z->mZombieType == ZOMBIE_BOBSLED)
			{
				SetIce(row, (std::max)(s.Left(), x - 255), s.duration);
				for (int i = 0; i < 3; ++i)
				{
					auto rider = board->ZombieTryToGet(z->mFollowerZombieID[i]);
					if (!rider) continue;
					rider->mX = x + (i + 1) * 50;
					rider->mPosX = (float)rider->mX;
					rider->mPosY = rider->GetPosYBasedOnRow(row);
					rider->mY = (int)rider->mPosY;
				}
			}
		}

		void SetIce(int row, int x, int duration)
		{
			auto map = MiniGameManager::GetBoardMap(board);
			if (map) { map->IceTimer(row) = duration; map->IceMinX(row) = x; }
			else { board->mIceTimer[row] = duration; board->mIceMinX[row] = x; }
		}

		template<class T>
		bool Created(int index, T* object, DataArray<T>& pool)
		{
			if (!object) return false;
			ids[index] = pool.DataArrayGetID(object);
			s.actors[index].Initialize(object, GetExtraClass(), s.index);
			return true;
		}

		bool SpawnObject(int index, int row, int x)
		{
			const auto& a = s.actors[index];
			int col = s.Column(x);
			long long height = (long long)board->GridToPixelY(col, row) + a.yOffset;
			if (height < INT_MIN || height > INT_MAX) return false;
			int y = (int)height, order = Board::MakeRenderOrder(RENDER_LAYER_PARTICLE, row, 0);
			switch (a.kind)
			{
			case ActorKind::GridItem:
				return Created(index, CreateGridItem(board, (GridItemType)a.type, col, row), board->mGridItems);
			case ActorKind::Projectile:
				return Created(index, CreateProjectile(board, (ProjectileType)a.type, row, x, y), board->mProjectiles);
			case ActorKind::Coin:
			{
				if (!board->mCoins.CanAlloc()) return false;
				auto coin = board->AddCoin(x, y, (CoinType)a.type, a.motion);
				if (coin && a.type == COIN_USABLE_SEED_PACKET) coin->mUsableSeedType = a.packet;
				return Created(index, coin, board->mCoins);
			}
			case ActorKind::LawnMower:
			{
				auto mower = CreateMower(board, (LawnMowerType)a.type, row);
				if (!Created(index, mower, board->mLawnMowers)) return false;
				if (a.start && !mower->mDead && mower->mMowerState == MOWER_READY) mower->StartMower();
				return true;
			}
			case ActorKind::GameObject:
			{
				auto obj = board->AddGameObject((GameObjectType)a.type, x, y, row);
				if (!obj) return false;
				ids[index] = board->GameObjectGetID(obj);
				a.Initialize(obj, GetExtraClass(), s.index);
				return true;
			}
			case ActorKind::Reanimation:
			{
				auto anim = ObjectAnimation::Create(app, (ReanimationType)a.type, (float)x, (float)y, order);
				return Created(index, anim, fx.mReanimationHolder->mReanimations);
			}
			case ActorKind::ParticleSystem:
			{
				auto& pool = fx.mParticleHolder->mParticleSystems;
				if (!pool.CanAlloc()) return false;
				return Created(index, app->AddTodParticle((float)x, (float)y, order, (ParticleEffect)a.type), pool);
			}
			case ActorKind::Trail:
			{
				auto& pool = fx.mTrailHolder->mTrails;
				if (!pool.CanAlloc()) return false;
				auto trail = app->AddTrail(order, (TrailType)a.type);
				if (trail) trail->AddPoint((float)x, (float)y);
				return Created(index, trail, pool);
			}
			case ActorKind::Attachment:
			{
				AttachmentID id = ATTACHMENTID_NULL;
				std::get<IAlmanacDemo::AttachmentSetup>(a.setup)(id, this, a.data);
				auto group = fx.mAttachmentHolder->mAttachments.DataArrayTryToGet(id);
				if (!group || group->mDead) return false;
				for (const auto& entry : attachments) if (entry.id == (unsigned)id) return false;
				group->SetPosition(Sexy::SexyVector2((float)x, (float)y));
				ids[index] = id;
				attachments.push_back({ (unsigned)id, order, (float)x, (float)y });
				return true;
			}
			case ActorKind::IceTrail:
				SetIce(row, x, a.type);
				return true;
			case ActorKind::Action:
				std::get<IAlmanacDemo::FrameUpdate>(a.setup)(this, a.data);
				return true;
			default:
				return false;
			}
		}

		bool Spawn(int index)
		{
			const auto& a = s.actors[index];
			int row = s.row + a.rowOffset, x = s.X() + a.xOffset;
			if (a.kind == ActorKind::Zombie)
			{
				auto& pool = board->mZombies;
				unsigned int count = a.type == ZOMBIE_BOBSLED ? 4 : a.bungee ? 2 : 1;
				if (!pool.Reserve(pool.mSize + count + 1)) return false;
				auto z = board->AddZombieInRow((ZombieType)a.type, row, 0);
				if (!z) return false;
				ids[index] = board->ZombieGetID(z);
				Position(z, x, row);
				z->mDroppedLoot = true;
				if (a.bungee)
				{
					auto carrier = board->AddZombieInRow(ZOMBIE_BUNGEE, row, 0);
					if (!carrier) return false;
					carrier->BungeeDropZombie(z, s.Column(x), row);
					carrier->mDroppedLoot = true;
					carrier->mAltitude = 1440.0f;
					carrier->mX = x + 15;
					carrier->mPosX = (float)carrier->mX;
					z->mPosX = (float)x;
					z->mX = x;
				}
				if (a.hypnotized) z->StartMindControlled();
				a.Initialize(z, GetExtraClass(), s.index);
			}
			else if (a.kind == ActorKind::Plant)
			{
				auto mimic = a.imitater;
				if (a.type == SEED_IMITATER && mimic == SEED_NONE) mimic = SEED_PEASHOOTER;
				if (!board->mPlants.CanAlloc()) return false;
				auto p = board->NewPlant(s.Column(x), row, (SeedType)a.type, mimic);
				if (!p) return false;
				ids[index] = board->PlantGetID(p);
				p->mX = x;
				// Only a visible card drop is a planting action. Preset actors are already on the lawn.
				if (index == 0 && s.card >= 0)
					board->DoPlantingEffects(s.column, row, p);
				a.Initialize(p, GetExtraClass(), s.index);
			}
			else return SpawnObject(index, row, x);
			return true;
		}

		static int Health(Zombie* z)
		{
			long long hp = (long long)(std::max)(0, z->mBodyHealth) + (std::max)(0, z->mHelmHealth)
				+ (std::max)(0, z->mShieldHealth);
			return (int)(std::min)(hp, (long long)INT_MAX);
		}

		void DamageNumbers()
		{
			std::erase_if(damage, [](Damage& d) { return ++d.age > 75; });
			for (auto sample : samples)
			{
				auto z = board->ZombieTryToGet(sample.id);
				if (!z) continue;
				int hit = sample.health - Health(z);
				if (hit > 0) damage.push_back({ z->mX + 62, z->mY - 5, hit, 0 });
			}
		}

		void Arrivals()
		{
			// The conveyor animates a pickup without clicking the real seed bank.
			if (frame == s.pickup)
			{
				int sound = Sexy::GetSoundById(Sexy::SOUND_SEEDLIFT_ID);
				if (sound >= 0 && app->mSoundManager) app->PlaySample(sound);
			}
			while (next < s.order.size() && s.actors[s.order[next]].delay == frame)
			{
				if (!Spawn(s.order[next++])) { failed = true; return; }
			}
			if (s.background == BACKGROUND_6_BOSS)
				player.mLevel = board->mLevel = board->GetBossZombie() ? 50 : 46;
			if (s.update) s.update(this, s.data);
			for (const auto& [update, data] : s.updates) update(this, data);
		}

	public:
		const Scene& s;
		std::vector<Damage> damage;
		std::string hint, detail, label;
		Sexy::Image* icon = nullptr;
		int value = 0, maximum = 0, frame = 0, range = 0;
		bool failed = false;

		World(LawnApp* application, const Scene& scene)
			: app(application), audio(NativeAudio::FoleyCount()), ids(scene.actors.size()), s(scene)
		{
			player.mId = 0xffffffffu;
			player.mFinishedAdventure = 1;
			player.mLevel = 6;
			memcpy(random, Generator(), sizeof(random));
			Scope scope(*this);
			fx.EffectSystemInitialize();
			// Native Board() clears its effect system. Never initialize a real level,
			// register a widget, or call DisposeBoard(), which persists gameplay data.
			void* memory = ::operator new(sizeof(Board));
			memset(memory, 0, sizeof(Board));
			gBoard = board = ::new(memory) Board(app);
			ExtendedState::Begin(board);
			PrepareLawn();
			if (!failed) Arrivals();
		}

		~World()
		{
			{
				Scope scope(*this);
				MiniGameManager::ClearAlmanacMap();
				fx.EffectSystemFreeAll();
				NewZombieManager::FreeExtraZombieAllowed(board);
				delete board;
				fx.EffectSystemDispose();
			}
			ExtendedState::ClearAlmanacStorage();
		}

		void SetPaused(bool pause) { audio.SetPaused(pause); }

		void Tick()
		{
			if (failed) return;
			Scope scope(*this);
			fx.Update();
			std::erase_if(attachments, [&](const StandaloneAttachment& a) {
				auto group = fx.mAttachmentHolder->mAttachments.DataArrayTryToGet(a.id);
				if (!group || group->mDead) return true;
				auto id = (AttachmentID)a.id;
				AttachmentUpdateAndMove(id, a.x, a.y);
				return !id || group->mDead;
			});
			++board->mEffectCounter;
			if (board->StageHasPool() && !board->mIceTrapCounter && app->mPoolEffect)
				++app->mPoolEffect->mPoolCounter;
			board->UpdateGridItems();
			board->UpdateFwoosh();
			samples.clear();
			Zombie* z = nullptr;
			while (board->mZombies.IterateNext(z))
			{
				if (!z->mDead) samples.push_back({ board->ZombieGetID(z), Health(z) });
			}
			board->UpdateGameObjects();
			MiniGameManager::UpdateAlmanacMap(board);
			DamageNumbers();
			++board->mMainCounter;
			board->UpdateIce();
			if (board->mIceTrapCounter > 0) --board->mIceTrapCounter;
			if (board->mFogBlownCountDown > 0)
			{
				--board->mFogBlownCountDown;
				board->mFogOffset = (std::min)(1.0f, board->mFogBlownCountDown / 2000.0f) * 665.0f;
			}
			if (board->StageHasFog()) board->UpdateFog();
			board->ProcessDeleteQueue();
			fx.ProcessDeleteQueue();
			if (++frame < s.duration) Arrivals();
		}

		void DrawConveyor(Sexy::Graphics* g)
		{
			auto bg = Sexy::GetImageById(Sexy::IMAGE_CONVEYORBELT_BACKDROP_ID);
			auto belt = Sexy::GetImageById(Sexy::IMAGE_CONVEYORBELT_ID);
			if (!bg || !belt) return;
			g->PushState();
			g->DrawImage(bg, 83, 0);
			g->DrawImageCel(belt, 90, 63, frame / 4 % 6);
			auto& a = s.actors.front();
			if (frame >= s.card && frame < a.delay)
			{
				int cardX = (std::max)(90, 590 - (frame - s.card) / 4);
				g->PushState();
				g->ClipRect(90, 0, 501, 82);
				GameCalls::DrawSeedPacket(g, (float)cardX, 6, (SeedType)a.type, a.imitater, 0.0f,
					frame < s.pickup ? 255 : 91, false, false);
				g->PopState();
				if (frame >= s.pickup && app->mReanimatorCache)
				{
					float t = (float)(frame - s.pickup) / (a.delay - s.pickup);
					t = t * t * (3 - 2 * t);
					int x = s.X(), y = board->GridToPixelY(s.column, s.row);
					ToScreen(x, y);
					float from = (float)(std::max)(90, 590 - (s.pickup - s.card) / 4) - 15;
					float px = from + (x - from) * t, py = y * t;
					app->mReanimatorCache->DrawCachedPlant(g, px, py, (SeedType)a.type, VARIATION_NORMAL);
					// A small animated pointer illustrates placement without moving the real cursor.
					for (int i = 0; i < 19; ++i)
					{
						int width = i < 14 ? i + 1 : 5;
						int offset = i < 14 ? 0 : 5 + (i - 14) / 2;
						g->SetColor(Sexy::Color(27, 24, 20));
						g->FillRect((int)px + 40 + offset, (int)py + 40 + i, width, 1);
						if (width > 3 && i != 13 && i != 18)
						{
							g->SetColor(Sexy::Color(255, 255, 248));
							g->FillRect((int)px + 41 + offset, (int)py + 40 + i, width - 2, 1);
						}
					}
				}
			}
			g->PopState();
		}

		void Render(Sexy::Graphics* g)
		{
			Scope scope(*this);
			g->PushState();
			if (player.mLevel == 50 && !board->GetBossZombie()) player.mLevel = board->mLevel = 46;
			board->DrawGameObjects(g);
			g->PopState();
			if (s.card >= 0) DrawConveyor(g);
			auto draw = [&](IAlmanacDemo::FrameDraw fn, int data) {
				g->PushState();
				fn(this, g, data);
				g->PopState();
			};
			if (s.draw) draw(s.draw, s.drawData);
			for (const auto& [fn, data] : s.draws) draw(fn, data);
		}

		void Anchor(int& x, int& y)
		{
			auto plant = GetPlant(0);
			auto zombie = GetZombie(0);
			x = s.X() + 40;
			y = 80 + 100 * s.row;
			if (plant) { x = plant->mX + 40; y = plant->mY; }
			if (zombie) { x = zombie->mX + 64; y = zombie->mY; }
			ToScreen(x, y);
		}

		void ToScreen(int& x, int& y)
		{
			if (!s.layout.Enabled()) return;
			float fx = (float)x, fy = (float)y;
			s.layout.BoardToScreen(fx, fy);
			x = (int)fx;
			y = (int)fy;
		}

		int GetState() override { return s.index; }
		const char* GetStateName() override { return s.name.c_str(); }
		int GetActorCount() override { return (int)s.actors.size(); }
		int GetDuration() override { return s.duration; }
		int FindActor(const char* name) override { return s.FindActor(name); }
		bool GetActorInfo(int index, AlmanacDemoActorInfo& info) override { return s.GetActorInfo(index, info); }

		bool SetAttachmentPosition(int index, float x, float y) override
		{
			if (!std::isfinite(x) || !std::isfinite(y)) return false;
			auto group = GetAttachment(index);
			if (!group) return false;
			for (auto& entry : attachments)
			{
				if (entry.id != ids[index]) continue;
				entry.x = x;
				entry.y = y;
				group->SetPosition(Sexy::SexyVector2(x, y));
				return true;
			}
			return false;
		}

		int GetFrame() override { return frame; }
		Board* GetBoard() override { return board; }
		IExtraClass* GetExtraClass() override { return gModManager->getIExtraClass(); }

		unsigned ID(int i, ActorKind kind) const
		{
			return (unsigned)i < ids.size() && s.actors[i].kind == kind ? ids[i] : 0;
		}

		template<class T>
		T* Find(int i, ActorKind kind, DataArray<T>& pool) const
		{
			// DataArray IDs contain a generation. A reused slot must not change the actor's identity.
			unsigned id = ID(i, kind);
			auto object = id ? pool.DataArrayTryToGet(id) : nullptr;
			return object && !object->mDead ? object : nullptr;
		}

		Plant* GetPlant(int i) override { return Find(i, ActorKind::Plant, board->mPlants); }
		Zombie* GetZombie(int i) override { return Find(i, ActorKind::Zombie, board->mZombies); }
		GridItem* GetGridItem(int i) override { return Find(i, ActorKind::GridItem, board->mGridItems); }
		Projectile* GetProjectile(int i) override { return Find(i, ActorKind::Projectile, board->mProjectiles); }
		Coin* GetCoin(int i) override { return Find(i, ActorKind::Coin, board->mCoins); }
		LawnMower* GetLawnMower(int i) override { return Find(i, ActorKind::LawnMower, board->mLawnMowers); }
		ModGameObject* GetGameObject(int i) override { return board->GameObjectTryToGet(ID(i, ActorKind::GameObject)); }
		Reanimation* GetReanimation(int i) override { return Find(i, ActorKind::Reanimation, fx.mReanimationHolder->mReanimations); }
		TodParticleSystem* GetParticleSystem(int i) override { return Find(i, ActorKind::ParticleSystem, fx.mParticleHolder->mParticleSystems); }
		Trail* GetTrail(int i) override { return Find(i, ActorKind::Trail, fx.mTrailHolder->mTrails); }
		Attachment* GetAttachment(int i) override { return Find(i, ActorKind::Attachment, fx.mAttachmentHolder->mAttachments); }

		void SetRange(int radius) override { range = std::clamp(radius, 0, 800); }

		void SetHint(const char* text, const char* line, Sexy::Image* image) override
		{
			icon = image;
			hint = text ? text : "";
			detail = line ? line : "";
		}

		void SetMeter(int current, int max, const char* text) override
		{
			maximum = (std::max)(0, max);
			value = std::clamp(current, 0, maximum);
			label = text ? text : "";
		}
	};
}
