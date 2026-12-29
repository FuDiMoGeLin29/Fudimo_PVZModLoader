#pragma once
#include "../ModInterface/IAlmanacDemo.h"
#include "MiniGameMap.h"
#include <map>
#include <string>
#include <variant>

namespace AlmanacDemo
{
	using ActorKind = AlmanacDemoActorKind;

	struct Actor
	{
		ActorKind kind;
		int type, rowOffset = 0, xOffset = 0, delay = 0, yOffset = 0;
		SeedType imitater = SEED_NONE;
		bool hypnotized = false, bungee = false, start = false;
		CoinMotion motion = COIN_MOTION_COIN;
		SeedType packet = SEED_NONE;
		using Demo = IAlmanacDemo;
		std::variant<std::monostate, Demo::PlantSetup, Demo::ZombieSetup, Demo::GridItemSetup,
			Demo::ProjectileSetup, Demo::CoinSetup, Demo::LawnMowerSetup, Demo::GameObjectSetup,
			Demo::ReanimationSetup, Demo::ParticleSystemSetup, Demo::TrailSetup,
			Demo::AttachmentSetup, Demo::FrameUpdate> setup;
		int data = 0;
		std::string name;

		template<class T>
		void Initialize(T* object, IExtraClass* extra, int state) const
		{
			using Setup = void (*)(T*, IExtraClass*, int, int);
			auto fn = std::get_if<Setup>(&setup);
			if (fn && *fn) (*fn)(object, extra, state, data);
		}
	};

	struct Scene
	{
		int index = 0;
		std::string name;
		BackgroundType background = BACKGROUND_1_DAY;
		int column = 0, row = 0, duration = 0;
		MiniGameMap layout;
		std::vector<Actor> actors;
		std::vector<int> order;
		IAlmanacDemo::FrameUpdate update = nullptr;
		IAlmanacDemo::FrameDraw draw = nullptr;
		int data = 0, drawData = 0, card = -1, pickup = -1;

		std::vector<std::pair<IAlmanacDemo::FrameUpdate, int>> updates;
		std::vector<std::pair<IAlmanacDemo::FrameDraw, int>> draws;

		int FindActor(const char* name) const;
		bool GetActorInfo(int index, AlmanacDemoActorInfo& info) const;
		int Left() const { return layout.Enabled() ? layout.mViewX : LAWN_XMIN; }
		int X() const { return Left() + (layout.Enabled() ? layout.Left(column) : column * 80); }
		int Column(int x) const;
		bool Fits(long long x, long long y, bool zombie) const;
	};

	class Plan final : public IAlmanacDemo
	{
		int count = 1, selected = 0, last = -1;
		std::map<int, Scene> states;
		Scene* Current();
		bool Add(const Actor& actor);

		template<class F>
		bool SetSetup(ActorKind kind, F setup, int data, int index)
		{
			auto scene = Current();
			if (index == -1) index = last;
			if (!scene || (unsigned)index >= scene->actors.size()) return false;
			auto& actor = scene->actors[index];
			if (actor.kind != kind) return false;
			actor.setup = setup;
			actor.data = data;
			return true;
		}
	public:
		bool zombie;
		int type;

		Plan(bool z, int id) : zombie(z), type(id) {}
		bool SetStateCount(int n) override;
		bool SelectState(int index, const char* name = nullptr) override;
		bool SetMap(BackgroundType bg, int col, int row, int duration = 1000,
			const LawnMapDefinition* layout = nullptr) override;
		bool AddPlant(SeedType seed, int dy, int dx, int delay = 0, SeedType mimic = SEED_NONE) override;
		bool AddZombie(ZombieType kind, int dy, int dx, int delay = 0, bool hypnotized = false, bool bungee = false) override;
		bool AddGridItem(GridItemType type, int dy, int dx, int delay = 0) override;
		bool AddProjectile(ProjectileType type, int dy, int dx, int delay = 0, int y = 5) override;
		bool AddCoin(CoinType type, int dy, int dx, int delay = 0, CoinMotion motion = COIN_MOTION_COIN, int y = 0) override;
		bool AddSeedPacket(SeedType seed, int dy, int dx, int delay = 0, int y = 0) override;
		bool AddLawnMower(LawnMowerType type, int dy, int delay = 0, bool start = false) override;
		bool AddGameObject(GameObjectType type, int dy, int dx, int delay = 0, int y = 0) override;
		bool AddReanimation(ReanimationType type, int dy, int dx, int delay = 0, int y = 0) override;
		bool AddParticleSystem(ParticleEffect type, int dy, int dx, int delay = 0, int y = 0) override;
		bool AddTrail(TrailType type, int dy, int dx, int delay = 0, int y = 0) override;
		bool AddAttachment(AttachmentSetup setup, int dy, int dx, int delay = 0, int y = 0, int data = 0) override;
		bool AddIceTrail(int dy, int dx, int duration, int delay = 0) override;
		bool AddAction(int delay, FrameUpdate action, int data = 0) override;
		bool SetSubject(int delay, SeedType mimic = SEED_NONE) override;
		bool SetConveyor(int card, int pickup) override;
		bool SetDraw(FrameDraw draw, int data = 0) override;
		bool SetPlantSetup(PlantSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::Plant, setup, data, actor);
		}
		bool SetZombieSetup(ZombieSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::Zombie, setup, data, actor);
		}
		bool SetGridItemSetup(GridItemSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::GridItem, setup, data, actor);
		}
		bool SetProjectileSetup(ProjectileSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::Projectile, setup, data, actor);
		}
		bool SetCoinSetup(CoinSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::Coin, setup, data, actor);
		}
		bool SetLawnMowerSetup(LawnMowerSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::LawnMower, setup, data, actor);
		}
		bool SetGameObjectSetup(GameObjectSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::GameObject, setup, data, actor);
		}
		bool SetReanimationSetup(ReanimationSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::Reanimation, setup, data, actor);
		}
		bool SetParticleSystemSetup(ParticleSystemSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::ParticleSystem, setup, data, actor);
		}
		bool SetTrailSetup(TrailSetup setup, int data = 0, int actor = -1) override
		{
			return SetSetup(ActorKind::Trail, setup, data, actor);
		}
		bool SetUpdate(FrameUpdate update, int data = 0) override;
		void Disable() override;
		int GetStateCount() override { return count; }
		int GetActorCount() override;
		int AppendState(const char* name) override;
		int GetState() override { return selected; }
		const char* GetStateName(int state) override;
		int GetDuration() override;
		int FindActor(const char* name) override;
		bool GetActorInfo(int index, AlmanacDemoActorInfo& info) override;
		bool SetActorName(const char* name, int index = -1) override;
		bool SetActorDelay(int delay, int index = -1) override;
		bool SetDuration(int duration) override;
		bool AddUpdate(FrameUpdate update, int data = 0) override;
		bool AddDraw(FrameDraw draw, int data = 0) override;
		std::vector<Scene> Finish();
	};

	void Presets(Plan& plan);
	bool HasProviders();
	std::vector<Scene> Configure(bool zombie, int type);
}
