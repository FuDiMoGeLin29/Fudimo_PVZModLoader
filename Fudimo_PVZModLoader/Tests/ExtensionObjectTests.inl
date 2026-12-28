// These tests use the same save buffer and 1051-layout objects as MiniGameTests.
// Only the 1051 keystroke matcher is stubbed here. The real one is called by the Win32 SDK.
std_string_PVZ& std_string_PVZ::operator=(const std_string_PVZ& other)
{
	memcpy(data, other.data, sizeof(const char*));
	return *this;
}
TypingCheck::TypingCheck(const std_string_PVZ& phrase) : mPhrase(phrase.c_str()), mRecentTyping("") {}
bool TypingCheck::Check(Sexy::KeyCode key) { return (int)key == mPhrase.c_str()[0]; }

namespace ExtensionObjectTests
{
	struct Item : NamedType<INewStoreItem>
	{
		int bought = 0;
		int GetItemCost() override { return 12; }
		void DrawItemIcon(StoreScreen*, Sexy::Graphics*, int, int, bool) override {}
		void OnPurchased(StoreScreen*, int n) override { bought = n; }
	};

	struct Square : NamedType<INewGridSquare>
	{
		GridSquareType GetBaseType() override { return GRIDSQUARE_POOL; }
		bool CanPlantAt(Board*, int, int, SeedType seed) override { return seed != SEED_SUNFLOWER; }
	};

	struct Object : NamedType<INewGameObject>
	{
		int initialized = 0, updated = 0, disposed = 0, loaded = 0;
		void Initialize(ModGameObject* o) override
		{
			o->mWidth = 25;
			o->mHeight = 20;
			o->mState = ++initialized;
		}
		void Update(ModGameObject* o) override
		{
			++updated;
			if (o->mState == 1)
			{
				CHECK(o->mBoard->AddGameObject(o->mType, 20, 60));
				o->Die();
			}
		}
		void Dispose(ModGameObject*) override { ++disposed; }
		void OnLoaded(ModGameObject*) override { ++loaded; }
	};

	struct Save : IObjectSave<ModGameObject>
	{
		int value = 150;
		void SavingData(uint8_t*& p, int& n, ModGameObject*, IExtraClass*) override { p = (uint8_t*)&value; n = 4; }
		void SavingDataFree(uint8_t* p) override { CHECK(p == (uint8_t*)&value); }
		void ReadingData(uint8_t* p, int n, ModGameObject* o, IExtraClass*) override
		{
			CHECK(p && n == 4 && o->mState == 3);
			memcpy(&value, p, n);
		}
	};

	static void TestStore(ModInformation& mod, LawnApp* app)
	{
		using namespace NewStoreManager;
		auto player = app->mPlayerInfo = (PlayerInfo*)calloc(1, sizeof(PlayerInfo));
		auto shop = (StoreScreen*)calloc(1, sizeof(StoreScreen));
		shop->mApp = app;
		player->mId = 16;
		NamedType<INewStorePage> page("Shelf");
		auto tab = NewStoreManager::Register(&page, &mod);
		CHECK(tab == NUM_STORE_PAGES);
		Item items[18];
		for (int i = 0; i < 18; ++i) items[i].id = "Product" + std::to_string(i);
		auto type = NewStoreManager::Register(&items[0], &mod, tab, 7);
		CHECK(type == MAX_PURCHASES && NewStoreManager::Register(&items[1], &mod, tab, 7) == STORE_ITEM_INVALID);
		CHECK(NewStoreManager::Register(&items[0], &mod, tab, -1) == STORE_ITEM_INVALID);
		for (int i = 1; i < 18; ++i) CHECK(NewStoreManager::Register(items + i, &mod, (StorePages)-1, -1) == type + i);
		ModTypeManager::Init();
		CHECK(ItemAt(tab, 7) == type && ItemAt(tab, 8) == STORE_ITEM_INVALID && ItemAt(tab + 3, 0) == type + 17);
		TurnPage(shop, -1);
		CHECK(shop->mPage == tab + 3);
		TurnPage(shop, 1);
		CHECK(shop->mPage == 0);
		player->mCoins = 11;
		CHECK(!CompletePurchase(shop, type) && !items[0].bought);
		player->mCoins = 30;
		CHECK(CompletePurchase(shop, type) && items[0].bought == 1 && player->mCoins == 18);
		CHECK(!CompletePurchase(shop, type) && player->mCoins == 18);
		CHECK(!PurchaseCount(player, -1) && !PurchaseCount(player, type + 18));
		auto count = (int*)PVZArray::ResolvePVZArray(&player->mPurchases, PVZArray::Member::Purchases, type, 0, nullptr);
		CHECK(count && *count == 1 && &player->mPurchases[2] == PurchaseCount(player, 2));
		int size = 0;
		uint8_t* p = nullptr;
		gPurchases.SavingData(p, size, player, nullptr);
		player->mId = 27;
		CHECK(*PurchaseCount(player, type) == 0);
		player->mId = 16;
		gPurchases.ResetData(player, nullptr);
		gPurchases.ReadingData(p, size, player, nullptr);
		CHECK(*PurchaseCount(player, type) == 1);
		gPurchases.ReadingData(p, size - 1, player, nullptr);
		CHECK(!gPurchases.ShouldSave(player));
		gPurchases.ResetData(player, nullptr);
		gItems = {};
		NewStoreManager::gPages = {};
		gNamedPages.clear();
		gAutoPages.clear();
		free(shop);
		free(player);
		app->mPlayerInfo = nullptr;
		puts("PASS: store pages, 18 items, availability, purchase, balance, per-profile counters and bounded reads");
	}

	static void TestTerrain(ModInformation& mod, Board* b)
	{
		using namespace NewTerrainManager;
		Square tile;
		tile.id = "Pond";
		NamedType<INewPlantRow> lane("Side");
		auto t = NewTerrainManager::Register(&tile, &mod);
		auto r = NewTerrainManager::Register(&lane, &mod);
		CHECK(t == FIRST_SQUARE && r == FIRST_ROW);
		ModTypeManager::Init();
		gNative = { b };
		int a = t, h = r;
		CHECK(*gNative.Square(b, 7, 3, &a) == t && b->mGridSquareType[7][3] == GRIDSQUARE_POOL);
		CHECK(*gNative.Row(b, 2, &h) == r && b->mPlantRow[2] == PLANTROW_NORMAL);
		CHECK(!CanPlant(b, nullptr, 7, 3, SEED_SUNFLOWER) && CanPlant(b, nullptr, 7, 3, SEED_LILYPAD));
		bytes.clear();
		SaveGameContext writer = {};
		CHECK(SyncNative(&writer, b) && !bytes.empty());
		gNative = {};
		auto reader = Reader();
		CHECK(SyncNative(&reader, b));
		RestoreNative(b);
		CHECK(*gNative.Square(b, 7, 3) == t && *gNative.Row(b, 2) == r);
		LawnMapDefinition definition = {};
		definition.mColumns = 12;
		definition.mRows = 8;
		MiniGameMap map;
		CHECK(map.Build(definition, BACKGROUND_1_DAY));
		MiniGameTile cell;
		cell.mGround = t;
		CHECK(map.SetTile(10, 7, cell) && map.HasPool() && map.SetRow(7, r));
		CHECK(map.Tile(10, 7).mGround == t && map.Ground(10, 7) == GRIDSQUARE_POOL && map.Row(7) == PLANTROW_NORMAL);
		CHECK(map.mRowTypes[7] == r && !CanPlant(b, &map, 10, 7, SEED_SUNFLOWER));
		cell.mGround = (GridSquareType)(t + 1);
		CHECK(!map.SetTile(10, 7, cell) && !map.SetRow(7, (PlantRowType)(r + 1)));
		gNative = {};
		struct Reason : NamedType<INewPlantingReason>
		{
			int blocked = 0;
			bool IsBlocked(Board* board, int x, int y, SeedType seed) override
			{
				CHECK(CheckPlanting(board, x, y, seed) == PLANTING_OK);
				return seed == SEED_PEASHOOTER && x == 4;
			}
			void OnRejected(Board*, int, int, SeedType) override { ++blocked; }
		} reason;
		reason.id = "ReservedColumn";
		auto type = NewTerrainManager::Register(&reason, &mod);
		CHECK(type == FIRST_REASON && NewTerrainManager::Register(&reason, &mod) == -1);
		CHECK(CheckPlanting(b, 4, 1, SEED_PEASHOOTER) == type && reason.blocked == 0);
		CHECK(CheckPlanting(b, 3, 1, SEED_PEASHOOTER) == PLANTING_OK);
		CHECK(!Reject(PLANTING_NOT_HERE, b, 4, 1, SEED_PEASHOOTER));
		CHECK(Reject(type, b, 4, 1, SEED_PEASHOOTER) && reason.blocked == 1);
		gReasons = {};
		gRows = {};
		gSquares = {};
		gSquareBases.clear();
		gRowBases.clear();
		puts("PASS: terrain identity, native base, placement, native save and extended column 11 row 8");
	}

	static void TestObjects(ModInformation& mod, Board* b)
	{
		namespace G = NewGameObjectManager;
		Object item;
		Save save;
		item.id = "Button";
		auto type = G::Register(&item, &mod, &save, 1);
		CHECK(type == G::FIRST && G::Register(&item, &mod, nullptr, 1) == OBJECT_TYPE_NONE);
		ModTypeManager::Init();
		G::Begin(b);
		auto q = b->AddGameObject(type, 20, 60);
		auto id = b->GameObjectGetID(q);
		CHECK(id && b->GameObjectTryToGet(id) == q && q->mState == 1);
		CHECK(!b->AddGameObject(OBJECT_TYPE_COIN, 0, 0));
		G::Update(b);
		CHECK(item.initialized == 2 && item.updated == 1 && item.disposed == 1);
		CHECK(!b->GameObjectTryToGet(id));
		auto other = b->AddGameObject(type, 20, 60);
		auto otherID = other->mID;
		HitResult hit = {};
		CHECK(!G::HitTest(b, 45, 60, &hit) && G::HitTest(b, 44, 79, &hit) && hit.mObject == other);
		ModGameObject* first = nullptr;
		CHECK(b->IterateGameObjects(first) && first != other);
		first->Die();
		G::Update(b);
		CHECK(item.disposed == 2 && item.updated == 2);
		bytes.clear();
		SaveGameContext writer = {};
		CHECK(G::Sync(&writer, b) && !bytes.empty());
		G::Begin(nullptr);
		save.value = 0;
		auto reader = Reader();
		CHECK(G::Sync(&reader, b));
		G::Restore(b);
		CHECK(save.value == 150 && item.loaded == 1 && item.initialized == 3 && item.disposed == 3);
		CHECK(b->GameObjectTryToGet(otherID)->mState == 3);
		auto saved = bytes;
		b->GameObjectTryToGet(otherID)->Die();
		G::Update(b);
		bytes.clear();
		CHECK(G::Sync(&writer, b) && bytes.size() == 16); // GOB1, count, SyncBytes length, last ID
		auto empty = Reader();
		CHECK(G::Sync(&empty, b));
		G::Restore(b);
		auto next = b->AddGameObject(type, 20, 60);
		CHECK(next && next->mID > otherID && !b->GameObjectTryToGet(otherID));

		auto real = G::gPool;
		int disposed = item.disposed;
		G::SwapAlmanacPool();
		CHECK(!G::gPool);
		G::ResetPool(b);
		auto guide = b->AddGameObject(type, 24, 54);
		CHECK(guide && guide->mID == 1 && !b->GameObjectTryToGet(next->mID));
		G::SwapAlmanacPool();
		CHECK(G::gPool == real && b->GameObjectTryToGet(next->mID) == next && item.disposed == disposed);
		G::SwapAlmanacPool();
		CHECK(b->GameObjectTryToGet(1) == guide);
		G::ResetPool(nullptr);
		G::SwapAlmanacPool();
		CHECK(b->GameObjectTryToGet(next->mID) == next && item.disposed == disposed + 1);
		puts("PASS: almanac custom object pool isolation, teardown and level restore");
		for (int i = 4; i < (int)saved.size(); ++i)
		{
			bytes.assign(saved.begin(), saved.begin() + i);
			auto partial = Reader();
			CHECK(!G::Sync(&partial, b));
		}
		bytes = saved;
		G::Begin(nullptr);
		auto key = ModTypeManager::TypeName(ModType::GameObject, "Objects:Button");
		ModTypeManager::gTypes.erase(key);
		for (bool allow : {false, true})
		{
			HasWarning::Reset();
			acceptCleanup = allow;
			auto orphan = Reader();
			CHECK(G::Sync(&orphan, b) == allow);
			G::Restore(b);
			CHECK(!b->GameObjectTryToGet(otherID));
		}
		HasWarning::Reset();
		acceptCleanup = false;
		G::Begin(nullptr);
		G::gTypes = {};
		G::gSaves.clear();
		puts("PASS: independent objects, same-frame spawn and death, hit test, ID, save, all truncations and both missing-Mod choices");
	}

	static void TestEmitters(ModInformation& mod)
	{
		namespace E = NewEmitterManager;
		struct Emitter : NamedType<INewEmitter>
		{
			int loaded = 0;
			EmitterType base = (EmitterType)-1;
			EmitterType GetBaseType() override { return base; }
			void OnLoaded(TodParticleEmitter*) override { ++loaded; }
		} shape;
		struct Field : NamedType<INewParticleField>
		{
			int calls = 0;
			void UpdateParticle(TodParticleEmitter*, TodParticle*, int i, float time, float x, float y) override
			{
				CHECK(i == 3 && time == .5f && x == 6 && y == -2);
				++calls;
			}
			void UpdateSystem(TodParticleEmitter*, int i, float time, float x, float y) override
			{
				CHECK(i == 3 && time == .25f && x == 4 && y == 2);
				++calls;
			}
		} force;
		struct Curve : NamedType<INewCurve>
		{
			float Evaluate(float t) override { return t * t; }
		} quadratic;
		shape.id = force.id = quadratic.id = "Motion";
		CHECK((int)E::Register(&shape, &mod) == -1);
		shape.base = EMITTER_CIRCLE_PATH;
		TodEmitterDefinition def = {};
		def.mEmitterType = E::Register(&shape, &mod);
		CHECK(def.mEmitterType == E::FIRST_EMITTER && E::Base(def.mEmitterType) == EMITTER_CIRCLE_PATH);
		CHECK(E::Base(EMITTER_CIRCLE_EVEN_SPACING) == EMITTER_CIRCLE_EVEN_SPACING && (int)E::Register(&shape, &mod) < 0);
		TodParticleEmitter emitter = {};
		emitter.mEmitterDef = &def;
		E::OnLoaded(&emitter);
		emitter.mDead = true;
		E::OnLoaded(&emitter);
		CHECK(shape.loaded == 1);
		emitter.mDead = false;
		TodParticle particle = {};
		FloatParameterTrackNode x{ 0, 2, 10 }, y{ 0, -4, 4 };
		ParticleField field{ E::Register(&force, &mod), { &x, 1 }, { &y, 1 } };
		CHECK(field.mFieldType == PARTICLE_FIELD_COUNT);
		particle.mParticleFieldInterp[3][0] = .5f;
		particle.mParticleFieldInterp[3][1] = .25f;
		emitter.mSystemFieldInterp[3][0] = .25f;
		emitter.mSystemFieldInterp[3][1] = .75f;
		CHECK(E::UpdateField(&emitter, &particle, &field, 3, .5f));
		CHECK(E::UpdateField(&emitter, nullptr, &field, 3, .25f));
		CHECK(E::UpdateField(&emitter, &particle, &field, -1, 0));
		CHECK(E::UpdateField(&emitter, nullptr, &field, MAX_PARTICLE_FIELDS, 0) && force.calls == 2);
		field.mFieldType = FIELD_ACCELERATION;
		CHECK(!E::UpdateField(&emitter, &particle, &field, 0, .5f));
		float stack[] = { 0, .5f, 3, 7 };
		HookAsm::Register reg = {};
		reg.esp = (int)stack;
		reg.eax = E::Register(&quadratic, &mod);
		CHECK(reg.eax > CURVE_EASE_SIN_WAVE);
		E::EvaluateCurve(reg);
		CHECK(reg.eax == CURVE_LINEAR && stack[1] == .25f && stack[2] == 3 && stack[3] == 7);
		E::EvaluateCurve(reg);
		CHECK(stack[1] == .25f);
		E::gBases.clear();
		E::gEmitters = {};
		E::gFields = {};
		E::gCurves = {};
		puts("PASS: emitter templates, field indices and both interpolation pairs, native fallback and custom curves");
	}

	static void TestFieldSave(Board* b)
	{
		namespace S = FieldTypeSave;
		auto app = b->mApp;
		auto effects = app->mEffectSystem = (EffectSystem*)calloc(1, sizeof(EffectSystem));
		auto holder = effects->mAttachmentHolder = (AttachmentHolder*)calloc(1, sizeof(AttachmentHolder));
		auto reanims = effects->mReanimationHolder = (ReanimationHolder*)calloc(1, sizeof(ReanimationHolder));
		auto& animation = MakeItem(reanims->mReanimations);
		auto& attachment = MakeItem(holder->mAttachments);
		auto& enemy = MakeItem(b->mZombies);
		auto& plant = MakeItem(b->mPlants);
		auto& shot = MakeItem(b->mProjectiles);
		auto& coin = MakeItem(b->mCoins);
		auto& items = b->mGridItems;
		items.mBlock = (DataArray<GridItem>::DataArrayItem*)calloc(2, sizeof(*items.mBlock));
		items.mSize = items.mMaxUsedCount = items.mFreeListHead = items.mMaxSize = 2;
		items.mBlock[0].mID = DATA_ARRAY_KEY_FIRST << DATA_ARRAY_KEY_SHIFT;
		items.mBlock[1].mID = items.mBlock[0].mID + 1;
		auto& pot = items.mBlock[0].mItem;
		auto& tool = items.mBlock[1].mItem;
		auto advice = b->mAdvice = (MessageWidget*)calloc(1, sizeof(MessageWidget));
		auto types = ModTypeManager::gRegisteredTypes;
		auto registerFields = [&](int offset) {
			ModTypeManager::gRegisteredTypes = types;
			for (auto f : S::FIELDS)
				ModTypeManager::gRegisteredTypes[{ f.mKind, std::string("Fields:Item") }] = f.mFirst + offset;
			ModTypeManager::Init();
		};
		auto fill = [&]() {
			b->mHelpIndex = (AdviceType)NUM_ADVICE_TYPES;
			advice->mMessageStyle = advice->mMessageStyleNext = (MessageStyle)NewMessageManager::FIRST_STYLE;
			advice->mReanimType = (ReanimationType)NUM_REANIMS;
			enemy.mHelmType = (HelmType)(HELMTYPE_TALLNUT + 1);
			enemy.mShieldType = (ShieldType)(SHIELDTYPE_LADDER + 1);
			enemy.mHelmHealth = enemy.mShieldHealth = 77;
			plant.mMagnetItems[0].mItemType = (MagnetItemType)(MAGNET_ITEM_PICK_AXE + 1);
			shot.mMotionType = (ProjectileMotion)(MOTION_HOMING + 1);
			coin.mCoinMotion = (CoinMotion)(COIN_MOTION_FROM_BOSS + 1);
			coin.mPottedPlantSpec.mWhichZenGarden = (GardenType)NewGardenManager::FIRST;
			coin.mPottedPlantSpec.mDrawVariation = (DrawVariation)(VARIATION_AQUARIUM + 1);
			coin.mPottedPlantSpec.mPlantNeed = (PottedPlantNeed)(PLANTNEED_PHONOGRAPH + 1);
			animation.mFilterEffect = (FilterEffect)NUM_FILTER_EFFECTS;
			pot.mGridItemType = GRIDITEM_SCARY_POT;
			pot.mScaryPotType = (ScaryPotType)(SCARYPOT_SUN + 1);
			tool.mGridItemType = GRIDITEM_ZEN_TOOL;
			tool.mGridItemState = (GridItemState)(GRIDITEM_STATE_BRAIN_SQUISHED + 1);
			attachment.mNumEffects = 3;
			attachment.mEffectArray[0].mEffectType = EFFECT_TRAIL;
			attachment.mEffectArray[1].mEffectType = (EffectType)(EFFECT_OTHER + 1);
			attachment.mEffectArray[2].mEffectType = EFFECT_REANIM;
			attachment.mEffectArray[2].mEffectID = 99;
		};
		registerFields(0);
		fill();
		NewMessageManager::Begin(b);
		NewMessageManager::gDisplayed[NUM_ADVICE_TYPES] = true;
		SaveGameContext writer = {};
		bytes.clear();
		CHECK(S::Sync(&writer, b) && !bytes.empty());
		auto original = bytes;
		registerFields(17);
		for (size_t i = 4; i < original.size(); ++i)
		{
			bytes.assign(original.begin(), original.begin() + i);
			auto reader = Reader();
			CHECK(!S::Sync(&reader, b));
		}
		bytes = original;
		auto reader = Reader();
		CHECK(S::Sync(&reader, b) && reader.mBuffer.mReadBitPos == reader.mBuffer.mDataBitSize);
		S::Restore(&reader, b);
		CHECK(!reader.mFailed && NewMessageManager::gDisplayed[NUM_ADVICE_TYPES + 17]);
		unsigned seen = 0;
		CHECK(S::Visit(b, false, [&](int index, int type, int) {
			if (type >= S::FIELDS[index].mFirst)
			{
				CHECK(type == S::FIELDS[index].mFirst + 17);
				seen |= 1u << index;
			}
			return true;
		}));
		CHECK(seen == (1u << _countof(S::FIELDS)) - 1 && enemy.mShieldHealth == 77);
		ModTypeManager::gRegisteredTypes = types;
		ModTypeManager::Init();
		for (bool allow : { false, true })
		{
			HasWarning::Reset();
			acceptCleanup = allow;
			cleanupPrompts = 0;
			fill();
			auto missing = Reader();
			CHECK(S::Sync(&missing, b) == allow && cleanupPrompts == 1 && bytes == original);
			if (!allow) continue;
			S::Restore(&missing, b);
			CHECK(!missing.mFailed && !enemy.mHelmHealth && !enemy.mShieldHealth && shot.mDead);
			CHECK(tool.mDead && pot.mScaryPotType == SCARYPOT_NONE);
			CHECK(coin.mCoinMotion == COIN_MOTION_FROM_SKY && coin.mPottedPlantSpec.mWhichZenGarden == GARDEN_MAIN);
			CHECK(coin.mPottedPlantSpec.mPlantNeed == PLANTNEED_NONE && animation.mFilterEffect == FILTER_EFFECT_NONE);
			CHECK(advice->mMessageStyle == MESSAGE_STYLE_OFF && b->mHelpIndex == ADVICE_NONE);
			CHECK(attachment.mNumEffects == 2 && attachment.mEffectArray[0].mEffectType == EFFECT_TRAIL);
			CHECK(attachment.mEffectArray[1].mEffectType == EFFECT_REANIM && attachment.mEffectArray[1].mEffectID == 99);
		}
		bytes.clear();
		for (int invalid : { -1, MAX_EFFECTS_PER_ATTACHMENT + 1, INT_MAX })
		{
			HasWarning::Reset();
			attachment.mNumEffects = invalid;
			CHECK(!S::Sync(&writer, b) && bytes.empty());
			auto unsafe = Reader();
			CHECK(S::Sync(&unsafe, b));
			S::Restore(&unsafe, b);
			CHECK(HasWarning::Cleaning() && (unsigned)attachment.mNumEffects <= MAX_EFFECTS_PER_ATTACHMENT);
		}
		acceptCleanup = false;
		HasWarning::Reset();
		NewMessageManager::Begin(nullptr);
		free(holder->mAttachments.mBlock);
		free(reanims->mReanimations.mBlock);
		free(holder);
		free(reanims);
		free(effects);
		free(advice);
		free(b->mZombies.mBlock);
		free(b->mPlants.mBlock);
		free(b->mProjectiles.mBlock);
		free(b->mCoins.mBlock);
		free(b->mGridItems.mBlock);
		app->mEffectSystem = nullptr;
		puts("PASS: field dictionaries, reordered IDs, all truncated records, missing types and attachment bounds");
	}

	static void TestFormats(ModInformation& mod)
	{
		namespace S = NewStringManager;
		char label[] = "Sun";
		TodStringListFormat f = {};
		f.mFormatName = label;
		f.mLineSpacingOffset = 4;
		auto tag = S::Register(f, &mod);
		CHECK(tag && !strcmp(tag, "{OBJECTS:SUN}") && !S::Register(f, &mod));
		label[1] = 'x';
		f.mFormatName = "Sunbeam";
		f.mLineSpacingOffset = 9;
		CHECK(S::Register(f, &mod));
		CHECK(S::Find("OBJECTS:SUN}hello")->mLineSpacingOffset == 4);
		CHECK(S::Find("OBJECTS:SUNBEAM")->mLineSpacingOffset == 9);
		CHECK(!S::Find("OBJECTS:SUNLIGHT}") && !S::Find("NORMAL"));
		CHECK(S::Register("Translation", "Existing translation", &mod));
		CHECK(!S::Register("Translation", "Duplicate", &mod));
		CHECK(!S::Register("bad", "A[ALT]B", &mod) && !S::Register("bad}", "A", &mod));
		auto text = S::Register("sun", tag, &mod);
		CHECK(text && !strcmp(text, "[OBJECTS:SUN]"));
		testLawnStrings.clear();
		S::Load();
		CHECK(testLawnStrings.size() == 1 && testLawnStrings[0] == "[OBJECTS:SUN]\n{OBJECTS:SUN}");
		testLawnStrings.clear();
		S::gFormats.clear();
		S::gStrings.clear();
		puts("PASS: native text keys, translation priority, copied names, shared prefixes and invalid delimiters");
	}

	static void TestTyping(ModInformation& mod, Board* b)
	{
		namespace T = NewTypingCheckManager;
		struct Code : INewTypingCheck
		{
			const char* name = "test";
			bool active = true;
			int matches = 0;
			const char* GetPhrase() override { return name; }
			bool IsEnabled(Board*) override { return active; }
			bool OnMatch(LawnApp*, Board*) override { ++matches; return true; }
		} a, other;
		CHECK(T::Register(&a, &mod));
		other.name = "TEsT";
		CHECK(!T::Register(&other, &mod));
		other.name = "";
		CHECK(!T::Register(&other, &mod));
		other.name = "x\n";
		CHECK(!T::Register(&other, &mod));
		CHECK(!T::Check(b->mApp, b, (Sexy::KeyCode)'Z'));
		CHECK(T::Check(b->mApp, b, (Sexy::KeyCode)'T') && a.matches == 1);
		a.active = false;
		CHECK(!T::Check(b->mApp, b, (Sexy::KeyCode)'T') && !T::gChecks[0].mCheck);
		T::Reset();
		T::gChecks.clear();
		puts("PASS: typing check registration, normalized phrases, match, disable and reset");
	}

	static void TestResources()
	{
		Sexy::Image* image = (Sexy::Image*)0x10000;
		Sexy::Font* font = (Sexy::Font*)0x20000;
		int sound = 220;
		std::vector<NewImage> images = { { false, "test", "A", &image } };
		std::vector<ModFont::Registration> fonts(1);
		fonts[0].mOutput = &font;
		std::deque<ModAudio::Sample> sounds(2);
		sounds[0].mOutputs.push_back(&sound);
		sounds[1].mVariable = 221;
		ResourceVariables variables{ images, fonts, sounds };
		auto i = (Sexy::ResourceId)variables.Find(image), f = (Sexy::ResourceId)variables.Find(font);
		auto s = (Sexy::ResourceId)variables.Find((void*)sound), extra = (Sexy::ResourceId)variables.Find((void*)221);
		CHECK(i == FIRST_MOD_IMAGE && f == i + 1 && s == i + 2 && extra == i + 3);
		CHECK(variables.Resolve(i, Sexy::ResType_Image) == &image && !variables.Resolve(f, Sexy::ResType_Image));
		CHECK(variables.Resolve(f, Sexy::ResType_Font) == &font && !variables.Resolve(s, Sexy::ResType_Font));
		CHECK(variables.Resolve(s, Sexy::ResType_Sound) == &sound && !variables.Resolve(i, Sexy::ResType_Sound));
		auto ptr = (int*)variables.Resolve(extra, Sexy::ResType_Sound);
		for (int n = 0; n < 2048; ++n) sounds.emplace_back();
		CHECK(ptr && ptr == variables.Resolve(extra, Sexy::ResType_Sound) && *ptr == 221);
		sound = -1;
		CHECK(variables.Find((void*)220) == IMAGE_NONE_ID && variables.Find((void*)-1) == IMAGE_NONE_ID);
		CHECK(!variables.Resolve((Sexy::ResourceId)INT_MAX, Sexy::ResType_Image));
		puts("PASS: image, font and sound lookup, type mismatches, 2048 runtime sounds and released IDs");
	}

	static void TestSceneEffects(ModInformation& mod, Board* b)
	{
		namespace S = NewSceneManager;
		struct Water : NamedType<INewPoolEffect>
		{
			int initialized = 0, loaded = 0, disposed = 0, ticks = 0;
			void Initialize(Board*, PoolEffect*, bool load) override { load ? ++loaded : ++initialized; }
			void Dispose(Board*, PoolEffect*) override { ++disposed; }
			void Update(Board*, PoolEffect*) override { ++ticks; }
			void Draw(Board*, PoolEffect*, Sexy::Graphics*) override {}
		} water;
		struct Scene : NamedType<INewCutScene>
		{
			int started = 0, ended = 0, ticks = 0;
			void Start(CutScene*, GameScenes) override { ++started; }
			bool leave = false;
			void End(CutScene*, GameScenes) override
			{
				++ended;
				if (leave) S::Begin(nullptr);
			}
			bool Update(CutScene*, GameScenes) override { return ++ticks == 1; }
		} scene;
		water.id = "Reflections";
		scene.id = "Introduction";
		auto w = S::Register(&water, &mod);
		auto s = S::Register(&scene, &mod);
		CHECK(w == S::FIRST_POOL && s == S::FIRST_CUTSCENE);
		ModTypeManager::Init();
		PoolEffect pool = {};
		b->mApp->mPoolEffect = &pool;
		auto cut = b->mCutScene = (CutScene*)calloc(1, sizeof(CutScene));
		cut->mBoard = b;
		cut->mApp = b->mApp;
		S::Begin(b);
		CHECK(!b->SetPoolEffectType((PoolEffectType)-1) && !b->SetCutSceneType((CutSceneType)(s + 1)));
		CHECK(b->SetPoolEffectType(w) && b->SetPoolEffectType(w) && water.initialized == 1);
		CHECK(b->SetCutSceneType(s));
		cut->mPreUpdatingBoard = true;
		b->mApp->mGameScene = SCENE_LEVEL_INTRO;
		CHECK(!S::Update(cut) && scene.started == 0);
		cut->mPreUpdatingBoard = false;
		CHECK(S::Update(cut) && !S::Update(cut) && scene.started == 1 && scene.ticks == 2);
		b->mApp->mGameScene = SCENE_PLAYING;
		CHECK(!S::Update(cut) && scene.ended == 1);
		CHECK(S::UpdatePool(b) && water.ticks == 1 && pool.mPoolCounter == 1);
		b->mIceTrapCounter = 1;
		CHECK(S::UpdatePool(b) && water.ticks == 1);
		b->mIceTrapCounter = 0;
		b->mApp->mGameScene = SCENE_ZOMBIES_WON;
		CHECK(S::UpdatePool(b) && water.ticks == 1);
		CHECK(!S::Update(cut) && scene.started == 2);
		SaveGameContext writer = {};
		bytes.clear();
		CHECK(S::Sync(&writer, b) && !bytes.empty());
		S::Begin(nullptr);
		CHECK(scene.ended == 2 && water.disposed == 1);
		auto reader = Reader();
		CHECK(S::Sync(&reader, b));
		S::Restore(b);
		CHECK(b->GetPoolEffectType() == w && b->GetCutSceneType() == s && water.loaded == 1);
		CHECK(b->SetPoolEffectType(POOL_EFFECT_NONE) && water.disposed == 2 && S::UpdatePool(b));
		CHECK(b->SetPoolEffectType(POOL_EFFECT_DEFAULT) && !S::UpdatePool(b));
		CHECK(b->SetCutSceneType(CUTSCENE_DEFAULT));
		bytes.clear();
		CHECK(S::Sync(&writer, b) && bytes.empty());
		CHECK(b->SetCutSceneType(s) && !S::Update(cut));
		scene.leave = true;
		b->mApp->mGameScene = SCENE_PLAYING;
		CHECK(S::Update(cut) && !S::gCurrent.mBoard && scene.ended == 3);
		b->mApp->mPoolEffect = nullptr;
		b->mCutScene = nullptr;
		free(cut);
		S::gPools = {};
		S::gScenes = {};
		puts("PASS: intro and defeat callbacks, water update, freeze, replacement, cleanup and scene save");
	}

	static void TestRenderItems(ModInformation& mod, Board* b)
	{
		namespace R = NewRenderManager;
		struct Layer : NamedType<INewRenderItem>
		{
			bool screen = false;
			bool IsScreenSpace() override { return screen; }
			void Collect(Board*, IRenderQueue* queue) override
			{
				queue->Add(RENDER_LAYER_ABOVE_UI + 2, 0x80000000u);
				queue->Add(RENDER_LAYER_GROUND);
			}
			void Draw(Board*, Sexy::Graphics*, const RenderItem&) override {}
		} world, hud;
		world.id = "World";
		hud.id = "Interface";
		hud.screen = true;
		auto type = R::Register(&world, &mod);
		auto ui = R::Register(&hud, &mod);
		CHECK(type == R::FIRST && ui == type + 1 && R::Register(&world, &mod) == -1);
		CHECK(!R::ScreenSpace(type) && R::ScreenSpace(ui));
		std::vector<RenderItem> items;
		R::Collect(b, items);
		CHECK(items.size() == 4 && items[0].mRenderObjectType == type && items[2].mRenderObjectType == ui);
		CHECK(items[0].mModValue == 0x80000000u && !items[1].mModValue && items[2].mZPos == RENDER_LAYER_ABOVE_UI + 2);
		R::gTypes = {};
		R::gScreenSpace.clear();
		puts("PASS: scoped render queue, retained IDs, order and HUD/world coordinates");
	}

	static void Run()
	{
		auto table = ModTypeManager::gRegisteredTypes;
		ModInformation mod;
		mod.mModId = "Objects";
		auto b = (Board*)calloc(1, sizeof(Board));
		auto app = b->mApp = (LawnApp*)calloc(1, sizeof(LawnApp));
		app->mBoard = b;
		TestStore(mod, app);
		TestTerrain(mod, b);
		TestObjects(mod, b);
		TestEmitters(mod);
		TestFormats(mod);
		TestResources();
		TestTyping(mod, b);
		TestSceneEffects(mod, b);
		TestRenderItems(mod, b);
		TestFieldSave(b);
		ModTypeManager::gRegisteredTypes = std::move(table);
		ModTypeManager::Init();
		bytes.clear();
		free(b);
		free(app);
	}
}
