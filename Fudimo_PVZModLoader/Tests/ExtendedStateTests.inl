// Exercised by the same x86 test host as the existing board and profile saves.
namespace StateTests
{
	using Target = ExtraClassTarget;
	using Scope = ExtraClassScope;
	using Key = ExtraClassKey;
	using Phase = ExtendedState::Phase;

	template<class T> struct Save : IObjectSave<T>
	{
		int written = 0, freed = 0, read = 0, payload = 917;
		bool invalid = false;
		std::function<void(T*, IExtraClass*)> check;
		void SavingData(uint8_t*& data, int& n, T* object, IExtraClass* extra) override
		{
			CHECK(object && extra && ModResourceFiles::gOwner);
			++written;
			data = (uint8_t*)&payload;
			n = invalid ? -1 : sizeof(payload);
		}
		void SavingDataFree(uint8_t* data) override
		{
			CHECK(data == (uint8_t*)&payload);
			++freed;
		}
		void ReadingData(uint8_t* data, int n, T* object, IExtraClass* extra) override
		{
			CHECK(data && n == sizeof(payload) && ModResourceFiles::gOwner);
			memcpy(&payload, data, n);
			++read;
			if (check) check(object, extra);
		}
	};
	struct Object : INewGameObject
	{
		int loaded = 0, disposed = 0;
		void Dispose(ModGameObject* obj) override
		{
			auto x = gModManager->getIExtraClass();
			CHECK(obj->mDead && !obj->mBoard->GameObjectTryToGet(obj->mID));
			auto bytes = (int*)x->getGameObjectExtraClassPointer(obj);
			CHECK(bytes && bytes == x->getGameObjectExtraClassPointer(obj->mID) && *bytes == 310);
			++disposed;
		}
		const char* GetTypeId() override { return "Test"; }
		void OnLoaded(ModGameObject* obj) override
		{
			auto x = gModManager->getIExtraClass();
			CHECK(*(int*)x->getGameObjectExtraClassPointer(obj) == 310);
			++loaded;
		}
	};
	static void Add(ModInformation& m, const Key& key, size_t n = 4)
	{
		CHECK(ExtendedState::Register(&m, key, n, nullptr, 0, nullptr));
	}
	static void Reset()
	{
		ExtendedState::Begin(nullptr);
		ExtendedState::AttachApp(nullptr);
		BoardSave::Clear();
		BoardSave::gSaves.clear();
		BoardSave::gOrder.clear();
		PlayerSave::gHandlers.clear();
		PlayerSave::gLoaded.clear();
		PlayerSave::gConflicts.clear();
		ExtendedState::gBindings.clear();
		ModTypeManager::gRegisteredTypes.clear();
		ModTypeManager::gSoundIds.clear();
		ModTypeManager::Init();
		HasWarning::Reset();
		acceptCleanup = false;
		cleanupPrompts = 0;
		bytes.clear();
	}
	static void BoardObjects(ModInformation& a, ModInformation& b)
	{
		auto board = (Board*)calloc(1, sizeof(Board));
		auto app = board->mApp = (LawnApp*)calloc(1, sizeof(LawnApp));
		auto e = app->mEffectSystem = (EffectSystem*)calloc(1, sizeof(EffectSystem));
		app->mBoard = board;
		auto trails = e->mTrailHolder = (TrailHolder*)calloc(1, sizeof(TrailHolder));
		auto ph = e->mParticleHolder = (TodParticleHolder*)calloc(1, sizeof(TodParticleHolder));
		auto attachments = e->mAttachmentHolder = (AttachmentHolder*)calloc(1, sizeof(AttachmentHolder));
		auto& system = MakeItem(ph->mParticleSystems);
		auto& emitter = MakeItem(ph->mEmitters);
		auto& particle = MakeItem(ph->mParticles);
		emitter.mParticleSystem = &system;
		particle.mParticleEmitter = &emitter;
		auto& trail = MakeItem(trails->mTrails);
		auto& attachment = MakeItem(attachments->mAttachments);
		attachment.mNumEffects = 2;
		auto& plant = MakeItem(board->mPlants);
		plant.mMagnetItems[1].mItemType = (MagnetItemType)1;
		auto& z = MakeItem(board->mZombies);
		z.mHelmType = HELMTYPE_TRAFFIC_CONE;
		z.mShieldType = (ShieldType)1;
		auto& projectile = MakeItem(board->mProjectiles);
		auto& coin = MakeItem(board->mCoins);
		auto& pot = MakeItem(board->mGridItems);
		pot.mGridItemType = GRIDITEM_SCARY_POT;
		auto bank = board->mSeedBank = (SeedBank*)calloc(1, sizeof(SeedBank));
		bool oldReady = SeedBankPages::gHooksReady;
		SeedBankPages::gHooksReady = true;
		bank->mNumPackets = SEEDBANK_MAX + 5;
		CHECK(SeedBankPages::Prepare(board, bank->mNumPackets));
		auto packet = SeedBankPages::Packet(bank, SEEDBANK_MAX + 4);
		CHECK(packet);

		Object object;
		auto kind = NewGameObjectManager::Register(&object, &a, nullptr, 1);
		CHECK(kind >= NewGameObjectManager::FIRST);
		ModTypeManager::gRegisteredTypes[{ ModType::Background, "ExampleMod:Moon" }] = 601;
		ModTypeManager::Init();
		ModTypeManager::FinishTags(true);
		for (auto target : { Target::Board, Target::SeedPacket, Target::Trail, Target::ParticleSystem, Target::Particle,
			Target::ParticleEmitter, Target::Attachment, Target::AttachEffect, Target::GameObject, Target::MagnetItem,
			Target::Helm, Target::Shield, Target::ProjectileMotion, Target::CoinMotion, Target::ScaryPot, Target::ZenTool,
			Target::GridSquare, Target::PlantRow })
			Add(a, Key::Object(target));
		Add(b, Key::Object(Target::Trail));
		Add(a, Key::Type(ModType::Background, Scope::Board));
		Add(a, Key::Named(Target::Named, "Counter", Scope::Board));
		CHECK(!ExtendedState::Register(&a, Key::Object(Target::Trail), 1u << 21, nullptr, 0, nullptr));
		CHECK(!ExtendedState::Register(&a, Key::Object(Target::Particle, Scope::Player), 1, nullptr, 0, nullptr));
		CHECK(!ExtendedState::Register(&a, Key::Named(Target::Font, "a:b", Scope::Player), 4, nullptr, 0, nullptr));
		Save<Trail> handler, second;
		auto trailKey = Key::Object(Target::Trail);
		CHECK(ExtendedState::Register(&a, trailKey, 0, &handler, 3, "First"));
		CHECK(!ExtendedState::Register(&a, trailKey, 0, &second, 3, "First"));
		CHECK(ExtendedState::Register(&a, trailKey, 0, &second, 1, "Second"));
		second.payload = 233;
		Save<ModGameObject> objHandler;
		CHECK(ExtendedState::Register(&a, Key::Object(Target::GameObject), 0, &objHandler, 1, nullptr));
		Save<ModGridSquareState> cells;
		CHECK(ExtendedState::Register(&a, Key::Object(Target::GridSquare), 0, &cells, 2, nullptr));
		Save<ModTypeState> backgrounds;
		CHECK(ExtendedState::Register(&a, Key::Type(ModType::Background, Scope::Board), 0, &backgrounds, 1, nullptr));

		auto x = gModManager->getIExtraClass();
		CHECK(x && x->GetVTableVersion() >= 2 && !x->getTrailExtraClassPointer(&trail));
		ExtendedState::Begin(board);
		NewGameObjectManager::Begin(board);
		NewGameObjectManager::gPool->mLastID = 0x7fffffffu;
		auto obj = board->AddGameObject(kind, 112, 220, 2);
		CHECK(obj);
		unsigned objectId = obj->mID;
		int value = 17;
		CHECK(x->getModTrailExtraClassSize() == 4 && !x->getModTrailExtraClassSize("gone"));
		CHECK(x->setTrailExtraClassData(&trail, &value, 4));
		CHECK(!x->setTrailExtraClassData(&trail, &value, 8));
		CHECK(!x->setTrailExtraClassData(&trail, nullptr, 4));
		CHECK(*(int*)x->getTrailExtraClassPointer(0) == 17);
		CHECK(!x->getTrailExtraClassPointer((Trail*)((char*)&trail + 1)));
		CHECK(!x->getTrailExtraClassPointer(-1) && !x->getTrailExtraClassPointer(1));
		CHECK(!x->getSeedPacketExtraClassPointer(SEEDBANK_MAX + 5));
		CHECK(!x->getMagnetItemExtraClassPointer(&plant.mMagnetItems[0]));
		CHECK(!x->getGridSquareExtraClassPointer(board, MAX_GRID_SIZE_X, 0));
		CHECK(!x->getPlantRowExtraClassPointer(board, MAX_GRID_SIZE_Y));
		CHECK(!x->getZenToolExtraClassPointer(&pot));
		CHECK(!x->getBoardExtraClassPointer((Board*)app));
		CHECK(!x->getBackgroundExtraClassPointer(-1));
		*(int*)x->getBoardExtraClassPointer(board) = 101;
		*(int*)x->getTrailExtraClassPointer(&trail, "OtherMod") = 102;
		*(int*)x->getParticleSystemExtraClassPointer(&system) = 103;
		*(int*)x->getParticleExtraClassPointer(&particle) = 104;
		*(int*)x->getParticleEmitterExtraClassPointer(&emitter) = 105;
		*(int*)x->getAttachmentExtraClassPointer(&attachment) = 106;
		*(int*)x->getAttachEffectExtraClassPointer(&attachment.mEffectArray[0]) = 107;
		*(int*)x->getAttachEffectExtraClassPointer(&attachment.mEffectArray[1]) = 108;
		*(int*)x->getHelmExtraClassPointer(&z) = 109;
		*(int*)x->getShieldExtraClassPointer(&z) = 110;
		*(int*)x->getProjectileMotionExtraClassPointer(&projectile) = 111;
		*(int*)x->getCoinMotionExtraClassPointer(&coin) = 112;
		*(int*)x->getMagnetItemExtraClassPointer(&plant.mMagnetItems[1]) = 113;
		*(int*)x->getScaryPotExtraClassPointer(&pot) = 114;
		*(int*)x->getGridSquareExtraClassPointer(board, 2, 3) = 115;
		*(int*)x->getPlantRowExtraClassPointer(board, 4) = 116;
		*(int*)x->getSeedPacketExtraClassPointer(packet) = 117;
		int background = 118, counter = 119;
		CHECK(x->getModTypeExtraClassSize(ModType::Background, Scope::Board) == sizeof(background));
		CHECK(x->setTypeExtraClassData(ModType::Background, 601, &background, sizeof(background), Scope::Board));
		CHECK(x->getTypeExtraClassPointer(ModType::Background, 601, Scope::Board) == x->getBackgroundExtraClassPointer(601));
		CHECK(x->getModNamedExtraClassSize("Counter", Scope::Board) == sizeof(counter));
		CHECK(x->setNamedExtraClassData("Counter", &counter, sizeof(counter), Scope::Board));
		CHECK(x->getNamedExtraClassPointer("Counter", Scope::Board) == x->getNamedExtraClassPointer("Counter", "ExampleMod", Scope::Board));
		CHECK(!x->setNamedExtraClassData("Counter", &counter, sizeof(counter), Scope::Player));
		*(int*)x->getGameObjectExtraClassPointer(obj) = 310;
		CHECK(objectId == 0x80000000u && *(int*)x->getGameObjectExtraClassPointer(objectId) == 310);
		CHECK(x->setGameObjectExtraClassData(objectId, &value, 4));
		CHECK(*(int*)x->getGameObjectExtraClassPointer(obj) == value);
		*(int*)x->getGameObjectExtraClassPointer(obj) = 310;

		bytes.clear();
		SaveGameContext w{};
		CHECK(NewGameObjectManager::Sync(&w, board) && BoardSave::Sync(&w, board));
		CHECK(handler.written == 1 && handler.freed == 1 && second.freed == 1 && objHandler.freed == 1);
		CHECK(cells.written == MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y);
		CHECK(backgrounds.written > 0);
		auto stored = bytes;
		CHECK(!stored.empty());
		auto binding = ExtendedState::Find(trailKey, "ExampleMod");
		std::swap(binding->handlers[0], binding->handlers[1]);
		handler.payload = second.payload = 0;
		handler.check = [&](Trail* t, IExtraClass* extra) {
			CHECK(t == &trail && *(int*)extra->getTrailExtraClassPointer(t) == 17);
			CHECK(*(int*)extra->getTrailExtraClassPointer(t, "OtherMod") == 102);
			CHECK(*(int*)extra->getParticleExtraClassPointer(0) == 104);
		};
		backgrounds.check = [&](ModTypeState* type, IExtraClass*) {
			if (type->mType == 789) CHECK(!strcmp(type->mName, "ExampleMod:Moon") && type->mBoard == board);
		};
		ModTypeManager::gRegisteredTypes[{ ModType::Background, "ExampleMod:Moon" }] = 789;
		ModTypeManager::Init();
		ModTypeManager::FinishTags(true);
		NewGameObjectManager::Begin(nullptr);
		CHECK(object.disposed == 1 && !x->getGameObjectExtraClassPointer(objectId));
		ExtendedState::Begin(nullptr);
		auto r = Reader();
		CHECK(NewGameObjectManager::Sync(&r, board) && BoardSave::Sync(&r, board));
		CHECK(handler.read == 0 && cells.read == 0 && objHandler.read == 0);
		ExtendedState::Restore(board, Phase::Effects);
		CHECK(handler.read == 1 && handler.payload == 917 && second.payload == 233);
		CHECK(cells.read == 0 && objHandler.read == 0);
		CHECK(*(int*)x->getBoardExtraClassPointer(board) == 101);
		CHECK(*(int*)x->getParticleSystemExtraClassPointer(0) == 103);
		CHECK(*(int*)x->getParticleEmitterExtraClassPointer(0) == 105);
		CHECK(*(int*)x->getAttachmentExtraClassPointer(0) == 106);
		CHECK(*(int*)x->getAttachEffectExtraClassPointer(0) == 107);
		CHECK(*(int*)x->getAttachEffectExtraClassPointer(1) == 108);
		CHECK(*(int*)x->getBackgroundExtraClassPointer(789) == 118 && !x->getBackgroundExtraClassPointer(601));
		CHECK(*(int*)x->getNamedExtraClassPointer("Counter", nullptr, Scope::Board) == 119);
		ExtendedState::Restore(board, Phase::Board);
		CHECK(*(int*)x->getHelmExtraClassPointer(&z) == 109);
		CHECK(*(int*)x->getShieldExtraClassPointer(&z) == 110);
		CHECK(*(int*)x->getProjectileMotionExtraClassPointer(0) == 111);
		CHECK(*(int*)x->getCoinMotionExtraClassPointer(0) == 112);
		CHECK(*(int*)x->getMagnetItemExtraClassPointer(1) == 113);
		CHECK(*(int*)x->getScaryPotExtraClassPointer(0) == 114);
		CHECK(*(int*)x->getGridSquareExtraClassPointer(board, 2, 3) == 115);
		CHECK(*(int*)x->getPlantRowExtraClassPointer(board, 4) == 116);
		CHECK(*(int*)x->getSeedPacketExtraClassPointer(SEEDBANK_MAX + 4) == 117);
		CHECK(cells.read == cells.written);
		NewGameObjectManager::Restore(board);
		CHECK(objHandler.read == 1 && object.loaded == 1);
		BoardSave::Restore(board);
		BoardSave::Restore(board);
		CHECK(handler.read == 1 && cells.read == cells.written && objHandler.read == 1);

		CHECK(ExtendedState::InitHooks());
		HookAsm::Register native{};
		native.ebx = (int)&attachment;
		registered.at(0x4045A2)(native);
		plant.mMagnetItems[1].mItemType = MAGNET_ITEM_NONE;
		native.edx = (int)&plant;
		native.eax = 1;
		registered.at(0x4615F3)(native);
		plant.mMagnetItems[1].mItemType = (MagnetItemType)1;
		CHECK(!*(int*)x->getMagnetItemExtraClassPointer(1));
		registered.clear();
		CHECK(*(int*)x->getAttachEffectExtraClassPointer(0) == 108 && !*(int*)x->getAttachEffectExtraClassPointer(1));
		ph->mParticles.mBlock->mID += 1u << 16;
		CHECK(!*(int*)x->getParticleExtraClassPointer(&particle));
		ph->mParticles.mBlock->mID = 0;
		CHECK(!x->getParticleExtraClassPointer(0));

		bytes.clear();
		handler.invalid = true;
		SaveGameContext bad{};
		CHECK(!BoardSave::Sync(&bad, board) && handler.written == handler.freed);
		handler.invalid = false;
		NewGameObjectManager::Begin(nullptr);
		CHECK(object.disposed == 2 && !x->getGameObjectExtraClassPointer(objectId));
		bytes = stored;
		bytes.pop_back();
		r = Reader();
		CHECK(NewGameObjectManager::Sync(&r, board) && !BoardSave::Sync(&r, board));
		BoardSave::Restore(board);
		CHECK(handler.read == 1);
		bytes.clear();
		r = Reader();
		CHECK(BoardSave::Sync(&r, board));
		CHECK(!*(int*)x->getBoardExtraClassPointer(board));
		struct LastRead : IBoardEvent
		{
			int calls = 0;
			void EndLevel(Board* b, bool) override
			{
				auto api = gModManager->getIExtraClass();
				auto data = (int*)api->getBoardExtraClassPointer(b);
				CHECK(data && *data == 37);
				BoardEvents::End(b); // No second dispatch.
				++calls;
			}
		} tail;
		auto& listeners = ModEventManager::gBoardEvents;
		CHECK(listeners.empty() && ModEventManager::Register<IBoardEvent>(listeners, &a, &tail));
		BoardEvents::Begin(board);
		*(int*)x->getBoardExtraClassPointer(board) = 37;
		BoardEvents::End(board);
		CHECK(tail.calls == 1 && !x->getBoardExtraClassPointer(board));
		listeners.clear();
		BoardEvents::Begin(board);
		CHECK(!*(int*)x->getBoardExtraClassPointer(board));
		BoardEvents::End(board);
		CHECK(!x->getBoardExtraClassPointer(board));
		NewGameObjectManager::gTypes.mEntries.clear();
		NewGameObjectManager::gSaves.clear();
		SeedBankPages::Clear();
		SeedBankPages::gHooksReady = oldReady;
		Reset();
		free(board->mPlants.mBlock); free(board->mZombies.mBlock); free(board->mProjectiles.mBlock);
		free(board->mGridItems.mBlock); free(board->mCoins.mBlock); free(bank);
		free(trails->mTrails.mBlock); free(attachments->mAttachments.mBlock);
		free(ph->mParticles.mBlock); free(ph->mParticleSystems.mBlock); free(ph->mEmitters.mBlock);
		free(trails); free(attachments); free(ph); free(e); free(app); free(board);
		puts("PASS: extended board, grid, seed, effect, equipment and independent instance save lifecycle");
	}

	static void Players(ModInformation& mod)
	{
		wchar_t previous[MAX_PATH]{}, path[MAX_PATH]{};
		auto count = GetEnvironmentVariableW(L"LOCALAPPDATA", previous, MAX_PATH);
		CHECK(count < MAX_PATH && GetTempPathW(MAX_PATH, path));
		std::wstring temp = std::wstring(path) + L"FudimoState_" + std::to_wstring(GetCurrentProcessId()) +
			L"_" + std::to_wstring(GetTickCount64());
		CHECK(CreateDirectoryW(temp.c_str(), nullptr) && SetEnvironmentVariableW(L"LOCALAPPDATA", temp.c_str()));
		auto player = (PlayerInfo*)calloc(1, sizeof(PlayerInfo));
		auto second = (PlayerInfo*)calloc(1, sizeof(PlayerInfo));
		player->mId = 451;
		second->mId = 452;
		player->mNumPottedPlants = 2;
		auto font = Key::Named(Target::Font, "Numbers", Scope::Player);
		Add(mod, font);
		Add(mod, Key::Object(Target::Player, Scope::Player));
		Add(mod, Key::Object(Target::PottedPlant, Scope::Player));
		Add(mod, Key::Type(ModType::StoreItem, Scope::Player));
		auto sampleKey = Key::Type(ModType::Sound, Scope::Player);
		Add(mod, sampleKey);
		int sampleA = 61, sampleB = -1;
		ModTypeManager::AddSound("ExampleMod:Bell", &sampleA);
		ModTypeManager::AddSound("ExampleMod:BellAlias", &sampleA);
		ModTypeManager::AddSound("ExampleMod:Chime", &sampleB);
		Save<ModTypeState> samples;
		CHECK(ExtendedState::Register(&mod, sampleKey, 0, &samples, 1, "Audio"));
		Save<ModTypeState> callback;
		CHECK(ExtendedState::Register(&mod, font, 0, &callback, 7, "Style"));
		ModTypeManager::gRegisteredTypes[{ ModType::StoreItem, "ExampleMod:Tool" }] = 743;
		ModTypeManager::Init();
		ModTypeManager::FinishTags(true);
		auto x = gModManager->getIExtraClass();
		CHECK(PlayerSave::Create(player) && PlayerSave::Create(second));
		{
			ExtendedState::PlayerScope scope(player);
			CHECK(!x->getPlayerExtraClassPointer(second));
			*(int*)x->getPlayerExtraClassPointer(player) = 27;
			*(int*)x->getFontExtraClassPointer("Numbers") = 28;
			*(int*)x->getStoreItemExtraClassPointer(743) = 29;
			CHECK(ModTypeManager::SoundKeys().size() == 2);
			CHECK(ModTypeManager::FindSoundKey("ExampleMod:BellAlias") == ModTypeManager::FindSoundKey("ExampleMod:Bell"));
			*(int*)x->getSoundExtraClassPointer(sampleA) = 31;
			sampleA = -1;
			CHECK(!x->getSoundExtraClassPointer(61));
			sampleB = 61;
			CHECK(!*(int*)x->getSoundExtraClassPointer(sampleB));
			*(int*)x->getSoundExtraClassPointer(sampleB) = 32;
			sampleA = 79;
			CHECK(*(int*)x->getSoundExtraClassPointer(sampleA) == 31);
			*(int*)x->getPottedPlantExtraClassPointer(player->mPottedPlant + 1) = 30;
			CHECK(!x->getPottedPlantExtraClassPointer(2));
			CHECK(PlayerSave::Save(player));
			CHECK(callback.written == 1 && callback.freed == 1);
			CHECK(samples.written == 2 && samples.freed == 2);
			sampleA = sampleB = -1; // A player can load before audio has finished loading.
			samples.check = [&](ModTypeState* desc, IExtraClass*) {
				CHECK(desc->mKind == ModType::Sound && desc->mType == -1 && desc->mName);
			};
			*(int*)x->getFontExtraClassPointer("Numbers") = 0;
			callback.payload = 719;
			CHECK(PlayerSave::Save(second));
			callback.check = [&](ModTypeState* desc, IExtraClass* extra) {
				CHECK(desc->mPlayer == player && desc->mKind == ModType::Count && !strcmp(desc->mName, "Numbers"));
				CHECK(*(int*)extra->getFontExtraClassPointer("Numbers") == 28);
				CHECK(*(int*)extra->getPlayerExtraClassPointer(player) == 27);
				CHECK(*(int*)extra->getStoreItemExtraClassPointer(743) == 29);
				CHECK(*(int*)extra->getPottedPlantExtraClassPointer(1) == 30);
			};
			CHECK(PlayerSave::Load(player) && callback.read == 1 && callback.payload == 917);
			CHECK(samples.read == 2);
			samples.check = {};
			sampleA = 88; sampleB = 79;
			CHECK(*(int*)x->getSoundExtraClassPointer(sampleA) == 31);
			CHECK(*(int*)x->getSoundExtraClassPointer(sampleB) == 32);
			CHECK(!x->getSoundExtraClassPointer(61));
			callback.check = {};
			CHECK(PlayerSave::Load(second) && callback.read == 2 && callback.payload == 719);
			CHECK(*(int*)x->getFontExtraClassPointer("Numbers") == 28);
			CHECK(ExtendedState::InitHooks());
			auto sold = (Plant*)calloc(1, sizeof(Plant));
			HookAsm::Register native{};
			native.ecx = (int)player;
			native.edi = (int)sold;
			registered.at(0x51DDC4)(native);
			registered.clear();
			free(sold);
			CHECK(*(int*)x->getPottedPlantExtraClassPointer(0) == 30 && !*(int*)x->getPottedPlantExtraClassPointer(1));
			// Changing the callback version must preserve the original bytes on disk.
			auto binding = ExtendedState::Find(font, "ExampleMod");
			binding->handlers[0].version = 8;
			acceptCleanup = false;
			CHECK(PlayerSave::Load(player) && callback.read == 2);
			CHECK(PlayerSave::Save(player));
			binding->handlers[0].version = 7;
			CHECK(PlayerSave::Load(player) && callback.read == 3 && callback.payload == 917);
		}
		CHECK(!x->getFontExtraClassPointer("Numbers"));
		CHECK(PlayerSave::Remove(player) && PlayerSave::Remove(second));
		free(player); free(second);
		CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", count ? previous : nullptr));
		CHECK(RemoveTestPath(RemoveDirectoryW, (temp + L"\\Fudimo_PVZModLoader").c_str()) && RemoveTestPath(RemoveDirectoryW, temp.c_str()));
		Reset();
		puts("PASS: extended profile isolation, named resources, potted plants, version protection and restoration");
	}

	static void Run()
	{
		ModManager manager;
		gModManager = &manager;
		manager.getMods().resize(2);
		auto& a = manager.getMods().front();
		auto& b = manager.getMods().back();
		a.mModId = "ExampleMod";
		b.mModId = "OtherMod";
		BoardObjects(a, b);
		Players(a);
		gModManager = nullptr;
	}
}
