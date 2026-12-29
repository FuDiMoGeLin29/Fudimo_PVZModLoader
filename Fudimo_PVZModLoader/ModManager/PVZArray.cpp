#include "../ModInterface/Internal/PVZArray.h"
#include "../PVZ/PVZ.h"
#include "../PVZ/SexyAppFramework/DSoundManager.h"
#include "../PVZ/TodLib/TodFoley.h"
#include "MiniGameManager.h"
#include "MiniGameMap.h"
#include "ReanimatorCacheHook.h"
#include "LoadImageHook.h"
#include "../PVZ/SexyAppFramework/MemoryImage.h"
#include "NewZombieManager.h"
#include "SeedChooserScreenHook.h"
#include "SeedBankPages.h"
#include "ChallengeHook.h"
#include "ModManager.h"
#include "NewStoreManager.h"
#include "NewMessageManager.h"
#include "FudimoIModResource.h"
#include "ModSoundManager.h"
#include <cstddef>

namespace PVZArray
{
	// Mod 传入数组成员的地址。加载器仍使用原生布局，不会递归进入 Mod 的 operator[]。
	template<class T>
	static T* Owner(const void* field, size_t offset)
	{
		return reinterpret_cast<T*>((uintptr_t)field - offset);
	}

	static_assert(offsetof(Board, mGridSquareType) == 0x168 && offsetof(Board, mGridCelLook) == 0x240);
	static_assert(offsetof(Board, mGridCelOffset) == 0x318 && offsetof(Board, mGridCelFog) == 0x4C8);
	static_assert(offsetof(Board, mPlantRow) == 0x5D8 && offsetof(Board, mRowPickingArray) == 0x654);
	static_assert(offsetof(Board, mFwooshID) == 0x5624 && offsetof(Board, mZombieAllowed) == 0x54D4);

	static void* Cell(Board* board, Member member, int x, int y, const int* value)
	{
		auto map = MiniGameManager::GetBoardMap(board);
		int cols = map ? map->GetColumns() : MAX_GRID_SIZE_X;
		int rows = map ? map->GetRows() : MAX_GRID_SIZE_Y;
		bool fog = member == Member::GridCelFog;
		if (x >= cols || y >= rows + fog) return nullptr;
		switch (member)
		{
		case Member::GridSquareType:
			if (!map) return NewTerrainManager::gNative.Square(board, x, y, value);
			if (value)
			{
				auto tile = map->Tile(x, y);
				tile.mGround = (GridSquareType)*value;
				if (!map->SetTile(x, y, tile)) return nullptr;
			}
			return &map->GroundSlot(x, y);

		case Member::GridCelLook:
			return map ? &map->Look(board, x, y) : &board->mGridCelLook[x][y];
		case Member::GridCelOffset:
			return map ? &map->Offset(board, x, y) : &board->mGridCelOffset[x][y];
		case Member::GridCelFog:
			return map ? &map->Fog(board, x, y) : &board->mGridCelFog[x][y];
		default:
			return nullptr;
		}
	}

	static void* Row(Board* board, Member member, int row, int index, const int* value)
	{
		auto map = MiniGameManager::GetBoardMap(board);
		if (row >= (map ? map->GetRows() : MAX_GRID_SIZE_Y)) return nullptr;
		bool native = row < MAX_GRID_SIZE_Y;
		switch (member)
		{
		case Member::PlantRow:
			if (!map) return NewTerrainManager::gNative.Row(board, row, value);
			if (value && !map->SetRow(row, (PlantRowType)*value)) return nullptr;
			return &map->mRowTypes[row];
		case Member::WaveRowGotLawnMowered:
			return native ? &board->mWaveRowGotLawnMowered[row] : &map->mMowered[row];
		case Member::IceMinX:
			return native ? &board->mIceMinX[row] : &map->IceMinX(row);
		case Member::IceTimer:
			return native ? &board->mIceTimer[row] : &map->IceTimer(row);
		case Member::IceParticleID:
			if (native) return &board->mIceParticleID[row];
			map->mHasRowFields = true;
			return &map->IceParticle(row);
		case Member::RowPickingArray:
			if (!map) return &board->mRowPickingArray[row];
			map->mHasRowFields = true;
			return &map->mPicks[row];
		case Member::FwooshID:
			if (index >= _countof(Board::mFwooshID[0])) return nullptr;
			return native ? &board->mFwooshID[row][index] : &map->mFwoosh[row * 12 + index];
		default:
			return nullptr;
		}
	}

	static void* Allowed(Board* board, int type, const int* value)
	{
		constexpr int count = _countof(Board::mZombieAllowed);
		if (type < count)
		{
			if (value) board->mZombieAllowed[type] = *value != 0;
			return &board->mZombieAllowed[type];
		}
		auto& extra = NewZombieManager::GetExtraZombieAllowed(board);
		if ((size_t)(type - count) >= extra.size()) return nullptr;
		if (value) extra[type - count] = *value != 0;
		return &extra[type - count];
	}

	template<class T, size_t N>
	static T* Source(const void* field, size_t offset, int id, T (Sexy::DSoundManager::*)[N])
	{
		static_assert(N == 256);
		auto manager = Owner<Sexy::DSoundManager>(field, offset);
		auto page = static_cast<unsigned char*>(ModSoundManager::GetSourcePage(manager, id));
		return page ? reinterpret_cast<T*>(page + offset) + id % N : nullptr;
	}

	extern "C" MODLOADOR_API void* ResolvePVZArray(const void* field, Member member, int i, int j, const int* value)
	{
		if (!field || i < 0 || j < 0) return nullptr;
		static constexpr size_t offsets[] = {
			offsetof(Board, mGridSquareType), offsetof(Board, mGridCelLook), offsetof(Board, mGridCelOffset),
			offsetof(Board, mGridCelFog), offsetof(Board, mPlantRow), offsetof(Board, mWaveRowGotLawnMowered),
			offsetof(Board, mIceMinX), offsetof(Board, mIceTimer), offsetof(Board, mIceParticleID),
			offsetof(Board, mRowPickingArray), offsetof(Board, mFwooshID), offsetof(Board, mZombieAllowed)
		};
		static_assert(_countof(offsets) == (int)Member::ZombieAllowed + 1);
		if ((unsigned)member < _countof(offsets))
		{
			auto board = Owner<Board>(field, offsets[(int)member]);
			if (member <= Member::GridCelFog) return Cell(board, member, i, j, value);
			if (member == Member::ZombieAllowed) return Allowed(board, i, value);
			return Row(board, member, i, j, value);
		}

		using Sexy::DSoundManager;
		switch (member)
		{
		case Member::ZombieAllowedLevels:
			return NewZombieManager::GetAllowedLevels(i);
		case Member::ZombieTypeCount:
			return NewZombieManager::GetPickerCount(Owner<ZombiePicker>(field, offsetof(ZombiePicker, mZombieTypeCount)), i, false);
		case Member::AllWavesZombieTypeCount:
			return NewZombieManager::GetPickerCount(Owner<ZombiePicker>(field, offsetof(ZombiePicker, mAllWavesZombieTypeCount)), i, true);
		case Member::SeedPackets:
			return SeedBankPages::Packet(Owner<SeedBank>(field, offsetof(SeedBank, mSeedPackets)), i);
		case Member::ChosenSeeds:
		{
			auto screen = Owner<SeedChooserScreen>(field, offsetof(SeedChooserScreen, mChosenSeeds));
			if (i < NUM_SEED_TYPES) return &screen->mChosenSeeds[i];
			if (i >= SeedChooserScreenHook::GetSeedCount() || !screen->mApp ||
				screen->mApp->mSeedChooserScreen != screen) return nullptr;
			return reinterpret_cast<ChosenSeed*>(screen + 1) + (i - NUM_SEED_TYPES);
		}

		case Member::HelpDisplayed:
		{
			auto playerBoard = Owner<Board>(field, offsetof(Board, mHelpDisplayed));
			auto displayed = NewMessageManager::Displayed(playerBoard, i);
			if (value && displayed) *displayed = *value != 0;
			return displayed;
		}
		case Member::Purchases:
		{
			auto player = Owner<PlayerInfo>(field, offsetof(PlayerInfo, mPurchases));
			auto count = NewStoreManager::PurchaseCount(player, i);
			if (count && value) *count = *value;
			return count;
		}
		case Member::ChallengeRecords:
		{
			auto player = Owner<PlayerInfo>(field, offsetof(PlayerInfo, mChallengeRecords));
			if (i >= NUM_CHALLENGE_MODES)
				return MiniGameManager::GameRecord(player, i - NUM_CHALLENGE_MODES, value);
			if (value) player->mChallengeRecords[i] = *value;
			return &player->mChallengeRecords[i];
		}
		case Member::ChallengePages:
		{
			auto screen = Owner<ChallengeScreen>(field, offsetof(ChallengeScreen, mPageButton));
			return ChallengeHook::GetPageButton(screen, i);
		}
		case Member::ChallengeButtons:
		{
			auto screen = Owner<ChallengeScreen>(field, offsetof(ChallengeScreen, mChallengeButtons));
			if (i >= NUM_CHALLENGE_MODES) i = ChallengeHook::GetModButtonIndex(screen, i - NUM_CHALLENGE_MODES);
			return (unsigned)i < NUM_CHALLENGE_MODES ? &screen->mChallengeButtons[i] : nullptr;
		}
		case Member::ImagePixels:
			if (LoadImageHook::mShareImages)
				LoadImageHook::mPixels.Touch(Owner<Sexy::MemoryImage>(field, offsetof(Sexy::MemoryImage, mBits)), true);
			return const_cast<void*>(field);
		case Member::PlantImages:
			return ReanimatorCacheHook::GetModImage(Owner<ReanimatorCache>(field, offsetof(ReanimatorCache, mPlantImages)), member, i);
		case Member::LawnMowerImages:
			return ReanimatorCacheHook::GetModImage(Owner<ReanimatorCache>(field, offsetof(ReanimatorCache, mLawnMowers)), member, i);
		case Member::ZombieImages:
			return ReanimatorCacheHook::GetModImage(Owner<ReanimatorCache>(field, offsetof(ReanimatorCache, mZombieImages)), member, i);
		case Member::FoleyTypeData:
		{
			auto foley = Owner<TodFoley>(field, offsetof(TodFoley, mFoleyTypeData));
			if (i < MAX_FOLEY_TYPES) return &foley->mFoleyTypeData[i];
			auto audio = gModManager ? gModManager->getIModResource() : nullptr;
			if (!audio || i >= audio->GetFoleyCapacity(foley)) return nullptr;
			return reinterpret_cast<FoleyTypeData*>(const_cast<void*>(field)) + i;
		}
		case Member::SourceSounds:
			return Source(field, offsetof(DSoundManager, mSourceSounds), i, &DSoundManager::mSourceSounds);
		case Member::SourceFileNames:
			return Source(field, offsetof(DSoundManager, mSourceFileNames), i, &DSoundManager::mSourceFileNames);
		case Member::SourceDataSizes:
			return Source(field, offsetof(DSoundManager, mSourceDataSizes), i, &DSoundManager::mSourceDataSizes);
		case Member::BaseVolumes:
			return Source(field, offsetof(DSoundManager, mBaseVolumes), i, &DSoundManager::mBaseVolumes);
		case Member::BasePans:
			return Source(field, offsetof(DSoundManager, mBasePans), i, &DSoundManager::mBasePans);
		default:
			return nullptr;
		}
	}
}
