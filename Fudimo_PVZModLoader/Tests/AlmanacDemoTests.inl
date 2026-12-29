// This test binary does not load the game. Native combat is tested in 1051.
void Plant::CobCannonFire(int, int) { CHECK(false); }
void Zombie::BossSpawnAttack() { CHECK(false); }
void Zombie::BossStompAttack() { CHECK(false); }
void Zombie::BossBungeeAttack() { CHECK(false); }
void Zombie::BossRVAttack() { CHECK(false); }
void Zombie::BossHeadAttack() { CHECK(false); }
void Zombie::BungeeDropZombie(Zombie*, int, int) { CHECK(false); }
void Reanimation::SetImageOverride(const char*, Sexy::Image*) { CHECK(false); }
void Reanimation::AssignRenderGroupToPrefix(const char*, int) { CHECK(false); }

namespace AlmanacDemoTests
{
	using namespace AlmanacDemo;
	struct TestPlant : INewPlant
	{
		int version = 6;
		int GetVTableVersion() override { return version; }
		PlantDefinition GetPlantDef() override { return {}; }
		void ConfigureAlmanacDemo(SeedType id, IAlmanacDemo* p) override
		{
			CHECK(version == 6 && id == SEED_ZOMBIE_IMP + 1);
			CHECK(p->SetStateCount(2) && p->SelectState(1, "night"));
			CHECK(p->SetMap(BACKGROUND_2_NIGHT, 1, 2));
			CHECK(p->AddZombie(ZOMBIE_NORMAL, 0, 160));
			CHECK(p->SelectState(0, "day") && p->SetMap(BACKGROUND_1_DAY, 2, 2));
			CHECK(p->AddZombie((ZombieType)NUM_ZOMBIE_TYPES, -1, 333, 15, true));
		}
	};

	struct TestZombie : INewZombie
	{
		int version = 6;
		int GetVTableVersion() override { return version; }
		ZombieDefinition GetZombieDefinition() override { return {}; }
		void ConfigureAlmanacDemo(ZombieType id, IAlmanacDemo* p) override
		{
			CHECK(version == 6 && id == NUM_ZOMBIE_TYPES);
			CHECK(p->SetMap(BACKGROUND_3_POOL, 7, 3));
			CHECK(p->AddPlant(SEED_LILYPAD, -1, -411));
			CHECK(p->AddPlant((SeedType)(SEED_ZOMBIE_IMP + 1), -1, -411, 1));
		}
	};

	struct TestEvent : IPlantEvent
	{
		int version = 4, filter = SEED_ZOMBIE_IMP + 1;
		int GetVTableVersion() override { return version; }
		int getPlantType() override { return filter; }
		void ConfigureAlmanacDemo(SeedType type, IAlmanacDemo* p) override
		{
			CHECK(version == 4 && filter == type);
			if (type == SEED_PEASHOOTER) { p->Disable(); return; }
			CHECK(p->AddZombie(ZOMBIE_NORMAL, 1, 260));
		}
	};

	struct OldZombieEvent : IZombieEvent
	{
		int GetVTableVersion() override { return 3; }
		void ConfigureAlmanacDemo(ZombieType, IAlmanacDemo*) override { CHECK(false); }
	};

	static void Run()
	{
		ModManager mgr;
		auto previous = gModManager;
		gModManager = &mgr;
		CHECK(!HasProviders());
		int maps = 0, total = 0;
		for (bool z : { false, true })
		{
			int count = z ? (int)NUM_ZOMBIE_TYPES : (int)NUM_SEED_TYPES;
			for (int type = 0; type < count; ++type)
			{
				auto scenes = Configure(z, type);
				CHECK(!scenes.empty());
				for (const auto& s : scenes)
				{
					++total;
					CHECK(!s.name.empty() && s.duration > 0 && !s.actors.empty());
					CHECK((s.actors[0].kind == ActorKind::Zombie) == z && s.actors[0].type == type);
					CHECK(s.order.size() == s.actors.size());
					maps |= 1 << s.background;
					int last = 0;
					for (int i : s.order)
					{
						auto& a = s.actors.at(i);
						CHECK(a.delay >= last && a.delay < s.duration);
						CHECK(s.Fits(s.X() + a.xOffset, s.row + a.rowOffset, a.kind == ActorKind::Zombie));
						last = a.delay;
					}
				}
			}
		}
		CHECK(maps == 63 && total > NUM_ZOMBIE_TYPES + NUM_SEED_TYPES);
		CHECK(Configure(false, -1).empty() && Configure(true, NUM_ZOMBIE_TYPES).empty());
		CHECK(Configure(false, SEED_BEGHOULED_BUTTON_SHUFFLE).empty());
		printf("PASS: almanac presets for %d plants and %d zombies, %d states, six terrains\n",
			(int)NUM_SEED_TYPES, (int)NUM_ZOMBIE_TYPES, total);

		auto boss = Configure(true, ZOMBIE_BOSS);
		CHECK(boss.size() == 6);
		for (int i = 0; i < 6; ++i)
			CHECK(boss[i].background == BACKGROUND_6_BOSS && boss[i].update && boss[i].data == i);
		auto bungee = Configure(true, ZOMBIE_BUNGEE);
		CHECK(bungee.size() == 3 && bungee[1].actors[1].type == ZOMBIE_TRAFFIC_CONE);
		CHECK(bungee[1].actors[1].delay == bungee[1].actors[0].delay);
		CHECK(bungee[2].actors[2].type == SEED_UMBRELLA);
		auto grave = Configure(false, SEED_GRAVEBUSTER);
		CHECK(grave.size() == 1 && grave[0].actors.size() == 2);
		CHECK(grave[0].actors[1].kind == ActorKind::GridItem && grave[0].actors[1].type == GRIDITEM_GRAVESTONE);
		CHECK(grave[0].actors[1].delay == 0 && grave[0].actors[0].delay == 100 && grave[0].order[0] == 1);
		puts("PASS: six boss attacks, three bungee roles and a visible grave before the buster");

		Plan objects(false, SEED_WALLNUT);
		CHECK(objects.GetVTableVersion() == 3 && objects.SetMap(BACKGROUND_1_DAY, 4, 2, 360));
		CHECK(objects.AddGridItem(GRIDITEM_LADDER, 0, 0, 3));
		CHECK(objects.SetGridItemSetup([](GridItem*, IExtraClass*, int, int) {}, 27));
		CHECK(!objects.SetPlantSetup(nullptr) && !objects.SetZombieSetup(nullptr));
		CHECK(objects.AddProjectile(PROJECTILE_SNOWPEA, 1, -130, 9, 14) && objects.SetProjectileSetup(nullptr));
		CHECK(objects.AddCoin(COIN_SUN, 0, 80, 3) && objects.SetCoinSetup(nullptr));
		CHECK(objects.AddSeedPacket(SEED_SUNFLOWER, -1, -80, 2) && objects.SetCoinSetup(nullptr));
		CHECK(objects.AddLawnMower(LAWNMOWER_LAWN, -2, 5, true) && objects.SetLawnMowerSetup(nullptr));
		CHECK(objects.AddReanimation(REANIM_SUN, 0, 35, 18) && objects.SetReanimationSetup(nullptr));
		CHECK(objects.AddParticleSystem(PARTICLE_MELONSPLASH, 0, 35, 18) && objects.SetParticleSystemSetup(nullptr));
		CHECK(objects.AddTrail(TRAIL_ICE, -2, 40) && objects.SetTrailSetup(nullptr));
		CHECK(objects.AddAttachment([](AttachmentID&, IAlmanacDemoFrame*, int){}, 0, -60, 1, 24, 25));
		CHECK(objects.AddIceTrail(2, 0, 120, 7));
		CHECK(objects.AddAction(18, [](IAlmanacDemoFrame*, int){}, 77));
		CHECK(!objects.AddGridItem(GRIDITEM_NONE, 0, 0) && !objects.AddGridItem((GridItemType)INT_MAX, 0, 0));
		CHECK(!objects.AddProjectile((ProjectileType)-1, 0, 0) && !objects.AddCoin(COIN_NONE, 1, 0));
		CHECK(!objects.AddSeedPacket(SEED_NONE, 0, 0) && !objects.AddCoin(COIN_SILVER, 0, 0, 0, (CoinMotion)INT_MAX));
		CHECK(!objects.AddLawnMower(LAWNMOWER_LAWN, -3) && !objects.AddGameObject((GameObjectType)INT_MAX, 0, 0));
		CHECK(!objects.AddReanimation(REANIM_NONE, 0, 0) && !objects.AddParticleSystem((ParticleEffect)INT_MAX, 0, 0));
		CHECK(!objects.AddTrail(TRAIL_NONE, 0, 0) && !objects.AddTrail(TRAIL_ICE, 0, INT_MAX));
		CHECK(!objects.AddAttachment(nullptr, 0, 0) && !objects.AddIceTrail(0, 0, 0));
		CHECK(!objects.AddAction(0, nullptr) && !objects.AddAction(360, [](IAlmanacDemoFrame*, int){}));
		CHECK(objects.GetActorCount() == 12 && !objects.SetCoinSetup(nullptr) && !objects.SetGameObjectSetup(nullptr, 0, 0));
		AlmanacDemoActorInfo actor;
		CHECK(objects.GetState() == 0 && objects.GetDuration() == 360 && !objects.GetStateName(-1));
		CHECK(!objects.SetActorName("failed") && !objects.SetActorDelay(1));
		CHECK(objects.GetActorInfo(0, actor) && actor.mKind == ActorKind::Plant && actor.mType == SEED_WALLNUT);
		CHECK(objects.GetActorInfo(4, actor) && actor.mPacketType == SEED_SUNFLOWER && actor.mDelay == 2);
		CHECK(objects.GetActorInfo(10, actor) && actor.mIceDuration == 120 && actor.mType == -1);
		CHECK(objects.GetActorInfo(11, actor) && actor.mKind == ActorKind::Action && actor.mType == -1);
		CHECK(!objects.GetActorInfo(-1, actor) && actor.mKind == ActorKind::None && !actor.mName);
		CHECK(!objects.GetActorInfo(12, actor) && !objects.SetActorName("", 0));
		auto field = objects.Finish().front();
		CHECK(field.actors[1].data == 27 && field.actors[2].yOffset == 14 && field.actors[5].start);
		CHECK(field.actors[4].type == COIN_USABLE_SEED_PACKET && field.actors[4].packet == SEED_SUNFLOWER);
		CHECK(field.actors[9].data == 25 && field.actors[11].data == 77);
		CHECK((field.order == std::vector<int>{ 0, 8, 9, 4, 1, 3, 5, 10, 2, 6, 7, 11 }));
		puts("PASS: almanac field objects, typed setup, delayed effects, layout bounds and stable frame order");

		Plan extension(false, SEED_PEASHOOTER);
		CHECK(extension.GetStateCount() == 1 && extension.GetActorCount() == 0);
		CHECK(extension.AppendState("A") == 0 && extension.SetMap(BACKGROUND_1_DAY, 2, 2));
		CHECK(extension.AddZombie(ZOMBIE_PAIL, 0, 200));
		CHECK(extension.GetActorCount() == 2 && extension.AppendState("B") == 1);
		CHECK(extension.GetStateCount() == 2 && extension.GetActorCount() == 0);
		CHECK(extension.SetMap(BACKGROUND_2_NIGHT, 1, 3));
		CHECK(extension.SelectState(0) && extension.GetActorCount() == 2);
		auto appended = extension.Finish();
		CHECK(appended.size() == 2 && appended[0].name == "A" && appended[1].name == "B");
		CHECK(appended[0].actors.size() == 2 && appended[1].actors.size() == 1);
		CHECK(extension.SetStateCount(INT_MAX) && extension.AppendState("overflow") < 0);
		puts("PASS: almanac additive state registration and actor counts");

		Plan timed(false, SEED_CHERRYBOMB);
		CHECK(!timed.SetDraw(nullptr) && !timed.SetConveyor(0, 1));
		CHECK(timed.SetMap(BACKGROUND_1_DAY, 4, 2, 350));
		CHECK(!timed.SetConveyor(0, 25) && timed.SetSubject(300));
		CHECK(!timed.SetConveyor(-1, 30) && !timed.SetConveyor(30, 30) && !timed.SetConveyor(50, 300));
		CHECK(timed.SetConveyor(34, 260) && !timed.SetSubject(260));
		CHECK(!timed.AddZombie(ZOMBIE_PAIL, 0, 65, 95, true, true));
		for (auto z : { ZOMBIE_BOBSLED, ZOMBIE_BOSS, ZOMBIE_BUNGEE })
			CHECK(!timed.AddZombie(z, 0, 65, 80, false, true));
		CHECK(timed.AddZombie(ZOMBIE_NORMAL, -1, 75, 68, false, true));
		CHECK(timed.SetDraw([](IAlmanacDemoFrame*, Sexy::Graphics*, int) {}, 77));
		auto movie = timed.Finish();
		CHECK(movie.size() == 1 && movie[0].actors.size() == 2);
		CHECK(movie[0].actors[1].bungee && movie[0].actors[0].delay == 300 && movie[0].order[0] == 1);
		CHECK(movie[0].card == 34 && movie[0].pickup == 260 && movie[0].draw && movie[0].drawData == 77);
		Plan opponent(true, ZOMBIE_PAIL);
		CHECK(opponent.SetMap(BACKGROUND_1_DAY, 7, 2) && opponent.SetSubject(380));
		CHECK(!opponent.SetConveyor(0, 215));
		auto cherry = Configure(false, SEED_CHERRYBOMB);
		CHECK(cherry.size() == 1 && cherry[0].actors.size() == 4 && cherry[0].card < cherry[0].pickup);
		for (int i = 1; i <= 3; ++i)
			CHECK(cherry[0].actors[i].bungee && cherry[0].actors[i].rowOffset == i - 2);
		puts("PASS: almanac conveyor, delayed placement, bungee drop order, custom draw and validation");

		auto fire = Configure(true, ZOMBIE_JALAPENO_HEAD);
		CHECK(fire.size() == 1 && fire[0].actors.size() == 4);
		const auto& fuse = fire[0].actors.front();
		CHECK(std::get<IAlmanacDemo::ZombieSetup>(fuse.setup) && fuse.data > 0 && fuse.data + 100 < fire[0].duration);
		CHECK(fire[0].actors[1].rowOffset == 0 && fire[0].actors[2].rowOffset == 0 && fire[0].actors[3].rowOffset != 0);
		puts("PASS: almanac jalapeno fuse fits scene with two targets and an unaffected row");

		Plan named(false, SEED_WALLNUT);
		char target[] = "Target";
		CHECK(!named.SetDuration(90) && !named.SetActorName("A") && !named.SetActorDelay(0));
		CHECK(named.SelectState(0, "one") && named.SetMap(BACKGROUND_1_DAY, 1, 2, 300));
		CHECK(named.SetSubject(150) && named.SetConveyor(1, 50) && !named.SetActorDelay(50, 0));
		CHECK(named.SetActorDelay(60, 0) && named.SetActorName("Subject", 0));
		CHECK(named.AddZombie(ZOMBIE_NORMAL, 0, 240, 120) && named.SetActorName(target));
		target[0] = 'B';
		CHECK(named.FindActor("Target") == 1 && named.FindActor("target") == -1 && named.FindActor(nullptr) == -1);
		CHECK(named.SetActorName("Target") && !named.SetActorName("Subject") && !named.SetActorName(nullptr));
		CHECK(!named.SetActorDelay(-1) && !named.SetActorDelay(300) && !named.SetActorDelay(1, INT_MAX));
		CHECK(!named.SetDuration(120) && named.GetDuration() == 300 && named.SetDuration(121));
		CHECK(named.SetActorDelay(5) && named.AddZombie(ZOMBIE_TRAFFIC_CONE, 1, 340, 9));
		CHECK(named.GetActorInfo(named.FindActor("Target"), actor) && actor.mDelay == 5 &&
			actor.mType == ZOMBIE_NORMAL && actor.mOffsetX == 240 && !strcmp(actor.mName, "Target"));
		auto update = +[](IAlmanacDemoFrame*, int) {};
		auto draw = +[](IAlmanacDemoFrame*, Sexy::Graphics*, int) {};
		CHECK(named.AddUpdate(update, 1) && named.AddUpdate(update, 2) && !named.AddUpdate(nullptr));
		CHECK(named.AddDraw(draw, 3) && named.AddDraw(draw, 4) && !named.AddDraw(nullptr));
		CHECK(named.SetUpdate(update, 5) && named.SetDraw(draw, 6));
		CHECK(named.AppendState("two") == 1 && !strcmp(named.GetStateName(0), "one") && named.GetState() == 1);
		CHECK(!named.GetDuration() && named.FindActor("Target") == -1 && !named.AddUpdate(update));
		CHECK(named.SetMap(BACKGROUND_2_NIGHT, 1, 1) && named.SetActorName("Target") && named.FindActor("Target") == 0);
		CHECK(named.SetMap(BACKGROUND_1_DAY, 1, 2) && named.FindActor("Target") == -1);
		CHECK(named.SelectState(0) && named.FindActor("Target") == 1);
		auto scenesByName = named.Finish();
		auto& a = scenesByName.front();
		CHECK(a.order == std::vector<int>({ 1, 2, 0 }) && a.FindActor("Target") == 1);
		CHECK(a.data == 5 && a.drawData == 6 && a.updates.size() == 2 && a.draws.size() == 2);
		CHECK(a.updates[0].second == 1 && a.updates[1].second == 2 && a.draws[0].second == 3 && a.draws[1].second == 4);
		puts("PASS: scene-scoped names, delayed subjects, timing validation and cooperative callbacks");

		Plan p(false, SEED_IMITATER);
		CHECK(!p.SetStateCount(0) && p.SetStateCount(12));
		CHECK(!p.SelectState(12) && !p.SetMap(BACKGROUND_1_DAY, 1, 3));
		char label[] = "copied";
		CHECK(p.SelectState(11, label)); label[0] = '!';
		CHECK(!p.SetMap(BACKGROUND_GREENHOUSE, 0, 0));
		CHECK(!p.SetMap(BACKGROUND_1_DAY, 0, 0, -1));
		CHECK(!p.SetMap(BACKGROUND_1_DAY, 9, 1));
		CHECK(!p.SetMap(BACKGROUND_1_DAY, 1, 5));
		CHECK(p.SetMap(BACKGROUND_3_POOL, 2, 5));
		CHECK(!p.AddZombie(ZOMBIE_NORMAL, 1, 0));
		CHECK(!p.AddPlant(SEED_SUNFLOWER, 0, INT_MIN));
		CHECK(!p.AddPlant(SEED_IMITATER, 0, -80, 0, SEED_IMITATER));
		CHECK(!p.AddZombie(ZOMBIE_INVALID, 0, 30));
		CHECK(!p.AddZombie(ZOMBIE_NORMAL, INT_MAX, 30));
		CHECK(!p.AddZombie(ZOMBIE_NORMAL, 0, INT_MAX));
		CHECK(!p.AddZombie(ZOMBIE_NORMAL, 0, 30, 1000));
		CHECK(!p.SetSubject(0, SEED_IMITATER));
		CHECK(p.AddZombie(ZOMBIE_FLAG, 0, 200));
		LawnMapDefinition layout;
		layout.mColumns = 4;
		int w[] = { 116, 54, 90, 80 };
		layout.mColumnWidths = w;
		CHECK(p.SetMap(BACKGROUND_1_DAY, 2, 1, 333, &layout));
		w[0] = 2;
		CHECK(p.SetSubject(80, SEED_SUNFLOWER));
		CHECK(p.SetPlantSetup([](Plant*, IExtraClass*, int, int) {}, 200));
		CHECK(p.AddZombie(ZOMBIE_PAIL, -1, 108, 70, true));
		CHECK(!p.SetPlantSetup(nullptr));
		CHECK(p.SetZombieSetup([](Zombie*, IExtraClass*, int, int) {}, 1337));
		CHECK(p.AddZombie(ZOMBIE_BALLOON, 2, 99, 70));
		CHECK(p.AddPlant(SEED_SNOWPEA, 1, -154, 3));
		CHECK(p.SetUpdate([](IAlmanacDemoFrame*, int) {}, 12));
		CHECK(p.SelectState(0, "mass") && p.SetMap(BACKGROUND_2_NIGHT, 1, 2));
		for (int i = 0; i < 1200; ++i) CHECK(p.AddZombie(ZOMBIE_NORMAL, i % 5 - 2, i % 500, i % 750));
		auto scenes = p.Finish();
		CHECK(scenes.size() == 2 && scenes[0].actors.size() == 1201 && scenes[1].index == 11);
		auto& s = scenes[1];
		CHECK(s.X() == 210 && s.Column(56) == 0 && s.name == "copied");
		CHECK((s.order == std::vector<int>{ 3, 1, 2, 0 }) && s.update && s.data == 12);
		CHECK(std::get<IAlmanacDemo::PlantSetup>(s.actors[0].setup) && s.actors[0].data == 200 && s.actors[0].imitater == SEED_SUNFLOWER);
		CHECK(std::get<IAlmanacDemo::ZombieSetup>(s.actors[1].setup) && s.actors[1].data == 1337 && s.actors[1].hypnotized);
		CHECK(p.Finish().empty());
		puts("PASS: almanac state isolation, layout copy, relative coordinates, timed actors and callbacks");

		TestPlant plant;
		TestZombie zombie;
		TestEvent e;
		OldZombieEvent legacy;
		mgr.getINewPlants() = { &plant };
		mgr.getINewZombies() = { &zombie };
		mgr.getIPlantEvents() = { &e };
		mgr.getIZombieEvents() = { &legacy };
		CHECK(HasProviders());
		auto plants = Configure(false, SEED_ZOMBIE_IMP + 1);
		auto zombies = Configure(true, NUM_ZOMBIE_TYPES);
		CHECK(plants.size() == 2 && plants[0].actors.size() == 3 && plants[1].actors.size() == 2);
		CHECK(plants[0].actors[1].type == NUM_ZOMBIE_TYPES && plants[0].actors[1].hypnotized);
		CHECK(zombies.size() == 1 && zombies[0].actors[2].type == SEED_ZOMBIE_IMP + 1);
		CHECK(!Configure(false, SEED_PEASHOOTER).empty());
		e.filter = SEED_PEASHOOTER;
		CHECK(Configure(false, SEED_PEASHOOTER).empty());
		e.version = 3;
		plant.version = zombie.version = 5;
		CHECK(!HasProviders() && !Configure(false, SEED_PEASHOOTER).empty());
		CHECK(Configure(false, SEED_ZOMBIE_IMP + 1).empty() && Configure(true, NUM_ZOMBIE_TYPES).empty());
		puts("PASS: almanac new plants/zombies, event filters, disabled and legacy providers");
		gModManager = previous;
	}
}
