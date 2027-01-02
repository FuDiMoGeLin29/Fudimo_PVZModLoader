#pragma once
#include <map>

// F7 显示本关统计，F8 重载 FudimoConfig.ini，F9 重载 data\Fudimo.ini 的数值和掉落。原版关卡也可使用。
// 要与其他 Mod 共享接口，只需把 IStats 的声明放在双方都包含的头文件里。
namespace ExampleEvents
{
	class IStats : public ModInterface
	{
	public:
		int GetVTableVersion() override { return 1; }
		virtual int GetShots() = 0;
		virtual int GetSun() = 0;
	};

	IObjectRegistry* gRegistry = nullptr;
	IModInformation* gInfo = nullptr;
	int gPlus = -1;
	bool gShowAtStart = false;
	int gBonusEvery = 0;
	int gPeaDiscount = 0;
	int gPeaRefreshPercent = 100;
	float gOpacity = 0.8f;
	char gTitle[32] = "Pea shots";

	class Stats : public IStats
	{
	public:
		Board* mBoard = nullptr;
		bool mVisible = false;
		bool mTracked = false;
		int mShots = 0;
		int mSun = 0;
		int mDrops = 0;
		int mNotice = 0;
		enum class Notice { Config, Data, Resources };
		Notice mNoticeKind = Notice::Config;
		int GetShots() override { return mShots; }
		int GetSun() override { return mSun; }

		void Begin(Board* theBoard)
		{
			mBoard = theBoard;
			mShots = mSun = mDrops = mNotice = 0;
			mVisible = mTracked = gShowAtStart;
		}
	};
	Stats gStats;
	const char* gReloadedText = nullptr;
	bool gTrackPlayerShots = false;

	// 演示跨关卡保存。玩家改名不会改变 mId，切换玩家也不会把统计混在一起。
	class PlayerShots : public IPlayerSave
	{
		std::map<unsigned long, int> mShots;
	public:
		int Get(PlayerInfo* p) const
		{
			if (!p) return 0;
			auto it = mShots.find(p->mId);
			return it == mShots.end() ? 0 : it->second;
		}
		void Add(PlayerInfo* p)
		{
			if (p && Get(p) < INT_MAX) ++mShots[p->mId];
		}
		void ResetData(PlayerInfo* p, IExtraClass*) override { mShots.erase(p->mId); }
		bool ShouldSave(PlayerInfo* p) override { return gTrackPlayerShots && Get(p) > 0; }
		void SavingData(uint8_t*& data, int& size, PlayerInfo* p, IExtraClass*) override
		{
			data = (uint8_t*)&mShots.at(p->mId);
			size = sizeof(int);
		}
		void SavingDataFree(uint8_t*) override {} // 这里返回的是 map 中现有成员的地址。
		void ReadingData(uint8_t* data, int size, PlayerInfo* p, IExtraClass*) override
		{
			int shots;
			if (!data || size != sizeof(shots)) return;
			memcpy(&shots, data, size);
			if (shots >= 0) mShots[p->mId] = shots;
		}
	};
	PlayerShots gPlayerShots;

	class Events : public IModEvent
	{
	public:
		void AfterRegistration(IModInformation* theInfo) override
		{
			// 类型号每次启动可能不同。其他 Mod 也能将自己的射手加入 shared:peas。
			gPlus = theInfo->getNewCoinType("TestCoin");
		}
		void OnMessage(const ModMessage& theMessage) override
		{
			// 其他 Mod 可在 AfterRegistration 中向 ExampleMod 发送 ShowStats，内容为单个字节。
			if (!strcmp(theMessage.mKey, "ShowStats") && theMessage.mSize == 1)
				gShowAtStart = *(const unsigned char*)theMessage.mData != 0;
		}
		void OnConfigReloaded() override { gStats.mNoticeKind = Stats::Notice::Config; gStats.mNotice = 150; }
		void OnDataReloaded() override { gStats.mNoticeKind = Stats::Notice::Data; gStats.mNotice = 150; }
	};

	class StatsProvider : public ICapabilityProvider
	{
	public:
		ModInterface* GetCapability(void* theObject) override
		{
			return theObject == gStats.mBoard ? &gStats : nullptr;
		}
	};

	class PlantEvent : public IPlantEvent
	{
	public:
		bool OnFire(Plant* p, IExtraClass*, Zombie*, int, PlantWeapon) override
		{
			if (p->mBoard && p->mBoard == gStats.mBoard && gInfo->isInTag(ModType::Plant, "shared:peas", p->mSeedType))
			{
				if (gStats.mShots < INT_MAX) ++gStats.mShots;
				if (gTrackPlayerShots) gPlayerShots.Add(p->mApp->mPlayerInfo);
			}
			return false;
		}
	};

	// 只在用户调过配置后启用。模仿者按目标类型判断，也能命中其他 Mod 加入标签的植物。
	class PacketEvent : public ISeedPacketEvent
	{
		bool IsPea(SeedType theType, SeedType theImitater)
		{
			return gInfo->isInTag(ModType::Plant, "shared:peas", theType == SEED_IMITATER ? theImitater : theType);
		}
	public:
		void GetPlantCost(Board*, SeedType theType, SeedType theImitater, int& theCost) override
		{
			if (gPeaDiscount && IsPea(theType, theImitater))
				theCost = theCost <= gPeaDiscount ? 0 : theCost - gPeaDiscount;
		}

		void GetRefreshTime(SeedType theType, SeedType theImitater, int& theTime) override
		{
			if (gPeaRefreshPercent != 100 && theTime > 0 && IsPea(theType, theImitater))
				theTime = (int)(std::min<long long>)(INT_MAX - 1, (long long)theTime * gPeaRefreshPercent / 100);
		}
	};

	class Bonus : public ILootModifier
	{
	public:
		void ModifyLoot(Zombie* z, ZombieLoot& theLoot) override
		{
			if (gBonusEvery <= 0 || gPlus < 0 || z->mBoard != gStats.mBoard) return;
			gStats.mTracked = true;
			if (++gStats.mDrops >= gBonusEvery)
			{
				theLoot.Add((CoinType)gPlus);
				gStats.mDrops = 0;
			}
		}
	};

	class BoardEvent : public IBoardEvent
	{
	public:
		void Initialize(Board* b) override { gStats.Begin(b); }
		void OnLoaded(Board* b) override
		{
			// 旧存档没有 Stats 项，不会执行 ReadingData。
			if (gStats.mBoard != b) gStats.Begin(b);
		}
		void EndLevel(Board*, bool) override { gStats.mBoard = nullptr; }
		void AddSunMoney(Board*, int& theAmount) override
		{
			if (theAmount > 0) gStats.mSun += (std::min)(INT_MAX - gStats.mSun, theAmount);
		}
		void Update(Board*) override
		{
			if (gStats.mNotice > 0) --gStats.mNotice;
			else if (gStats.mNotice < 0) ++gStats.mNotice;
		}
		void Draw(Board* b, Sexy::Graphics* g) override
		{
			auto font = CursorExample::gValueFont;
			if (!font || (!gStats.mVisible && !gStats.mNotice)) return;
			char aText[112];
			if (gStats.mNotice)
			{
				if (gStats.mNoticeKind == Stats::Notice::Resources) strcpy_s(aText, "Resource reload failed - see log");
				else if (gStats.mNoticeKind == Stats::Notice::Data) strcpy_s(aText, gStats.mNotice > 0 ? "Data reloaded" : "Reload failed - see log");
				else strcpy_s(aText, gStats.mNotice > 0 ? "Config reloaded" : "Invalid config - see log");
			}
			else if (gTrackPlayerShots)
				sprintf_s(aText, "%s  %d     Sun  %d     Total  %d", gTitle, gStats.mShots, gStats.mSun, gPlayerShots.Get(b->mApp->mPlayerInfo));
			else
				sprintf_s(aText, "%s  %d     Sun  %d", gTitle, gStats.mShots, gStats.mSun);
			auto label = gStats.mNoticeKind == Stats::Notice::Resources && gStats.mNotice > 0 && gReloadedText ?
				TodStringTranslateFix(gReloadedText) : std_string_PVZ(aText);
			int w = font->StringWidthFix(label) + 18;
			g->SetColor(Sexy::Color(30, 46, 23, (int)(255 * gOpacity)));
			g->FillRect(400 - w / 2, 93, w, font->GetHeight() + 10);
			g->SetFont(font);
			g->SetColor(Sexy::Color(255, 242, 174));
			g->DrawStringFix(label, 409 - w / 2, 98 + font->GetAscent());
		}
	};

	class Toggle : public IKeyBinding
	{
	public:
		bool KeyDown(Board*, int) override
		{
			gStats.mVisible = !gStats.mVisible;
			gStats.mTracked = true;
			return true;
		}
	};

	class Reload : public IKeyBinding
	{
		bool mData;
	public:
		explicit Reload(bool theData) : mData(theData) {}
		bool KeyDown(Board*, int) override
		{
			bool aSuccess = mData ? gRegistry->ReloadModData() : gRegistry->ReloadModConfig();
			if (!aSuccess)
			{
				gStats.mNoticeKind = mData ? Stats::Notice::Data : Stats::Notice::Config;
				gStats.mNotice = -150;
			}
			return true;
		}
	};

	class Save : public IBoardSave
	{
	public:
		bool ShouldSave(Board* b) override { return gStats.mBoard == b && gStats.mTracked; }
		void SavingData(uint8_t*& data, int& size, Board*, IExtraClass*) override
		{
			int values[] = { gStats.mShots, gStats.mSun, gStats.mDrops, gStats.mVisible };
			size = sizeof(values);
			data = new uint8_t[size];
			memcpy(data, values, size);
		}
		void SavingDataFree(uint8_t* data) override { delete[] data; }
		void ReadingData(uint8_t* data, int size, Board* b, IExtraClass*) override
		{
			gStats.Begin(b);
			int values[4];
			if (!data || size != sizeof(values)) return;
			memcpy(values, data, size);
			if (values[0] < 0 || values[1] < 0 || values[2] < 0 || values[2] >= 10000) return;
			gStats.mShots = values[0];
			gStats.mSun = values[1];
			gStats.mDrops = values[2];
			gStats.mVisible = values[3] == 1;
			gStats.mTracked = true;
		}
	};

	bool Register(IObjectRegistry* registry)
	{
		gRegistry = registry;
		gInfo = registry->getIModInformation();
		static Events aMod;
		static StatsProvider aProvider;
		static BoardEvent aBoard;
		static Save aSave;
		static Toggle aToggle;
		static Reload aReload(false), aReloadData(true);
		static Bonus aBonus;
		static PlantEvent aPlant;
		static PacketEvent aPacket;
		registry->RegisterPlantEvent(&aPlant);
		for (auto name : { "pvz:SEED_PEASHOOTER", "pvz:SEED_SNOWPEA", "pvz:SEED_REPEATER",
			"pvz:SEED_THREEPEATER", "pvz:SEED_SPLITPEA", "pvz:SEED_GATLINGPEA" })
			if (!registry->RegisterTag(ModType::Plant, "shared:peas", name)) return false;
		return registry->SetEventPriority(&aPlant, EventPriority::Low) &&
			registry->RegisterModEvent(&aMod) &&
			registry->RegisterSeedPacketEvent(&aPacket) &&
			registry->RegisterConfigInt("PeaDiscount", gPeaDiscount, 0, 9990, "豌豆类植物减少的阳光费用，0 为不减免") &&
			registry->RegisterConfigInt("PeaRefreshPercent", gPeaRefreshPercent, 0, 500, "豌豆类卡片冷却百分比，100 为原速") &&
			registry->RegisterBoardEvent(&aBoard, EventPriority::Lowest) &&
			registry->RegisterBoardSave("Stats", 1, &aSave) &&
			registry->RegisterPlayerSave("Shots", 1, &gPlayerShots) &&
			registry->RegisterConfigBool("TrackPlayerShots", gTrackPlayerShots, "按玩家累计射击次数") &&
			registry->RegisterModInterface("Stats", &gStats) &&
			registry->RegisterCapability(CapabilityTarget::Board, "Stats", &aProvider) &&
			registry->RegisterLootModifier(&aBonus) &&
			registry->RegisterConfigBool("ShowStats", gShowAtStart, "开局显示统计面板") &&
			registry->RegisterConfigInt("BonusEvery", gBonusEvery, 0, 10000, "每击败多少只僵尸掉落加号，0 为关闭") &&
			registry->RegisterConfigFloat("PanelOpacity", gOpacity, 0.1f, 1.0f, "统计面板背景不透明度") &&
			registry->RegisterConfigString("PanelTitle", gTitle, sizeof(gTitle), "统计面板标题") &&
			registry->RegisterKeyBinding("ToggleStats", Sexy::KEYCODE_F7, &aToggle, EventPriority::Normal, "显示或隐藏本关统计") &&
			registry->RegisterKeyBinding("ReloadConfig", Sexy::KEYCODE_F8, &aReload, EventPriority::Normal, "重载所有模组配置") &&
			registry->RegisterKeyBinding("ReloadData", Sexy::KEYCODE_F9, &aReloadData, EventPriority::Normal, "重载数据包数值及掉落");
	}
}
