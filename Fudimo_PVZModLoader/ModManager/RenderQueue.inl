#include "NewGameObjectManager.h"
#include "NewRenderManager.h"
// Board::DrawGameObjects (1051)。保留原版排序、逐项绘制及其地图变换 Hook。
// 每次绘制独立持有一个 vector，嵌套绘制也不会覆盖外层尚未绘制的项目。
namespace DataArrayHooks
{
	class RenderQueue
	{
	public:
		std::vector<RenderItem> mItems;

		RenderItem& Add(RenderObjectType type, int order)
		{
			auto& item = mItems.emplace_back();
			item.mRenderObjectType = type;
			item.mZPos = order;
			return item;
		}

		void AddIce(Board& board, MiniGameMap* map)
		{
			int rows = map ? map->GetRows() : MAX_GRID_SIZE_Y;
			for (int row = 0; row < rows; ++row)
			{
				if (!(map ? map->IceTimer(row) : board.mIceTimer[row])) continue;
				Add(RENDER_ITEM_ICE, RENDER_LAYER_GROUND + row * RENDER_LAYER_ROW_OFFSET + GROUND_LAYER_ICE).mBoardGridY = row;
			}
		}

		void AddObjects(Board& board)
		{
			auto& effects = *board.mApp->mEffectSystem;
			auto& systems = effects.mParticleHolder->mParticleSystems;
			auto& animations = effects.mReanimationHolder->mReanimations;
			// 预估常见的主体和阴影。叠加层、冰道和界面项仍可继续增长。
			mItems.reserve(board.mPlants.mSize + board.mCoins.mSize + board.mLawnMowers.mSize +
				2 * (board.mZombies.mSize + board.mProjectiles.mSize) + board.mGridItems.mSize +
				systems.mSize + animations.mSize + MAX_GRID_SIZE_Y + 9);

			bool garden = board.mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN;
			Plant* plant = nullptr;
			while (board.IteratePlants(plant))
			{
				if (plant->mOnBungeeState != NOT_ON_BUNGEE) continue;
				Add(RENDER_ITEM_PLANT, plant->mRenderOrder).mPlant = plant;
				if (garden && plant->mPottedPlantIndex != -1)
					Add(RENDER_ITEM_PLANT_OVERLAY, RENDER_LAYER_PARTICLE + plant->mY).mPlant = plant;
				if ((plant->mSeedType == SEED_MAGNETSHROOM || plant->mSeedType == SEED_GOLD_MAGNET) &&
					plant->DrawMagnetItemsOnTop())
					Add(RENDER_ITEM_PLANT_MAGNET_ITEMS, RENDER_LAYER_TOP - 1).mPlant = plant;
			}
			Coin* coin = nullptr;
			while (board.IterateCoins(coin))
				Add(RENDER_ITEM_COIN, coin->mRenderOrder).mCoin = coin;

			Zombie* zombie = nullptr;
			while (board.IterateZombies(zombie))
			{
				if (zombie->mZombieType == ZOMBIE_BOSS)
				{
					// 1051 最多写入 4 个本体部件和 1 个附加动画。
					int index = (int)mItems.size();
					mItems.resize(index + 5);
					board.AddBossRenderItem(mItems.data(), index, zombie);
					mItems.resize(index);
					continue;
				}
				Add(RENDER_ITEM_ZOMBIE, zombie->mRenderOrder).mZombie = zombie;
				int row = zombie->mRow * RENDER_LAYER_ROW_OFFSET;
				if (zombie->HasShadow())
					Add(RENDER_ITEM_ZOMBIE_SHADOW, RENDER_LAYER_GROUND + row + GROUND_LAYER_SHADOW).mZombie = zombie;
				if (zombie->mZombieType == ZOMBIE_BUNGEE)
					Add(RENDER_ITEM_ZOMBIE_BUNGEE_TARGET, RENDER_LAYER_PROJECTILE + row + 1).mZombie = zombie;
			}
			Projectile* shot = nullptr;
			while (board.IterateProjectiles(shot))
			{
				Add(RENDER_ITEM_PROJECTILE, shot->mRenderOrder).mProjectile = shot;
				Add(RENDER_ITEM_PROJECTILE_SHADOW, RENDER_LAYER_GROUND +
					shot->mRow * RENDER_LAYER_ROW_OFFSET + GROUND_LAYER_SHADOW).mProjectile = shot;
			}
			LawnMower* mower = nullptr;
			while (board.IterateLawnMowers(mower))
				Add(RENDER_ITEM_MOWER, mower->mRenderOrder).mMower = mower;

			TodParticleSystem* particle = nullptr;
			while (systems.IterateNext(particle))
				if (!particle->mDead && !particle->mIsAttachment)
					Add(RENDER_ITEM_PARTICLE, particle->mRenderOrder).mParticleSytem = particle;
			if (effects.mTrailHolder)
			{
				Trail* trail = nullptr;
				while (effects.mTrailHolder->mTrails.IterateNext(trail))
					if (!trail->mDead && !trail->mIsAttachment)
						Add(RENDER_ITEM_TRAIL, trail->mRenderOrder).mTrail = trail;
			}
			ModGameObject* object = nullptr;
			while (board.IterateGameObjects(object))
				if (object->mVisible)
					Add(RENDER_ITEM_MOD_OBJECT, object->mRenderOrder).mModObjectID = object->mID;
			Reanimation* animation = nullptr;
			while (board.IterateReanimations(animation))
				if (!animation->mIsAttachment)
					Add(RENDER_ITEM_REANIMATION, animation->mRenderOrder).mReanimation = animation;

			GridItem* grid = nullptr;
			while (board.mGridItems.IterateNext(grid))
			{
				if (grid->mDead) continue;
				Add(RENDER_ITEM_GRID_ITEM, grid->mRenderOrder).mGridItem = grid;
				if (garden && grid->mGridItemType == GRIDITEM_STINKY)
					Add(RENDER_ITEM_GRID_ITEM_OVERLAY, RENDER_LAYER_PARTICLE + (int)(grid->mPosY - 30.0)).mGridItem = grid;
			}
			AddIce(board, MiniGameManager::GetBoardMap(&board));
			NewRenderManager::Collect(&board, mItems);
		}
	};

	// 原函数对齐 EBP 后分配 0x600C 字节，再保存三个寄存器。
	// 保留原有局部变量，在原列表起点只放容器本身，所有 RenderItem 在堆中。
	constexpr int FrameSize = 0x2C;
	static_assert(sizeof(RenderItem) == 12 && sizeof(RenderQueue) <= FrameSize - 12);
	RenderQueue* Queue(Register& r)
	{
		return reinterpret_cast<RenderQueue*>((r.ebp & ~7) - FrameSize + 12);
	}

	void InstallRenderQueue(Installer& hooks)
	{
		hooks.Add(0x416886, [](Register& r) { r.eax = FrameSize; }, OriginalCodeLocation_Without);
		hooks.Add(0x4168A9, [](Register& r) {
			auto queue = ::new (Queue(r)) RenderQueue;
			queue->AddObjects(*(Board*)r.edx);
			r.ebx = 0;
			r.eip = 0x416D5E;
		});

		// 继续执行原版界面层级、屋顶、雾和暴雨的判断，重定向每处入队操作。
		hooks.Add(0x416DC2, [](Register& r) {
			auto queue = Queue(r);
			queue->Add(RENDER_ITEM_BACKDROP, RENDER_LAYER_UI_BOTTOM);
			queue->Add(RENDER_ITEM_BOTTOM_UI, r.ecx);
			queue->Add(RENDER_ITEM_COIN_BANK, RENDER_LAYER_COIN_BANK);
			queue->Add(RENDER_ITEM_TOP_UI, RENDER_LAYER_UI_TOP);
			queue->Add(RENDER_ITEM_SCREEN_FADE, RENDER_LAYER_SCREEN_FADE);
			r.eip = 0x416E49;
		});
		hooks.Add(0x416E75, [](Register& r) {
			Queue(r)->Add(RENDER_ITEM_DOOR_MASK, r.esi);
			r.eip = 0x416E8B;
		});
		hooks.Add(0x416EC4, [](Register& r) {
			Queue(r)->Add(RENDER_ITEM_FOG, RENDER_LAYER_FOG);
			r.eip = 0x416EDE;
		});
		hooks.Add(0x416F09, [](Register& r) {
			Queue(r)->Add(RENDER_ITEM_STORM, RENDER_LAYER_FOG + FOG_LAYER_RAIN);
			r.eip = 0x416F23;
		});
		hooks.Add(0x416F29, [](Register& r) {
			auto queue = Queue(r);
			auto preview = (CursorPreview*)r.ecx;
			queue->Add(RENDER_ITEM_CURSOR_PREVIEW, preview->mRenderOrder).mCursorPreview = preview;
			auto& items = queue->mItems;
			r.edi = r.ecx = (int)items.size();
			r.esi = (int)(items.data() + items.size());
			r.eip = 0x416F6C;
		});
		// 原版 sort(begin, end, count, cmp) 及绘制循环分别重新取一次首地址。
		hooks.Add(0x416F74, [](Register& r) {
			r.edx = (int)Queue(r)->mItems.data();
		}, OriginalCodeLocation_Front);
		hooks.Add(0x416F94, [](Register& r) {
			r.ebx = (int)Queue(r)->mItems.data() + offsetof(RenderItem, mGameObject);
			*(int*)(r.esp + 0x14) = r.ebx;
		}, OriginalCodeLocation_Without);
		// 紧接地图镜头变换。原版的 0..24 仍走跳转表，新增类型绘制后共用还原 Graphics 的出口。
		static_assert(RENDER_ITEM_GRID_ITEM_OVERLAY == 24);
		hooks.Add(0x416FA6, [](Register& r) {
			if ((unsigned)r.eax <= RENDER_ITEM_GRID_ITEM_OVERLAY) return;
			auto item = (RenderItem*)(r.ebx - offsetof(RenderItem, mGameObject));
			auto g = *(Sexy::Graphics**)(r.ebp + 12);
			if (item->mRenderObjectType == RENDER_ITEM_TRAIL && !item->mTrail->mDead)
				item->mTrail->Draw(g);
			else if (item->mRenderObjectType == RENDER_ITEM_MOD_OBJECT)
				NewGameObjectManager::Draw(*(Board**)(r.ebp + 8), item->mModObjectID, g);
			else
				NewRenderManager::Draw(*(Board**)(r.ebp + 8), g, *item);
			r.eip = 0x41732E;
		}, OriginalCodeLocation_Without);
		hooks.Add(0x417340, [](Register& r) { Queue(r)->~RenderQueue(); });
	}
}
