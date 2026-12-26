// 地形回调只对正在运行的场地生效。大地图使用原始格子值，普通场地使用附加的类型表。
namespace NewTerrainManager
{
	static GridSquareType SquareType(Board* b, MiniGameMap* map, int x, int y)
	{
		return map ? map->Tile(x, y).mGround : *gNative.Square(b, x, y);
	}

	static PlantRowType RowType(Board* b, MiniGameMap* map, int y)
	{
		return map ? map->mRowTypes[y] : *gNative.Row(b, y);
	}

	static bool CanPlant(Board* b, MiniGameMap* map, int x, int y, SeedType seed)
	{
		if (!Enabled() || !b || (map ? !map->Contains(x, y) :
			(unsigned)x >= MAX_GRID_SIZE_X || (unsigned)y >= MAX_GRID_SIZE_Y)) return true;
		if (auto row = gRows.Find(RowType(b, map, y)))
		{
			ModResourceFiles::Scope scope(*row->mMod);
			if (!row->mObject->CanPlantAt(b, x, y, seed)) return false;
		}
		if (auto square = gSquares.Find(SquareType(b, map, x, y)))
		{
			ModResourceFiles::Scope scope(*square->mMod);
			if (!square->mObject->CanPlantAt(b, x, y, seed)) return false;
		}
		return true;
	}

	static MiniGameCell GetCell(Board* b, MiniGameMap* map, int x, int y)
	{
		MiniGameCell cell;
		if (map) map->GetCell(x, y, cell);
		else
		{
			cell.mCol = x;
			cell.mRow = y;
			cell.mX = b->GridToPixelX(x, y);
			cell.mY = b->GridToPixelY(x, y);
			cell.mRightY = x + 1 == MAX_GRID_SIZE_X ? cell.mY : b->GridToPixelY(x + 1, y);
			cell.mWidth = 80;
			auto terrain = ModResourceManager::GetTerrain(b->mBackground);
			cell.mHeight = terrain >= BACKGROUND_3_POOL && terrain <= BACKGROUND_6_BOSS ? 85 : 100;
			cell.mTile.mGround = SquareType(b, map, x, y);
		}
		return cell;
	}

	static void Dispatch(Board* b, MiniGameMap* map, Sexy::Graphics* g = nullptr)
	{
		if (!Enabled() || !b || (!map && b != gNative.mBoard)) return;
		int rows = map ? map->GetRows() : MAX_GRID_SIZE_Y;
		int cols = map ? map->GetColumns() : MAX_GRID_SIZE_X;
		for (int y = 0; y < rows; ++y)
		{
			if (auto row = gRows.Find(RowType(b, map, y)))
			{
				ModResourceFiles::Scope scope(*row->mMod);
				if (g)
				{
					g->PushState();
					row->mObject->Draw(b, GetCell(b, map, 0, y), g);
					g->PopState();
				}
				else row->mObject->Update(b, y);
			}
			if (gSquares.Empty()) continue;
			for (int x = 0; x < cols; ++x)
			{
				auto square = gSquares.Find(SquareType(b, map, x, y));
				if (!square) continue;
				ModResourceFiles::Scope scope(*square->mMod);
				if (g)
				{
					g->PushState();
					square->mObject->Draw(b, GetCell(b, map, x, y), g);
					g->PopState();
				}
				else square->mObject->Update(b, x, y);
			}
		}
	}

	// 非自定义地图沿用 1051 的原始数组。额外块只存被覆盖的格子，缺少 Mod 时可退回原始地形。
	static bool SyncNative(SaveGameContext* save, Board* b)
	{
		if (save->mReading) gNative = { b };
		constexpr int cells = MAX_GRID_SIZE_Y * MAX_GRID_SIZE_X;
		auto current = [&](int i) {
			return i < cells ? (int)*gNative.Square(b, i % MAX_GRID_SIZE_X, i / MAX_GRID_SIZE_X)
							 : (int)*gNative.Row(b, i - cells);
		};
		auto first = [](int i) { return i < cells ? FIRST_SQUARE : FIRST_ROW; };
		int count = 0;
		if (!save->mReading && b && gNative.mBoard == b && Enabled())
			for (int i = 0; i < cells + MAX_GRID_SIZE_Y; ++i)
				if (current(i) >= first(i)) ++count;
		if (!SyncOptionalHeader(save, 0x31525254, count > 0)) return !save->mFailed; // TRR1
		save->SyncInt(count);
		if (save->mFailed || !b || count <= 0 || count > cells + MAX_GRID_SIZE_Y) return false;
		int prev = -1;
		for (int n = 0; n < count; ++n)
		{
			int i = prev + 1;
			if (!save->mReading)
				while (i < cells + MAX_GRID_SIZE_Y && current(i) < first(i)) ++i;
			save->SyncInt(i);
			if (save->mFailed || i <= prev || i >= cells + MAX_GRID_SIZE_Y) return false;
			prev = i;
			int type = save->mReading ? 0 : current(i);
			if (!TypeSave::Sync(save, i < cells ? ModType::GridSquare : ModType::PlantRow, first(i), type)) return false;
			if (!save->mReading || (type < 0 && HasWarning::Cleaning())) continue;
			if (type < first(i)) return false;
			if (i < cells) gNative.mSquares[i % MAX_GRID_SIZE_X][i / MAX_GRID_SIZE_X] = (GridSquareType)type;
			else gNative.mRows[i - cells] = (PlantRowType)type;
		}
		return true;
	}

	static void RestoreNative(Board* board)
	{
		if (!board || board != gNative.mBoard) return;
		for (int y = 0; y < MAX_GRID_SIZE_Y; ++y)
		{
			if (gNative.mRows[y] >= FIRST_ROW) board->mPlantRow[y] = Base(gNative.mRows[y]);
			for (int x = 0; x < MAX_GRID_SIZE_X; ++x)
				if (gNative.mSquares[x][y] >= FIRST_SQUARE)
					board->mGridSquareType[x][y] = Base(gNative.mSquares[x][y]);
		}
	}
}
