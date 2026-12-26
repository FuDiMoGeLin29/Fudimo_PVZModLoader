#pragma once
#include "NewTypeTable.h"
#include "../ModInterface/INewGridSquare.h"
#include "../ModInterface/INewPlantRow.h"
#include "../ModInterface/INewPlantingReason.h"

namespace NewTerrainManager
{
	constexpr int FIRST_SQUARE = GRIDSQUARE_HIGH_GROUND + 1;
	constexpr int FIRST_ROW = PLANTROW_HIGH_GROUND + 1;
	inline NewTypeTable<INewGridSquare, ModType::GridSquare, FIRST_SQUARE> gSquares;
	inline NewTypeTable<INewPlantRow, ModType::PlantRow, FIRST_ROW> gRows;
	inline std::vector<GridSquareType> gSquareBases;
	inline std::vector<PlantRowType> gRowBases;
	constexpr int FIRST_REASON = PLANTING_NEEDS_SLEEPING + 1;
	inline NewTypeTable<INewPlantingReason, ModType::PlantingReason, FIRST_REASON> gReasons;

	inline PlantingReason Register(INewPlantingReason* reason, ModInformation* mod)
	{
		return (PlantingReason)gReasons.Register(mod, reason);
	}

	inline PlantingReason CheckPlanting(Board* b, int x, int y, SeedType seed)
	{
		// 允许回调查询 Board::CanPlantAt，不重复调用自身。
		static thread_local bool checking;
		if (!b || checking || gReasons.Empty()) return PLANTING_OK;
		checking = true;
		struct Guard { ~Guard() { checking = false; } } guard;
		int type = FIRST_REASON;
		for (auto& e : gReasons.mEntries)
		{
			ModResourceFiles::Scope scope(*e.mMod);
			if (e.mObject->IsBlocked(b, x, y, seed)) return (PlantingReason)type;
			++type;
		}
		return PLANTING_OK;
	}

	inline bool Reject(PlantingReason reason, Board* b, int x, int y, SeedType seed)
	{
		auto e = gReasons.Find(reason);
		if (!e) return false;
		ModResourceFiles::Scope scope(*e->mMod);
		e->mObject->OnRejected(b, x, y, seed);
		return true;
	}

	inline GridSquareType Register(INewGridSquare* square, ModInformation* mod)
	{
		if (!mod || !square || square->GetVTableVersion() != 1) return (GridSquareType)-1;
		ModResourceFiles::Scope scope(*mod);
		GridSquareType base = square->GetBaseType();
		if ((unsigned)base >= FIRST_SQUARE) return (GridSquareType)-1;
		int type = gSquares.Register(mod, square);
		if (type >= 0) gSquareBases.push_back(base);
		return (GridSquareType)type;
	}

	inline PlantRowType Register(INewPlantRow* row, ModInformation* mod)
	{
		if (!mod || !row || row->GetVTableVersion() != 1) return (PlantRowType)-1;
		ModResourceFiles::Scope scope(*mod);
		PlantRowType base = row->GetBaseType();
		if ((unsigned)base >= FIRST_ROW) return (PlantRowType)-1;
		int type = gRows.Register(mod, row);
		if (type >= 0) gRowBases.push_back(base);
		return (PlantRowType)type;
	}

	inline bool Enabled() { return !gSquares.Empty() || !gRows.Empty(); }

	inline const GridSquareType& Base(const GridSquareType& type)
	{
		auto i = (unsigned)type - FIRST_SQUARE;
		return i < gSquareBases.size() ? gSquareBases[i] : type;
	}

	inline PlantRowType Base(PlantRowType type)
	{
		auto i = (unsigned)type - FIRST_ROW;
		return i < gRowBases.size() ? gRowBases[i] : type;
	}

	// 原版关卡保留 9×6 数组，给原生指令写入基础类型。Mod 下标与回调读取这里的真实编号。
	struct BoardTerrain
	{
		Board* mBoard = nullptr;
		GridSquareType mSquares[MAX_GRID_SIZE_X][MAX_GRID_SIZE_Y] = {};
		PlantRowType mRows[MAX_GRID_SIZE_Y] = {};

		GridSquareType* Square(Board* board, int x, int y, const int* value = nullptr)
		{
			auto& ground = board->mGridSquareType[x][y];
			auto& type = mSquares[x][y];
			if (value)
			{
				if ((unsigned)*value >= (unsigned)gSquares.Size() || (board != mBoard && *value >= FIRST_SQUARE))
					return nullptr;
				if (board == mBoard) type = (GridSquareType)*value;
				ground = Base((GridSquareType)*value);
			}
			if (board == mBoard && type >= FIRST_SQUARE && Base(type) == ground) return &type;
			return &ground;
		}

		PlantRowType* Row(Board* board, int y, const int* value = nullptr)
		{
			auto& row = board->mPlantRow[y];
			auto& type = mRows[y];
			if (value)
			{
				if ((unsigned)*value >= (unsigned)gRows.Size() || (board != mBoard && *value >= FIRST_ROW))
					return nullptr;
				if (board == mBoard) type = (PlantRowType)*value;
				row = Base((PlantRowType)*value);
			}
			if (board == mBoard && type >= FIRST_ROW && Base(type) == row) return &type;
			return &row;
		}
	};

	inline BoardTerrain gNative;
}
