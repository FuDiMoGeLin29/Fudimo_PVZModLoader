// Included by AlmanacDemo.cpp. Use the same creation paths as a running level.
#include "GridItemHook.h"
#include "ObjectAnimation.h"

namespace AlmanacDemo
{
	static GridItem* CreateGridItem(Board* board, GridItemType type, int col, int row)
	{
		if (!board->mGridItems.CanAlloc()) return nullptr;
		auto app = board->mApp;
		// 这些对象的首帧就要使用动画，先确认能创建，再占用场地物品槽位。
		if (type == GRIDITEM_PORTAL_CIRCLE || type == GRIDITEM_PORTAL_SQUARE || type == GRIDITEM_RAKE ||
			type == GRIDITEM_STINKY || type == GRIDITEM_ZEN_TOOL)
		{
			auto holder = app->mEffectSystem->mReanimationHolder;
			if (!holder || !holder->mReanimations.CanAlloc()) return nullptr;
		}

		GridItem* item = nullptr;
		switch (type)
		{
		case GRIDITEM_GRAVESTONE:
			// The native rise starts at -Rand(50). A preset grave is already above ground.
			board->mEnableGraveStones = true;
			item = board->AddAGraveStone(col, row);
			if (item) item->mGridItemCounter = 100;
			break;
		case GRIDITEM_CRATER:
			item = board->AddACrater(col, row);
			if (item) item->mGridItemCounter = 18000;
			break;
		case GRIDITEM_LADDER:
			item = board->AddALadder(col, row);
			break;
		default:
			item = board->mGridItems.DataArrayAlloc();
			if (!item) return nullptr;
			if (type > GRIDITEM_IZOMBIE_BRAIN)
			{
				item->GridItemInitialize(col, row, type);
				return item;
			}
			if (GridItemHook::Begin(item, type, col, row)) return item;
			item->mGridItemType = type;
			item->mGridX = col;
			item->mGridY = row;
			item->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_PLANT, row, 800);
			break;
		}
		if (!item) return nullptr;
		item->mPosX = (float)board->GridToPixelX(col, row);
		item->mPosY = (float)board->GridToPixelY(col, row);

		// UpdatePortal, UpdateRake and DrawStinky require a live reanimation.
		switch (type)
		{
		case GRIDITEM_PORTAL_CIRCLE:
		case GRIDITEM_PORTAL_SQUARE:
			item->OpenPortal();
			break;
		case GRIDITEM_RAKE:
		{
			auto anim = board->CreateRakeReanim(item->mPosX, item->mPosY, 0);
			if (!anim)
			{
				item->mDead = true;
				return nullptr;
			}
			item->mGridItemReanimID = app->ReanimationGetID(anim);
			item->mGridItemState = GRIDITEM_STATE_RAKE_ATTRACTING;
			item->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, row, GRAVESTONE_LAYER_RAKE);
			break;
		}
		case GRIDITEM_SCARY_POT:
			item->mGridItemState = GRIDITEM_STATE_SCARY_POT_QUESTION;
			item->mScaryPotType = SCARYPOT_SEED;
			item->mSeedType = SEED_PEASHOOTER;
			item->mZombieType = ZOMBIE_NORMAL;
			break;
		case GRIDITEM_BRAIN:
			item->mPosX += 25;
			item->mPosY += 25;
			item->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, row, GRAVESTONE_LAYER_BRAIN);
			break;
		case GRIDITEM_IZOMBIE_BRAIN:
			item->mGridItemCounter = 70;
			item->mPosX -= 40;
			item->mPosY += 40;
			break;
		case GRIDITEM_SQUIRREL:
			item->mGridItemState = GRIDITEM_STATE_SQUIRREL_PEEKING;
			item->mGridItemCounter = 50;
			item->mRenderOrder = Board::MakeRenderOrder(RENDER_LAYER_GRAVE_STONE, row, GRAVESTONE_LAYER_SQUIRREL);
			break;
		case GRIDITEM_STINKY:
		case GRIDITEM_ZEN_TOOL:
		{
			bool snail = type == GRIDITEM_STINKY;
			auto anim = ObjectAnimation::Create(app, snail ? REANIM_STINKY : REANIM_ZENGARDEN_WATERINGCAN,
				item->mPosX + (snail ? 0 : 32), item->mPosY, 0);
			if (!anim)
			{
				item->mDead = true;
				return nullptr;
			}
			anim->mIsAttachment = true;
			item->mGridItemReanimID = app->ReanimationGetID(anim);
			if (snail)
			{
				item->mGridItemState = GRIDITEM_STINKY_WALKING_LEFT;
				item->mGoalX = item->mPosX;
				item->mGoalY = item->mPosY;
				anim->OverrideScale(0.8f, 0.8f);
				anim->PlayReanim("anim_crawl", REANIM_LOOP, 0, 6.0f);
			}
			else
			{
				item->mGridItemState = GRIDITEM_STATE_ZEN_TOOL_WATERING_CAN;
				anim->PlayReanim("anim_water", REANIM_PLAY_ONCE_AND_HOLD, 0, 8.0f);
			}
			break;
		}
		}
		// 三种原版创建函数已经派发过初始化。
		if (type != GRIDITEM_LADDER && type != GRIDITEM_GRAVESTONE && type != GRIDITEM_CRATER)
			GridItemHook::Initialize(item);
		return item;
	}

	static Projectile* CreateProjectile(Board* board, ProjectileType type, int row, int x, int y)
	{
		if (!board->mProjectiles.CanAlloc()) return nullptr;
		int order = Board::MakeRenderOrder(RENDER_LAYER_PROJECTILE, row, 0);
		auto shot = board->AddProjectile(x, y, order, row, type);
		if (!shot) return nullptr;
		if (type < NUM_PROJECTILES)
		{
			if (!shot->mDamageRangeFlags) shot->mDamageRangeFlags = 1;
			if (type == PROJECTILE_ZOMBIE_PEA) shot->mMotionType = MOTION_BACKWARDS;
			if (type == PROJECTILE_FIREBALL && !shot->mAttachmentID)
				shot->ConvertToFireball(board->PixelToGridXKeepOnBoard(x, y));
		}
		return shot;
	}

	static LawnMower* CreateMower(Board* board, LawnMowerType type, int row)
	{
		auto mower = board->mLawnMowers.DataArrayAlloc();
		if (!mower) return nullptr;
		mower->LawnMowerInitialize(row, type);
		// The demo has no CutScene to roll the mower in from its initial position.
		if (mower->mPosX == -160.0f)
		{
			mower->mPosX = -21.0f;
			mower->mPosY = board->GetPosYBasedOnRow(mower->mPosX + 40, row) + 23;
		}
		return mower;
	}
}
