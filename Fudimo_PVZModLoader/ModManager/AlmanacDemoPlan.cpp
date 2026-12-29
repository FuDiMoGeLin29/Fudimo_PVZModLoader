#include "../PVZ/PVZ.h"
#include "AlmanacDemoPlan.h"
#include "ModManager.h"
#include "ModTypeManager.h"
#include "ModResourceManager.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/INewZombie.h"
#include "../ModInterface/IPlantEvent.h"
#include "../ModInterface/IZombieEvent.h"
#include <numeric>

namespace AlmanacDemo
{
	static bool Known(bool zombie, int type)
	{
		if (type < 0) return false;
		if (zombie) return type < NUM_ZOMBIE_TYPES ||
			(unsigned)(type - NUM_ZOMBIE_TYPES) < gModManager->getINewZombies().size();
		return type < NUM_SEED_TYPES ||
			(unsigned)(type - (SEED_ZOMBIE_IMP + 1)) < gModManager->getINewPlants().size();
	}

	static bool CanMimic(int type, SeedType mimic)
	{
		return mimic == SEED_NONE ||
			(type == SEED_IMITATER && mimic != SEED_IMITATER && Known(false, mimic));
	}

	int Scene::FindActor(const char* name) const
	{
		if (!name || !*name) return -1;
		for (int i = 0; i < (int)actors.size(); ++i)
			if (actors[i].name == name) return i;
		return -1;
	}

	bool Scene::GetActorInfo(int index, AlmanacDemoActorInfo& info) const
	{
		info = {};
		if ((unsigned)index >= actors.size()) return false;
		const auto& a = actors[index];
		info.mKind = a.kind;
		if (a.kind == ActorKind::IceTrail) info.mIceDuration = a.type;
		else if (a.kind != ActorKind::Action && a.kind != ActorKind::Attachment) info.mType = a.type;
		info.mName = a.name.empty() ? nullptr : a.name.c_str();
		info.mRowOffset = a.rowOffset;
		info.mOffsetX = a.xOffset;
		info.mOffsetY = a.yOffset;
		info.mDelay = a.delay;
		info.mImitaterType = a.imitater;
		info.mPacketType = a.packet;
		info.mMotion = a.motion;
		info.mHypnotized = a.hypnotized;
		info.mBungee = a.bungee;
		info.mStart = a.start;
		return true;
	}

	int Scene::Column(int x) const
	{
		int dx = x - Left();
		return layout.Enabled() ? layout.Column(dx) : std::clamp(dx / 80, 0, MAX_GRID_SIZE_X - 1);
	}

	bool Scene::Fits(long long x, long long y, bool zombie) const
	{
		if (y < 0 || y > INT_MAX) return false;
		auto terrain = ModResourceManager::GetTerrain(background);
		int rows = terrain == BACKGROUND_3_POOL || terrain == BACKGROUND_4_FOG ? 6 : 5;
		int width = 720;
		if (layout.Enabled())
		{
			if (y >= layout.GetRows() || layout.Row((int)y) == PLANTROW_DIRT) return false;
			width = layout.GetWidth();
		}
		else if (y >= rows) return false;
		// Zombies may start just outside the right edge and walk into view.
		return x >= (zombie ? 0 : Left()) && x < Left() + width + (zombie ? 160 : 0);
	}

	bool Plan::SetStateCount(int n)
	{
		if (n < 1) return false;
		Disable();
		count = n;
		return true;
	}

	int Plan::GetActorCount()
	{
		auto s = Current();
		return s ? (int)s->actors.size() : 0;
	}

	const char* Plan::GetStateName(int state)
	{
		auto it = states.find(state);
		return it != states.end() ? it->second.name.c_str() : nullptr;
	}

	int Plan::GetDuration()
	{
		auto s = Current();
		return s ? s->duration : 0;
	}

	int Plan::FindActor(const char* name)
	{
		auto s = Current();
		return s ? s->FindActor(name) : -1;
	}

	bool Plan::GetActorInfo(int index, AlmanacDemoActorInfo& info)
	{
		if (auto s = Current()) return s->GetActorInfo(index, info);
		info = {};
		return false;
	}

	bool Plan::SetActorName(const char* name, int index)
	{
		auto s = Current();
		if (index == -1) index = last;
		if (!s || !name || !*name || (unsigned)index >= s->actors.size()) return false;
		int other = s->FindActor(name);
		if (other >= 0) return other == index;
		s->actors[index].name = name;
		return true;
	}

	bool Plan::SetActorDelay(int delay, int index)
	{
		auto s = Current();
		if (index == -1) index = last;
		if (!s || (unsigned)index >= s->actors.size() || delay < 0 || delay >= s->duration ||
			(index == 0 && delay <= s->pickup)) return false;
		s->actors[index].delay = delay;
		return true;
	}

	bool Plan::SetDuration(int duration)
	{
		auto s = Current();
		if (!s || duration <= 0) return false;
		for (const auto& actor : s->actors)
			if (actor.delay >= duration) return false;
		s->duration = duration;
		return true;
	}

	int Plan::AppendState(const char* name)
	{
		if (count == INT_MAX) return -1;
		// The initial single slot can be filled directly for an unconfigured type.
		int index = count == 1 && states.empty() ? 0 : count++;
		SelectState(index, name ? name : "");
		return index;
	}

	bool Plan::SelectState(int index, const char* name)
	{
		last = -1;
		selected = index >= 0 && index < count ? index : -1;
		if (selected < 0) return false;
		if (name) states[index].name = name;
		return true;
	}

	bool Plan::SetMap(BackgroundType bg, int col, int row, int duration, const LawnMapDefinition* layout)
	{
		last = -1;
		if (selected < 0 || !Known(zombie, type) || duration < 1 || col < 0 || row < 0 ||
			((unsigned)bg > BACKGROUND_6_BOSS && !ModResourceManager::GetBackground(bg))) return false;
		Scene next;
		next.background = bg;
		next.column = col;
		next.row = row;
		next.duration = duration;
		next.index = selected;
		if (layout)
		{
			if (!next.layout.Build(*layout, ModResourceManager::GetTerrain(bg))) return false;
		}
		else if (auto map = ModResourceManager::GetBackgroundMap(bg)) next.layout = *map;
		if (col >= (next.layout.Enabled() ? next.layout.GetColumns() : MAX_GRID_SIZE_X) ||
			!next.Fits(next.X(), row, zombie)) return false;
		next.actors.push_back({ zombie ? ActorKind::Zombie : ActorKind::Plant, type });
		auto& current = states[selected];
		next.name = std::move(current.name);
		current = std::move(next);
		last = 0;
		return true;
	}

	Scene* Plan::Current()
	{
		auto it = states.find(selected);
		return it != states.end() && it->second.duration ? &it->second : nullptr;
	}

	static bool KnownActor(const Actor& actor)
	{
		int type = actor.type;
		if (type < 0) return false;
		switch (actor.kind)
		{
		case ActorKind::None:
			return false;
		case ActorKind::Plant:
			return Known(false, type) && CanMimic(type, actor.imitater);
		case ActorKind::Zombie:
			if (actor.bungee && (type == ZOMBIE_BOSS || type == ZOMBIE_BUNGEE ||
				type == ZOMBIE_BOBSLED || actor.hypnotized)) return false;
			return Known(true, type);
		case ActorKind::GridItem:
			return type > GRIDITEM_NONE && (unsigned)type < GRIDITEM_IZOMBIE_BRAIN + 1 + gModManager->getINewGridItems().size();
		case ActorKind::Projectile:
			return (unsigned)type < NUM_PROJECTILES + gModManager->getINewProjectiles().size();
		case ActorKind::Coin:
			if (type == COIN_NONE || (unsigned)type >= COIN_PRESENT_SURVIVAL_MODE + 1 + gModManager->getINewCoins().size())
				return false;
			if (actor.motion < 0 || (actor.motion > COIN_MOTION_FROM_BOSS &&
				!ModTypeManager::GetName(ModType::CoinMotion, actor.motion))) return false;
			return type != COIN_USABLE_SEED_PACKET || (actor.packet >= 0 &&
				(unsigned)actor.packet < SEED_ZOMBIE_IMP + 1 + gModManager->getINewPlants().size() +
					gModManager->getINewSpecialSeedCards().size());
		case ActorKind::LawnMower:
			return (unsigned)type < NUM_MOWER_TYPES + gModManager->getINewLawnMowers().size();
		case ActorKind::GameObject:
			return type > OBJECT_TYPE_TREE_OF_WISDOM && ModTypeManager::GetName(ModType::GameObject, type);
		case ActorKind::Reanimation:
			return (unsigned)type < NUM_REANIMS + gModManager->getINewReanimations().size();
		case ActorKind::ParticleSystem:
			return type < NUM_PARTICLES || ModTypeManager::GetName(ModType::Particle, type);
		case ActorKind::Trail:
			return type < NUM_TRAILS || ModTypeManager::GetName(ModType::Trail, type);
		case ActorKind::Attachment:
			return std::get<IAlmanacDemo::AttachmentSetup>(actor.setup) != nullptr;
		case ActorKind::IceTrail:
			return type > 0;
		case ActorKind::Action:
			return std::get<IAlmanacDemo::FrameUpdate>(actor.setup) != nullptr;
		}
		return false;
	}

	bool Plan::Add(const Actor& actor)
	{
		last = -1;
		auto s = Current();
		if (!s || actor.delay < 0 || actor.delay >= s->duration || s->actors.size() >= INT_MAX ||
			!KnownActor(actor) || !s->Fits((long long)s->X() + actor.xOffset, (long long)s->row + actor.rowOffset,
				actor.kind == ActorKind::Zombie)) return false;
		last = (int)s->actors.size();
		s->actors.push_back(actor);
		return true;
	}

	bool Plan::AddPlant(SeedType seed, int dy, int dx, int delay, SeedType mimic)
	{
		Actor a{ ActorKind::Plant, seed, dy, dx, delay };
		a.imitater = mimic;
		return Add(a);
	}

	bool Plan::AddZombie(ZombieType kind, int dy, int dx, int delay, bool hypnotized, bool bungee)
	{
		Actor a{ ActorKind::Zombie, kind, dy, dx, delay };
		a.hypnotized = hypnotized;
		a.bungee = bungee;
		return Add(a);
	}

	bool Plan::AddGridItem(GridItemType type, int dy, int dx, int delay)
	{
		return Add({ ActorKind::GridItem, type, dy, dx, delay });
	}

	bool Plan::AddProjectile(ProjectileType type, int dy, int dx, int delay, int y)
	{
		return Add({ ActorKind::Projectile, type, dy, dx, delay, y });
	}

	bool Plan::AddCoin(CoinType type, int dy, int dx, int delay, CoinMotion motion, int y)
	{
		Actor a{ ActorKind::Coin, type, dy, dx, delay, y };
		a.motion = motion;
		if (type == COIN_USABLE_SEED_PACKET) a.packet = SEED_PEASHOOTER;
		return Add(a);
	}

	bool Plan::AddSeedPacket(SeedType seed, int dy, int dx, int delay, int y)
	{
		Actor a{ ActorKind::Coin, COIN_USABLE_SEED_PACKET, dy, dx, delay, y };
		a.packet = seed;
		return Add(a);
	}

	bool Plan::AddLawnMower(LawnMowerType type, int dy, int delay, bool start)
	{
		Actor a{ ActorKind::LawnMower, type, dy, 0, delay };
		a.start = start;
		return Add(a);
	}

	bool Plan::AddGameObject(GameObjectType type, int dy, int dx, int delay, int y)
	{
		return Add({ ActorKind::GameObject, type, dy, dx, delay, y });
	}

	bool Plan::AddReanimation(ReanimationType type, int dy, int dx, int delay, int y)
	{
		return Add({ ActorKind::Reanimation, type, dy, dx, delay, y });
	}

	bool Plan::AddParticleSystem(ParticleEffect type, int dy, int dx, int delay, int y)
	{
		return Add({ ActorKind::ParticleSystem, type, dy, dx, delay, y });
	}

	bool Plan::AddTrail(TrailType type, int dy, int dx, int delay, int y)
	{
		return Add({ ActorKind::Trail, type, dy, dx, delay, y });
	}

	bool Plan::AddAttachment(AttachmentSetup setup, int dy, int dx, int delay, int y, int data)
	{
		Actor a{ ActorKind::Attachment, 0, dy, dx, delay, y };
		a.setup = setup;
		a.data = data;
		return Add(a);
	}

	bool Plan::AddIceTrail(int dy, int dx, int duration, int delay)
	{
		return Add({ ActorKind::IceTrail, duration, dy, dx, delay });
	}

	bool Plan::AddAction(int delay, FrameUpdate action, int data)
	{
		Actor a{ ActorKind::Action, 0, 0, 0, delay };
		a.setup = action;
		a.data = data;
		return Add(a);
	}

	bool Plan::SetSubject(int delay, SeedType mimic)
	{
		last = -1;
		auto s = Current();
		if (!s || delay <= s->pickup || delay >= s->duration || (zombie && mimic != SEED_NONE) ||
			!CanMimic(type, mimic)) return false;
		s->actors[0].delay = delay;
		s->actors[0].imitater = mimic;
		last = 0;
		return true;
	}

	bool Plan::SetConveyor(int card, int pickup)
	{
		auto s = Current();
		if (!s || zombie || card < 0 || pickup <= card || pickup >= s->actors[0].delay) return false;
		s->card = card;
		s->pickup = pickup;
		return true;
	}

	bool Plan::SetDraw(FrameDraw draw, int data)
	{
		auto s = Current();
		if (!s) return false;
		s->draw = draw;
		s->drawData = data;
		return true;
	}

	bool Plan::SetUpdate(FrameUpdate update, int data)
	{
		auto s = Current();
		if (!s) return false;
		s->update = update;
		s->data = data;
		return true;
	}

	bool Plan::AddUpdate(FrameUpdate update, int data)
	{
		auto s = Current();
		if (!s || !update) return false;
		s->updates.emplace_back(update, data);
		return true;
	}

	bool Plan::AddDraw(FrameDraw draw, int data)
	{
		auto s = Current();
		if (!s || !draw) return false;
		s->draws.emplace_back(draw, data);
		return true;
	}

	void Plan::Disable()
	{
		selected = 0;
		count = 1;
		last = -1;
		states.clear();
	}

	std::vector<Scene> Plan::Finish()
	{
		std::vector<Scene> result;
		for (auto& [index, s] : states)
		{
			if (!s.duration) continue;
			s.order.resize(s.actors.size());
			std::iota(s.order.begin(), s.order.end(), 0);
			std::stable_sort(s.order.begin(), s.order.end(), [&](int a, int b) {
				return s.actors[a].delay < s.actors[b].delay;
			});
			result.push_back(std::move(s));
		}
		Disable();
		return result;
	}

	template<class List> static bool Available(const List& list, int version)
	{
		for (auto p : list) if (p && p->GetVTableVersion() >= version) return true;
		return false;
	}

	bool HasProviders()
	{
		return Available(gModManager->getINewPlants(), 6) || Available(gModManager->getINewZombies(), 6) ||
			Available(gModManager->getIPlantEvents(), 4) || Available(gModManager->getIZombieEvents(), 4);
	}

	template<class T, class Providers, class Events, class Filter>
	static void Dispatch(Plan& plan, T type, int first, const Providers& providers, const Events& events, Filter filter)
	{
		auto i = (unsigned)type - (unsigned)first;
		if (i < providers.size() && providers[i] && providers[i]->GetVTableVersion() >= 6)
			providers[i]->ConfigureAlmanacDemo(type, &plan);
		for (auto e : events)
		{
			if (!e || e->GetVTableVersion() < 4) continue;
			int wanted = (e->*filter)();
			if (wanted != type && wanted != -1 && !(plan.zombie && wanted < 0)) continue;
			plan.SelectState(0);
			e->ConfigureAlmanacDemo(type, &plan);
		}
	}

	std::vector<Scene> Configure(bool zombie, int type)
	{
		if (!Known(zombie, type)) return {};
		Plan plan(zombie, type);
		Presets(plan);
		if (zombie) Dispatch(plan, (ZombieType)type, NUM_ZOMBIE_TYPES, gModManager->getINewZombies(),
			gModManager->getIZombieEvents(), &IZombieEvent::getZombieType);
		else Dispatch(plan, (SeedType)type, SEED_ZOMBIE_IMP + 1, gModManager->getINewPlants(),
			gModManager->getIPlantEvents(), &IPlantEvent::getPlantType);
		return plan.Finish();
	}
}
