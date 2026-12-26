// 本文件由 ModDataManager.cpp 包含。先收集各项，等尺寸、地形都明确后再生成 LawnMapDefinition。
namespace ModDataManager
{
	// 数据文件可以用几行声明数万格，多个关卡还各自复制一份背景地图。
	// 在展开之前累计这些数组的大小，防止 32 位进程因重复声明大地图耗尽地址空间。
	static constexpr size_t MAX_PACK_MAP_BYTES = 128u << 20;
	static size_t gPackMapBytes = 0;

	class DataMap
	{
		bool mDefined = false;
		LawnMapDefinition mMap;
		std::vector<int> mWidths, mHeights, mElevation;
		std::vector<PlantRowType> mRows;
		std::map<std::pair<int, int>, MiniGameTile> mChanges;
		std::vector<MiniGameTile> mTiles;

		static bool ReadList(const std::string& theValue, std::vector<int>& theList)
		{
			for (const auto& s : Split(theValue))
			{
				int n;
				if (!ModIni::ParseInt(s, n)) return false;
				theList.push_back(n);
			}
			return true;
		}

		bool Tile(const std::string& thePosition, const std::string& theValue)
		{
			// 与 C++ 的下标相同，从 0 开始。Map.Tile.列.行=地面,左端高度,右端高度差,可种植,自定义编号
			auto dot = thePosition.find('.');
			int x, y;
			if (dot == std::string::npos || !ModIni::ParseInt(thePosition.substr(0, dot), x) ||
				!ModIni::ParseInt(thePosition.substr(dot + 1), y) || x < 0 || y < 0) return false;
			auto aList = Split(theValue);
			if (aList.size() > 5) return false;
			MiniGameTile t;
			if (aList[0] == "Grass") t.mGround = GRIDSQUARE_GRASS;
			else if (aList[0] == "Pool") t.mGround = GRIDSQUARE_POOL;
			else if (aList[0] == "Dirt") t.mGround = GRIDSQUARE_DIRT;
			else if (aList[0] == "HighGround") t.mGround = GRIDSQUARE_HIGH_GROUND;
			else return false;
			if (aList.size() >= 2 && !ModIni::ParseInt(aList[1], t.mGroundHeight)) return false;
			if (aList.size() >= 3 && !ModIni::ParseInt(aList[2], t.mSlopeHeight)) return false;
			if (aList.size() >= 4 && !ModIni::ParseBool(aList[3], t.mCanPlant)) return false;
			if (aList.size() >= 5 && !ModIni::ParseInt(aList[4], t.mType)) return false;
			return mChanges.emplace(std::make_pair(x, y), t).second;
		}
	public:
		bool Read(const Entry& e)
		{
			mDefined = true;
			auto k = e.mKey.substr(4);
			if (k.starts_with("Tile.")) return Tile(k.substr(5), e.mValue);
			if (k == "ColumnWidths") return ReadList(e.mValue, mWidths);
			if (k == "RowHeights") return ReadList(e.mValue, mHeights);
			if (k == "Elevation") return ReadList(e.mValue, mElevation);
			if (k == "PlantRows")
			{
				for (const auto& s : Split(e.mValue))
				{
					if (s == "Normal") mRows.push_back(PLANTROW_NORMAL);
					else if (s == "Pool") mRows.push_back(PLANTROW_POOL);
					else if (s == "Dirt") mRows.push_back(PLANTROW_DIRT);
					else if (s == "HighGround") mRows.push_back(PLANTROW_HIGH_GROUND);
					else return false;
				}
				return true;
			}
			static const std::map<std::string, int LawnMapDefinition::*> aFields = {
				{ "Columns", &LawnMapDefinition::mColumns }, { "Rows", &LawnMapDefinition::mRows },
				{ "ViewX", &LawnMapDefinition::mViewX }, { "ViewY", &LawnMapDefinition::mViewY },
				{ "ViewWidth", &LawnMapDefinition::mViewWidth }, { "ViewHeight", &LawnMapDefinition::mViewHeight },
				{ "CameraX", &LawnMapDefinition::mCameraX }, { "CameraY", &LawnMapDefinition::mCameraY },
				{ "ScrollStep", &LawnMapDefinition::mScrollStep }, { "Version", &LawnMapDefinition::mVersion }
			};
			auto it = aFields.find(k);
			return it != aFields.end() && ModIni::ParseInt(e.mValue, mMap.*it->second);
		}

		bool Valid() const
		{
			if (!mDefined) return true;
			int w = mMap.mColumns, h = mMap.mRows;
			if (w < 1 || h < 1 || h > 65536 / w ||
				(!mWidths.empty() && (int)mWidths.size() != w) || (!mHeights.empty() && (int)mHeights.size() != h) ||
				(!mRows.empty() && (int)mRows.size() != h) || (!mElevation.empty() && (int)mElevation.size() != w + 1))
				return false;
			for (const auto& [pos, tile] : mChanges)
				if (pos.first >= w || pos.second >= h) return false;
			return true;
		}

		void Size(int theBackground, int& w, int& h) const
		{
			if (mDefined)
			{
				w = mMap.mColumns;
				h = mMap.mRows;
			}
			else if (auto map = ModResourceManager::GetBackgroundMap(theBackground))
			{
				w = map->GetColumns();
				h = map->GetRows();
			}
			else
			{
				auto terrain = ModResourceManager::GetTerrain(theBackground);
				w = MAX_GRID_SIZE_X;
				h = terrain == BACKGROUND_3_POOL || terrain == BACKGROUND_4_FOG ? 6 : 5;
			}
		}

		size_t Storage(int theBackground = -1) const
		{
			if (!mDefined && !ModResourceManager::GetBackgroundMap(theBackground)) return 0;
			int w, h;
			Size(theBackground, w, h);
			// MiniGameMap::Build 的常驻格子、列坐标、坡度、行状态、冰道和每行的 12 个辣椒动画槽。
			constexpr size_t aRowSize = sizeof(PlantRowType) + sizeof(TodSmoothArray) +
				12 * sizeof(ReanimationID) + 5 * sizeof(int);
			return sizeof(MiniGameTile) * w * h + 2 * sizeof(int) * (w + 1) + aRowSize * h + sizeof(int);
		}

		void ReleaseTiles()
		{
			// 注册器已经复制了展开的格子。保留稀疏定义，后续再次请求时可以重建。
			std::vector<MiniGameTile>().swap(mTiles);
		}

		bool Get(LawnMapDefinition& d, BackgroundType theTerrain)
		{
			if (!mDefined) return false;
			d = mMap;
			if (!mWidths.empty()) d.mColumnWidths = mWidths.data();
			if (!mHeights.empty()) d.mRowHeights = mHeights.data();
			if (!mRows.empty()) d.mPlantRows = mRows.data();
			if (!mElevation.empty()) d.mElevation = mElevation.data();
			if (!mChanges.empty())
			{
				mTiles.resize(d.mColumns * d.mRows);
				for (int y = 0; y < d.mRows; ++y)
				{
					auto row = MiniGameMap::RowForMap(d, theTerrain, y);
					for (int x = 0; x < d.mColumns; ++x)
						mTiles[y * d.mColumns + x].mGround = MiniGameMap::GroundForRow(row);
				}
				for (const auto& [pos, tile] : mChanges) mTiles[pos.second * d.mColumns + pos.first] = tile;
				d.mTiles = mTiles.data();
			}
			return true;
		}
	};

	// 数据文件只接受相对资源名。调用与 DLL 相同的注册器，沿用 pak 和文件夹的查找顺序。
	static bool ImagePath(const std::string& thePath)
	{
		if (!ModResourceFiles::IsRelative(thePath.c_str()) || thePath.size() >= MAX_PATH) return false;
		// 按宽字符检查分隔符，避免将双字节汉字中的 0x5C 当成反斜杠。
		wchar_t path[MAX_PATH];
		if (!MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, thePath.c_str(), -1, path, MAX_PATH)) return false;
		std::wstring s(path);
		if (s.find_first_of(L"*?\"<>|") != std::wstring::npos) return false;
		for (size_t start = 0;;)
		{
			auto end = s.find_first_of(L"/\\", start);
			auto part = s.substr(start, end - start);
			if (part.empty() || part.back() == L'.' || part.back() == L' ') return false;
			if (end == std::wstring::npos) break;
			start = end + 1;
		}
		return true;
	}

	class DataBackground : public INewBackground
	{
		std::string mId;
		BackgroundSettings mSettings;
		DataMap mMap;
		int mOffsetX = -220;
		int mOffsetY = 0;
	public:
		std::string mPath;
		Sexy::Image* mImage = nullptr;
		explicit DataBackground(const std::string& theId) : mId(theId) {}
		const char* GetTypeId() override { return mId.c_str(); }
		Sexy::Image* GetImage() override { return mImage; }
		int GetOffsetX() override { return mOffsetX; }
		int GetOffsetY() override { return mOffsetY; }
		void GetBackgroundSettings(BackgroundSettings& s) override { s = mSettings; }
		bool GetMapDefinition(LawnMapDefinition& d) override { return mMap.Get(d, mSettings.mTerrain); }
		bool Valid() const { return mMap.Valid(); }
		size_t Storage() const { return mMap.Storage(); }
		void ReleaseTiles() { mMap.ReleaseTiles(); }

		bool Read(const Entry& e)
		{
			const auto& v = e.mValue;
			const auto& k = e.mKey;
			if (k.starts_with("Map.")) return mMap.Read(e);
			if (k == "Terrain")
			{
				static const std::map<std::string, BackgroundType> aTerrains = {
					{ "pvz:BACKGROUND_1_DAY", BACKGROUND_1_DAY }, { "pvz:BACKGROUND_2_NIGHT", BACKGROUND_2_NIGHT },
					{ "pvz:BACKGROUND_3_POOL", BACKGROUND_3_POOL }, { "pvz:BACKGROUND_4_FOG", BACKGROUND_4_FOG },
					{ "pvz:BACKGROUND_5_ROOF", BACKGROUND_5_ROOF }, { "pvz:BACKGROUND_6_BOSS", BACKGROUND_6_BOSS },
					{ "Custom", BACKGROUND_CUSTOM }
				};
				auto it = aTerrains.find(v);
				if (it == aTerrains.end()) return false;
				mSettings.mTerrain = it->second;
				return true;
			}
			if (k == "Image")
			{
				if (!ImagePath(v)) return false;
				mPath = v;
				return true;
			}
			if (k == "OffsetX") return ModIni::ParseInt(v, mOffsetX) && mOffsetX >= -65536 && mOffsetX <= 65536;
			if (k == "OffsetY") return ModIni::ParseInt(v, mOffsetY) && mOffsetY >= -65536 && mOffsetY <= 65536;
			if (k == "Night") return ModIni::ParseBool(v, mSettings.mIsNight);
			if (k == "Roof") return ModIni::ParseBool(v, mSettings.mHasRoof);
			if (k == "GraveStones" || k == "Fog" || k == "SuperMowerMode" || k == "NoSun" || k == "NoMowers")
			{
				bool value;
				if (!ModIni::ParseBool(v, value)) return false;
				if (k == "GraveStones") mSettings.mGraveStones = value;
				else if (k == "Fog") mSettings.mFog = value;
				else if (k == "SuperMowerMode") mSettings.mSuperMowerMode = value;
				else if (value) mSettings.mFlags |= k == "NoSun" ? MINIGAME_NO_SUN : MINIGAME_NO_MOWERS;
				return true;
			}
			static const std::map<std::string, int BackgroundSettings::*> aFields = {
				{ "StartingSun", &BackgroundSettings::mStartingSun }, { "SunCountDown", &BackgroundSettings::mSunCountDown },
				{ "MusicTune", &BackgroundSettings::mMusicTune }, { "FogBlownCountDown", &BackgroundSettings::mFogBlownCountDown },
				{ "RiseFromGraveCounter", &BackgroundSettings::mRiseFromGraveCounter }
			};
			auto it = aFields.find(k);
			int n;
			if (it == aFields.end() || !ModIni::ParseInt(v, n) || n < 0 || n > 10000000) return false;
			mSettings.*it->second = n;
			return true;
		}
	};
}
