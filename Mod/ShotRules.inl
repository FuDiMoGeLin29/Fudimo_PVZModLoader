#pragma once

// API 9。本例配合 ExampleEvents.inl 使用。在 Examples/ShotPractice 中改规则后按 F9。
// 未启用示例包时所有植物照常发射。整个过程不假定新增植物的编号。
namespace ShotRules
{
	class IShotRule : public ModInterface
	{
	public:
		int GetVTableVersion() override { return 1; }
		virtual bool ShouldBlock(int theSeedType) = 0;
		virtual int GetExamplePlantType() = 0;
	};

	const ModRegistry<IShotRule> gRules{ "ShotRules", "Fudimo:IShotRule" };
	ModTypeReference gExamplePlant;
	IShotRule* gRule = nullptr;
	ModEventToken gSubscription = 0;

	struct Settings
	{
		int mPlant = SEED_NONE;
		bool mBlockFire = false;
	};

	class Practice : public IShotRule
	{
	public:
		Settings mSettings;
		bool ShouldBlock(int theSeedType) override
		{
			return mSettings.mBlockFire && mSettings.mPlant == theSeedType;
		}
		int GetExamplePlantType() override { return gExamplePlant.Get(); }
	};
	Practice gPractice;

	class Deferred : public IDeferredRegistration
	{
	public:
		bool RegisterObjects(IObjectRegistry* theRegistry) override
		{
			return theRegistry->RegisterRegistryEntry(gRules, "Practice", &gPractice);
		}
	};

	class Migration : public IMissingMappingEvent
	{
	public:
		const char* Remap(const MissingMapping& mapping) override
		{
			// 只接收本 Mod 的旧名。返回 nullptr 保留原有坏档提示。
			auto id = strchr(mapping.mOldName, ':');
			return mapping.mKind == ModType::Plant && id && !strcmp(id + 1, "OldTestPlant") ? "TestPlant" : nullptr;
		}
	};

	class Reader : public IReloadableDataReader
	{
		Settings mPending;
	public:
		bool Begin() override { mPending = {}; return true; }
		bool ReadData(const ModDataRecord& record) override
		{
			// 必填项的存在、类型和取值已由框架检查，后读取的包可覆盖前一个包。
			mPending.mPlant = record.Get("Plant")->mInt;
			mPending.mBlockFire = record.Get("BlockFire")->mBool;
			return true;
		}
		void Commit() override { gPractice.mSettings = mPending; }
		void Rollback() override { mPending = {}; }
	};

	class Ready : public IModEvent
	{
	public:
		void AfterRegistration(IModInformation* info) override
		{
			if (info->IsRegistryFrozen() && gExamplePlant.IsAvailable())
				gRule = info->getRegistryEntry(gRules, "Practice");
		}
	};

	class Fire : public IModEventListener
	{
	public:
		ModEventDecision OnEvent(const ModEventContext& event) override
		{
			// 原版已选定子弹、播放音效。只拦截即将创建子弹的阶段。
			if (gRule && gRule->ShouldBlock(event.mType)) return ModEventDecision::Deny;
			return ModEventDecision::Default;
		}
	};

	class PackChanged : public IResourceReloadListener
	{
	public:
		bool Prepare(const ResourceReload&) override { return true; }
		void Commit() override
		{
			ExampleEvents::gStats.mNoticeKind = ExampleEvents::Stats::Notice::Resources;
			ExampleEvents::gStats.mNotice = 150;
		}
		void Rollback() override {}
	};

	class Reload : public IKeyBinding
	{
	public:
		bool KeyDown(Board*, int) override
		{
			if (!ExampleEvents::gRegistry->ReloadResourcePacks())
			{
				ExampleEvents::gStats.mNoticeKind = ExampleEvents::Stats::Notice::Resources;
				ExampleEvents::gStats.mNotice = -150;
			}
			return true;
		}
	};

	bool Register(IObjectRegistry* registry)
	{
		static Deferred aDeferred;
		static Migration aMigration;
		static Reader aReader;
		static Ready aReady;
		static Fire aFire;
		static PackChanged aPack;
		static Reload aReload;
		const ModDataField fields[] = {
			{ "Plant", ModDataType::Type, true, 0, INT_MAX, ModType::Plant },
			{ "BlockFire", ModDataType::Boolean }
		};

		// 此处 TestPlant 尚未注册。引用需要存活到 AfterRegistration。
		if (!registry->BindType(ModType::Plant, "TestPlant", gExamplePlant) ||
			!registry->RegisterModRegistry(gRules) || !registry->RegisterDeferred(&aDeferred) ||
			!registry->RegisterMissingMappingEvent(&aMigration) || !registry->RegisterModEvent(&aReady) ||
			!registry->RegisterReloadableDataSection("ShotPractice", &aReader, fields, _countof(fields)))
			return false;

		ModEventSubscription settings;
		settings.mKind = ModEventKind::Plant;
		settings.mStage = (int)PlantEventStage::FireBeforeProjectile;
		gSubscription = registry->SubscribeEvent(settings, &aFire);
		ExampleEvents::gReloadedText = registry->RegisterNewLawnString("PacksReloaded", "Resources reloaded");
		return gSubscription && ExampleEvents::gReloadedText && registry->RegisterResourceReloadListener(&aPack) &&
			registry->RegisterKeyBinding("ReloadResources", Sexy::KEYCODE_F11, &aReload, EventPriority::Normal, "重载资源包");
	}
}
