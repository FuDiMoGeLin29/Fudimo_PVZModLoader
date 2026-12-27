#include "ExtendedState.h"
#include "../PVZ/PVZ.h"
#include "FieldTypeSave.h"
#include "NewMessageManager.h"
#include "NewGardenManager.h"
#include "ExtraClassSyncFuncs.h"
#include "TypeSave.h"
#include <algorithm>

namespace FieldTypeSave
{
	// 原版按整块同步这些成员。只为本局用到的新增类型写一份旧编号到稳定名称的字典。
	// 表内序号写入 FLD1，新增字段只能在尾部追加。
	struct Field { ModType mKind; int mFirst; };
	static constexpr Field FIELDS[] = {
		{ ModType::MessageStyle, NewMessageManager::FIRST_STYLE },
		{ ModType::Advice, NUM_ADVICE_TYPES },
		{ ModType::Helm, HELMTYPE_TALLNUT + 1 },
		{ ModType::Shield, SHIELDTYPE_LADDER + 1 },
		{ ModType::MagnetItem, MAGNET_ITEM_PICK_AXE + 1 },
		{ ModType::ProjectileMotion, MOTION_HOMING + 1 },
		{ ModType::CoinMotion, COIN_MOTION_FROM_BOSS + 1 },
		{ ModType::Garden, NewGardenManager::FIRST },
		{ ModType::Reanimation, NUM_REANIMS },
		{ ModType::AttachEffect, EFFECT_OTHER + 1 },
		{ ModType::FilterEffect, NUM_FILTER_EFFECTS },
		{ ModType::DrawVariation, VARIATION_AQUARIUM + 1 },
		{ ModType::ScaryPot, SCARYPOT_SUN + 1 },
		{ ModType::PottedPlantNeed, PLANTNEED_PHONOGRAPH + 1 },
		{ ModType::ZenTool, GRIDITEM_STATE_BRAIN_SQUISHED + 1 }
	};
	using Key = std::pair<int, int>;
	static std::map<Key, int> gTypes;
	static Board* gPending = nullptr;

	template<class F>
	static bool Visit(Board* b, bool reading, F translate)
	{
		translate(1, b->mHelpIndex, ADVICE_NONE);
		if (auto widget = b->mAdvice)
		{
			if (!translate(0, widget->mMessageStyle, MESSAGE_STYLE_OFF))
				widget->mDuration = widget->mDisplayTime = 0;
			translate(0, widget->mMessageStyleNext, MESSAGE_STYLE_OFF);
			translate(8, widget->mReanimType, REANIM_NONE);
		}
		Zombie* zombie = nullptr;
		while (b->mZombies.IterateNext(zombie))
		{
			if (!translate(2, zombie->mHelmType, HELMTYPE_NONE)) zombie->mHelmHealth = zombie->mHelmMaxHealth = 0;
			if (!translate(3, zombie->mShieldType, SHIELDTYPE_NONE)) zombie->mShieldHealth = zombie->mShieldMaxHealth = 0;
		}
		Plant* plant = nullptr;
		while (b->mPlants.IterateNext(plant))
			for (auto& item : plant->mMagnetItems) translate(4, item.mItemType, MAGNET_ITEM_NONE);
		Projectile* shot = nullptr;
		while (b->mProjectiles.IterateNext(shot))
			if (!translate(5, shot->mMotionType, MOTION_STRAIGHT)) shot->mDead = true;
		Coin* coin = nullptr;
		while (b->mCoins.IterateNext(coin))
		{
			translate(6, coin->mCoinMotion, COIN_MOTION_FROM_SKY);
			translate(7, coin->mPottedPlantSpec.mWhichZenGarden, GARDEN_MAIN);
			translate(11, coin->mPottedPlantSpec.mDrawVariation, VARIATION_NORMAL);
			translate(13, coin->mPottedPlantSpec.mPlantNeed, PLANTNEED_NONE);
		}
		GridItem* grid = nullptr;
		while (b->mGridItems.IterateNext(grid))
		{
			if (grid->mGridItemType == GRIDITEM_SCARY_POT) translate(12, grid->mScaryPotType, SCARYPOT_NONE);
			if (grid->mGridItemType == GRIDITEM_ZEN_TOOL && !translate(14, grid->mGridItemState, GRIDITEM_STATE_NORMAL))
				grid->mDead = true;
		}
		auto effects = b->mApp ? b->mApp->mEffectSystem : nullptr;
		if (effects && effects->mAttachmentHolder)
		{
			Attachment* attachment = nullptr;
			while (effects->mAttachmentHolder->mAttachments.IterateNext(attachment))
			{
				if ((unsigned)attachment->mNumEffects > MAX_EFFECTS_PER_ATTACHMENT)
				{
					if (!reading) return false;
					// 即使用户取消读档，原版销毁临时关卡时也会遍历附件。
					attachment->mNumEffects = std::clamp(attachment->mNumEffects, 0, MAX_EFFECTS_PER_ATTACHMENT);
					HasWarning::ConfirmCleanup();
				}
				int kept = 0;
				for (int i = 0; i < attachment->mNumEffects; ++i)
				{
					auto& effect = attachment->mEffectArray[i];
					if (!translate(9, effect.mEffectType, EFFECT_OTHER))
					{
						ExtendedState::Shift(ExtraClassTarget::AttachEffect, attachment->mEffectArray + kept,
							attachment->mNumEffects - i - 1);
						continue;
					}
					if (kept != i) attachment->mEffectArray[kept] = effect;
					++kept;
				}
				attachment->mNumEffects = kept;
			}
		}
		if (effects && effects->mReanimationHolder)
		{
			Reanimation* reanim = nullptr;
			while (effects->mReanimationHolder->mReanimations.IterateNext(reanim))
				translate(10, reanim->mFilterEffect, FILTER_EFFECT_NONE);
		}
		return true;
	}

	bool Sync(SaveGameContext* save, Board* b)
	{
		gTypes.clear();
		gPending = nullptr;
		if (save->mFailed || !b) return false;
		if (save->mReading) NewMessageManager::Begin(b);
		if (!save->mReading)
		{
			auto collect = [](int index, int type, int) {
				auto& f = FIELDS[index];
				if (type >= f.mFirst && ModTypeManager::GetName(f.mKind, type)) gTypes.emplace(Key(index, type), type);
				return true;
			};
			if (!Visit(b, false, collect)) return false;
			if (b == NewMessageManager::gBoard)
				for (auto [id, shown] : NewMessageManager::gDisplayed)
					if (shown) collect(1, id, 0);
		}
		if (!SyncOptionalHeader(save, 0x31444C46, !gTypes.empty()))
		{
			if (save->mReading && !save->mFailed) gPending = b;
			return !save->mFailed;
		}
		int count = (int)gTypes.size();
		save->SyncInt(count);
		if (save->mFailed || count <= 0 || count > (1 << 20)) return false;
		auto iter = gTypes.begin();
		for (int i = 0; i < count; ++i)
		{
			int index = 0, old = 0;
			if (!save->mReading)
			{
				index = iter->first.first;
				old = iter->first.second;
				++iter;
			}
			save->SyncInt(index);
			save->SyncInt(old);
			if (save->mFailed || (unsigned)index >= _countof(FIELDS)) return false;
			auto& f = FIELDS[index];
			int type = old;
			if (old < f.mFirst || !TypeSave::Sync(save, f.mKind, f.mFirst, type) || (type != -1 && type < f.mFirst)) return false;
			if (save->mReading && !gTypes.emplace(Key(index, old), type).second) return false;
			if (f.mKind == ModType::Advice)
			{
				int shown = !save->mReading && b == NewMessageManager::gBoard && NewMessageManager::gDisplayed[old];
				save->SyncInt(shown);
				if (save->mFailed || (unsigned)shown > 1) return false;
				if (save->mReading && shown && type >= 0) NewMessageManager::gDisplayed[type] = true;
			}
		}
		if (save->mReading) gPending = b;
		return !save->mFailed && !HasWarning::Cancelled();
	}

	void Restore(SaveGameContext* save, Board* b)
	{
		if (!save->mReading || save->mFailed || !b || b != gPending) return;
		gPending = nullptr;
		Visit(b, true, [](int index, auto& value, auto fallback) {
			if ((int)value < FIELDS[index].mFirst) return true;
			auto it = gTypes.find({ index, (int)value });
			if (it == gTypes.end())
			{
				// 旧存档没有字典。不能把未登记的附件当作恰好占用这个编号的其他 Mod。
				if (FIELDS[index].mKind != ModType::AttachEffect) return true;
				HasWarning::ConfirmCleanup();
				return false;
			}
			value = it->second < 0 ? fallback : (decltype(fallback))it->second;
			return it->second >= 0;
		});
		if (HasWarning::Cancelled()) save->mFailed = true;
		gTypes.clear();
	}
}
