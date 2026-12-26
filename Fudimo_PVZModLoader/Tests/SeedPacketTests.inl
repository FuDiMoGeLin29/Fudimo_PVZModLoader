// 直接执行 1051 卡牌 Hook 的回调。原版函数由小型替身提供，参数仍用原寄存器和栈。
#include "ModManager/SeedCardHook.cpp"

namespace PacketTest
{
	static SeedPacket* packet;
	static int cleared, planted, charged, drawn;
	static int firstCard = SEED_ZOMBIE_IMP + 2;
	static bool allow, consume, reenter;
	static SeedPacket* otherPacket;
	static int nestedDraw, nestedCost, nestedRefresh;
	static Register Call(unsigned address, Register r);
	static std::vector<int> events;

	struct Card : INewSpecialSeedCard
	{
		int attempts = 0;
		bool accept = false;
		NewSpecialSeedCardDefinition GetCardDef() override
		{
			CHECK(ModResourceFiles::gOwner && ModResourceFiles::gOwner->mModId == "Shelf");
			NewSpecialSeedCardDefinition def;
			def.mName = "New card";
			def.mTooltip = "Use card";
			def.mSunMoney = 125;
			def.mRefreshTime = 525;
			return def;
		}
		bool OnPlanting(Board*, int x, int y) override
		{
			CHECK(x == 7 && y == 4 && ModResourceFiles::gOwner->mModId == "Shelf");
			++attempts;
			return accept;
		}
	};

	struct Restrict : IBoardEvent
	{
		bool canPlant = false;
		bool CanPlantAt(Board*, int x, int y, SeedType type) override
		{
			CHECK(x == 7 && y == 4 && type == firstCard);
			return canPlant;
		}
	};

	struct Event : ISeedPacketEvent
	{
		int order;
		explicit Event(int n) : order(n) {}
		void GetPlantCost(Board* b, SeedType type, SeedType imitater, int& value) override
		{
			CHECK(ModResourceFiles::gOwner->mModId == "Listener");
			if (reenter && order == 1)
			{
				CHECK(++nestedCost == 1);
				CHECK(b->GetCurrentPlantCost(imitater, SEED_NONE) == 125);
			}
			if (type == SEED_WALLNUT) value = -1;
			else if (type == firstCard || (type == SEED_IMITATER && imitater == firstCard))
				value = order == 1 ? value - 25 : value / 2;
		}
		void GetRefreshTime(SeedType type, SeedType imitater, int& value) override
		{
			if (type == SEED_WALLNUT) value = -1;
			if (reenter && order == 1)
			{
				CHECK(++nestedRefresh == 1);
				Register r{};
				r.ecx = type;
				r.edx = imitater;
				auto base = Call(0x467E30, r);
				CHECK(base.eip == 100 && base.eax == 525);
			}
			if (type == SEED_IMITATER) type = imitater;
			if (type == firstCard || type == SEED_PEASHOOTER || type == firstCard - 1)
				value = order == 1 ? value - 25 : value / 2;
		}
		bool CanPickUp(SeedPacket* p) override { CHECK(p == packet); events.push_back(order); return allow; }
		bool MouseDown(SeedPacket* p) override { CHECK(p == packet); events.push_back(10 + order); return consume; }
		bool Draw(SeedPacket* p, Sexy::Graphics* g) override
		{
			CHECK(g->mScaleX == 2.0f);
			if (reenter && order == 1)
			{
				// A -> B -> A。B 可正常处理，回到 A 时执行原版绘制，不重复分发。
				CHECK(++nestedDraw <= 2);
				int args[] = { 0, (int)packet, (int)g };
				Register r{};
				r.esp = (int)args;
				CHECK(!Call(0x488220, r).eip);
				if (p == packet)
				{
					args[1] = (int)otherPacket;
					CHECK(Call(0x488220, r).eip == 101 && g->mScaleX == 2.0f);
				}
				else CHECK(p == otherPacket);
				CHECK(ModResourceFiles::gOwner->mModId == "Listener");
			}
			else CHECK(p == packet);
			g->mScaleX = 4.0f;
			events.push_back(20 + order);
			return consume;
		}
		bool FlashIfReady(SeedPacket* p) override { CHECK(p == packet); events.push_back(30 + order); return consume; }
		void Update(SeedPacket* p) override { CHECK(p == packet); events.push_back(40 + order); }
		void WasPlanted(SeedPacket* p) override { CHECK(p == packet); events.push_back(50 + order); }
	};

	static Register Call(unsigned address, Register r)
	{
		r.eip = 0;
		auto previous = ModResourceFiles::gOwner;
		registered.at(address)(r);
		CHECK(previous == ModResourceFiles::gOwner);
		return r;
	}

	static void Refresh(SeedType t, SeedType target, int expected)
	{
		Register r{};
		packet->mPacketType = t;
		packet->mImitaterType = target;
		r.ecx = t;
		r.edx = target;
		auto direct = Call(0x467E30, r);
		CHECK(direct.eip == 100 && direct.eax == expected);
		auto use = Call(0x488F44, r);
		CHECK(use.eip == 0x488F7D && use.eax == expected);
		r.esi = (int)packet;
		r.ecx = target;
		auto resume = Call(0x486D94, r);
		CHECK(resume.eip == 0x486E06 && resume.eax == expected);
	}
}

void TodDrawImageScaledF(Sexy::Graphics*, Sexy::Image*, float, float, float, float) { ++PacketTest::drawn; }
int Plant::GetCost(SeedType t, SeedType target)
{
	Register r{};
	r.eax = t;
	r.edx = target;
	auto result = PacketTest::Call(0x467B4D, r);
	return result.eip ? result.eax : 100;
}
int Board::GetCurrentPlantCost(SeedType t, SeedType target)
{
	Register r{};
	r.eax = t;
	r.edx = target;
	r.edi = (int)this;
	auto result = PacketTest::Call(0x41DAE4, r);
	CHECK(result.eip == 0x41DAE9);
	return result.eax;
}
bool Board::TakeSunMoney(int value)
{
	++PacketTest::charged;
	if (mSunMoney < value) return false;
	mSunMoney -= value;
	return true;
}
void SeedPacket::WasPlanted()
{
	Register r{};
	r.eax = (int)this;
	CHECK(!PacketTest::Call(0x488EC0, r).eip);
	++PacketTest::planted;
}

static void TestSeedPackets()
{
	using namespace PacketTest;
	ModManager manager;
	gModManager = &manager;
	CHECK(SeedCardHook::InitHooks() && registered.empty());
	auto& mods = manager.getMods();
	mods.resize(2);
	mods[0].mModId = "Shelf";
	mods[0].mNewSpecialSeedCardCount = 1;
	mods[0].mNewSpecialSeedCardStartType = firstCard;
	mods[1].mModId = "Listener";
	Card card;
	NamedType<INewPlant> custom("Previous");
	manager.getINewPlants() = { &custom };
	manager.getINewSpecialSeedCards() = { &card };

	auto b = (Board*)calloc(1, sizeof(Board));
	auto bank = b->mSeedBank = (SeedBank*)calloc(1, sizeof(SeedBank));
	auto cursor = b->mCursorObject = (CursorObject*)calloc(1, sizeof(CursorObject));
	bank->mNumPackets = 2;
	packet = &bank->mSeedPackets[1];
	const SeedType type = (SeedType)firstCard;
	CHECK(SeedCardHook::InitHooks());
	Refresh(type, SEED_NONE, 525);
	Refresh(SEED_IMITATER, type, 525);
	Register r{};
	r.ecx = SEED_PEASHOOTER;
	CHECK(!Call(0x467E30, r).eip);
	registered.clear();

	Event early(1), late(2);
	auto& list = ModEventManager::gSeedPacketEvents;
	CHECK(ModEventManager::Register<ISeedPacketEvent>(list, &mods[1], &late, EventPriority::Low));
	CHECK(ModEventManager::Register<ISeedPacketEvent>(list, &mods[1], &early, EventPriority::High));
	CHECK(!ModEventManager::Register<ISeedPacketEvent>(list, &mods[1], &early));
	Restrict restrict;
	CHECK(ModEventManager::Register<IBoardEvent>(ModEventManager::gBoardEvents, &mods[1], &restrict));
	ModEventManager::AfterRegistration(nullptr);
	CHECK(SeedCardHook::InitHooks());
	registered[0x412330] = [](Register&) { ++cleared; };
	BoardEvents::Begin(b);
	gPlantDefs[SEED_PEASHOOTER].mRefreshTime = 725;
	gPlantDefs[firstCard - 1].mRefreshTime = 1025;
	Refresh(SEED_PEASHOOTER, SEED_NONE, 350);
	Refresh(SEED_IMITATER, (SeedType)(firstCard - 1), 500);
	Refresh(SEED_WALLNUT, SEED_NONE, 0);
	Refresh((SeedType)(firstCard + 999), SEED_NONE, 0);
	Refresh(SEED_IMITATER, type, 250);
	r.ecx = SEED_ZOMBIE_IMP;
	CHECK(!Call(0x467E30, r).eip);
	CHECK(Plant::GetCost(SEED_IMITATER, type) == 125);
	CHECK(b->GetCurrentPlantCost(SEED_IMITATER, type) == 50);
	CHECK(!b->GetCurrentPlantCost(SEED_WALLNUT, SEED_NONE));

	int args[48]{};
	r.esp = (int)args;
	alignas(std_string_PVZ) char storage[sizeof(std_string_PVZ)];
	auto name = (std_string_PVZ*)storage;
	memset(storage, 0xA5, sizeof(storage));
	args[1] = (int)name;
	args[2] = SEED_IMITATER;
	args[3] = type;
	CHECK(Call(0x467C00, r).eax == (int)name && !strcmp(name->c_str(), "New card"));
	name->~std_string_PVZ();
	args[1] = type;
	r.ecx = (int)name;
	CHECK(Call(0x467DB0, r).eax == (int)name && !strcmp(name->c_str(), "Use card"));
	name->~std_string_PVZ();
	r.ecx = type;
	CHECK(Call(0x46620E, r).eip == 0x466367 && !drawn);

	r.edi = r.esi = r.eax = args[1] = (int)packet;
	args[2] = (int)calloc(1, sizeof(Sexy::Graphics));
	auto g = (Sexy::Graphics*)args[2];
	g->mScaleX = 2;
	CHECK(Call(0x488500, r).eip == 100 && Call(0x488590, r).eip == 101);
	CHECK(events == std::vector<int>({ 1, 1 }));
	allow = consume = true;
	events.clear();
	CHECK(!Call(0x488500, r).eip && Call(0x488590, r).eip == 101);
	CHECK(Call(0x488220, r).eip == 101 && g->mScaleX == 2 && graphicsStack.empty());
	CHECK(Call(0x487190, r).eip == 100 && !Call(0x487250, r).eip);
	CHECK(events == std::vector<int>({ 1, 2, 1, 2, 11, 21, 31, 41, 42 }));
	events.clear();
	consume = false;
	CHECK(!Call(0x488590, r).eip && !Call(0x488220, r).eip && !Call(0x487190, r).eip);
	CHECK(events == std::vector<int>({ 1, 2, 11, 12, 21, 22, 31, 32 }));
	events.clear();
	otherPacket = &bank->mSeedPackets[0];
	reenter = consume = true;
	CHECK(Call(0x488220, r).eip == 101 && events == std::vector<int>({ 21, 21 }));
	CHECK(b->GetCurrentPlantCost(SEED_IMITATER, type) == 50);
	Register rr{};
	rr.ecx = SEED_IMITATER;
	rr.edx = type;
	CHECK(Call(0x467E30, rr).eax == 250);
	CHECK(nestedDraw == 2 && nestedCost == 1 && nestedRefresh == 1 && graphicsStack.empty());
	consume = reenter = false;
	events.clear();
	puts("PASS: nested native card drawing, cross-slot dispatch, imitater cost and refresh reentry");
	free(g);
	args[6] = 4;
	args[7] = 7;
	args[8] = type;
	r.ebp = (int)b;
	auto use = [&](int index) {
		cursor->mCursorType = CURSOR_TYPE_PLANT_FROM_BANK;
		cursor->mSeedBankIndex = index;
		return Call(0x40FE25, r).eip;
	};
	b->mSunMoney = 100;
	CHECK(use(-1) == 0x410F52 && use(2) == 0x410F52 && use(0) == 0x410F52);
	CHECK(cleared == 3 && !charged && !card.attempts);
	CHECK(use(1) == 0x410EF3 && !charged && !card.attempts);
	restrict.canPlant = true;
	CHECK(use(1) == 0x410EF3 && charged == 1 && card.attempts == 1 && b->mSunMoney == 100 && !planted);
	card.accept = true;
	b->mSunMoney = 49;
	CHECK(use(1) == 0x410F52 && charged == 2 && card.attempts == 1 && !planted);
	b->mSunMoney = 50;
	CHECK(use(1) == 0x410F52 && b->mSunMoney == 0 && planted == 1 && cleared == 4);
	testConveyor = true;
	packet->mPacketType = type;
	packet->mImitaterType = SEED_NONE;
	CHECK(use(1) == 0x410F52 && charged == 3 && b->mSunMoney == 0 && planted == 2 && cleared == 5);
	CHECK(events == std::vector<int>({ 51, 52, 51, 52 }));
	testConveyor = false;
	// 拿起第二页的功能卡再翻回第一页。费用、使用事件和取消都必须落到原来的全局槽号。
	CHECK(SeedBankPages::InitHooks() && SeedBankPages::Prepare(b, 12));
	bank->mNumPackets = 12;
	SeedBankPages::ShowSlot(bank, 11);
	packet = SeedBankPages::Packet(bank, 11);
	packet->mPacketType = type;
	packet->mActive = false;
	bank->mSeedPackets[1].mActive = false;
	bank->mSeedPackets[1].mPacketType = SEED_SUNFLOWER;
	SeedBankPages::TurnPage(bank, -1);
	events.clear();
	b->mSunMoney = 50;
	CHECK(use(11) == 0x410F52 && charged == 4 && !b->mSunMoney && planted == 3 && cleared == 6);
	CHECK(events == std::vector<int>({ 51, 52 }));
	Register cancel{};
	cancel.edi = (int)b;
	cancel.eax = 11;
	CHECK(Call(0x40CDDE, cancel).eip == 0x40CDEF && packet->mActive && !bank->mSeedPackets[1].mActive);
	CHECK(use(12) == 0x410F52 && cleared == 7 && charged == 4);
	SeedBankPages::Clear(b);
	packet = nullptr;
	puts("PASS: off-page special card use, costs, priority events, cancellation and stale index");
	BoardEvents::End(b);
	free(cursor);
	free(bank);
	free(b);
	gPlantDefs[SEED_PEASHOOTER].mRefreshTime = gPlantDefs[firstCard - 1].mRefreshTime = 0;
	registered.clear();
	ModEventManager::gBoardEvents.clear();
	list.clear();
	SeedCards::gCards.clear();
	gModManager = nullptr;
	puts("PASS: seed packet priority, pickup, drawing, cooldown, cost, imitater, rejected card, stale slot and conveyor");
}
