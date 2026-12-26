// Included by ModDataManager.cpp. Cards and projectiles follow the normal image registration path.
namespace ModDataManager
{
	struct DataImage
	{
		std::string mPath;
		Sexy::Image* mImage = nullptr;
		ProjectileType mBase = PROJECTILE_PEA;

		bool Read(const std::string& theValue)
		{
			if (theValue == "pvz:PROJECTILE_PEA") mBase = PROJECTILE_PEA;
			else if (theValue == "pvz:PROJECTILE_SNOWPEA") mBase = PROJECTILE_SNOWPEA;
			else if (theValue == "pvz:PROJECTILE_SPIKE") mBase = PROJECTILE_SPIKE;
			else if (ImagePath(theValue)) mPath = theValue;
			else return false;
			return true;
		}

		Sexy::Image* Get() const
		{
			if (mImage) return mImage;
			if (mBase == PROJECTILE_SNOWPEA) return Sexy::IMAGE_PROJECTILESNOWPEA;
			if (mBase == PROJECTILE_SPIKE) return Sexy::IMAGE_PROJECTILECACTUS;
			return Sexy::IMAGE_PROJECTILEPEA;
		}
	};

	static bool CanDrop(int theType)
	{
		return (theType > COIN_NONE && theType <= COIN_LARGESUN) ||
			theType == COIN_CHOCOLATE || theType > COIN_PRESENT_SURVIVAL_MODE;
	}

	// AddCoin in 1051 immediately dereferences the new object. Check the pool before entering it.
	static bool DropAt(Board* b, int x, int y, CoinType type)
	{
		auto& aCoins = b->mCoins;
		if (!aCoins.CanAlloc() || !aCoins.Reserve(aCoins.mSize + 1)) return false;
		return b->AddCoin(b->GridToPixelX(x, y), b->GridToPixelY(x, y), type, COIN_MOTION_COIN) != nullptr;
	}

	static bool PlaceItem(Board* b, int x, int y, GridItemType type)
	{
		GridItem* aItem = b->mGridItems.DataArrayAlloc();
		if (!aItem) return false;
		aItem->GridItemInitialize(x, y, type);
		return true;
	}

	class DataSpecialSeedCard : public INewSpecialSeedCard
	{
		std::string mId;
		std::string mName;
		std::string mTooltip;
		std::string mTarget;
		ModType mKind = ModType::Coin;
		int mType = -1;
		bool mShow = false;
		NewSpecialSeedCardDefinition mDefinition;

	public:
		DataImage mImage;

		explicit DataSpecialSeedCard(const std::string& theId) : mId(theId) {}
		const char* GetTypeId() override { return mId.c_str(); }
		bool IsShowInSeedPacket() override { return mShow && mType >= 0; }

		bool Read(const Entry& e)
		{
			auto& d = mDefinition;
			auto& v = e.mValue;
			if (e.mKey == "Name")
			{
				mName = v;
				return !v.empty() && v.size() <= 128;
			}
			if (e.mKey == "Tooltip")
			{
				mTooltip = v;
				return v.size() <= 1024;
			}
			if (e.mKey == "Cost") return Number(v, d.mSunMoney, 0, 9990);
			if (e.mKey == "Recharge") return Number(v, d.mRefreshTime, 0, 1000000);
			if (e.mKey == "ShowInSeedPacket") return ModIni::ParseBool(v, mShow);
			if (e.mKey == "Image") return mImage.Read(v);
			if (e.mKey == "OffsetX") return Number(v, d.mImageOffset.x, -256, 256);
			if (e.mKey == "OffsetY") return Number(v, d.mImageOffset.y, -256, 256);
			if (e.mKey == "Scale")
			{
				if (!Number(v, d.mImageScale.x, 0.1f, 5)) return false;
				d.mImageScale.y = d.mImageScale.x;
				return true;
			}
			if (e.mKey != "GridItem" && e.mKey != "Coin") return false;
			if (!mTarget.empty() || !ModTypeManager::ValidName(v.c_str())) return false;
			mKind = e.mKey == "GridItem" ? ModType::GridItem : ModType::Coin;
			mTarget = v;
			return true;
		}

		bool Valid() const { return !mName.empty() && !mTarget.empty(); }

		void Resolve()
		{
			int aType = ModTypeManager::Find(mKind, mTarget.c_str());
			if (mKind == ModType::Coin ? CanDrop(aType) : aType > GRIDITEM_IZOMBIE_BRAIN)
				mType = aType;
			else
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Card %s cannot create %s", mId.c_str(), mTarget.c_str());
		}

		NewSpecialSeedCardDefinition GetCardDef() override
		{
			auto d = mDefinition;
			d.mName = mName.c_str();
			d.mTooltip = mTooltip.c_str();
			d.mImage = mImage.Get();
			return d;
		}

		bool OnPlanting(Board* b, int x, int y) override
		{
			if (mType < 0) return false;
			if (mKind == ModType::Coin) return DropAt(b, x, y, (CoinType)mType);
			GridItem* item = nullptr;
			while (b->mGridItems.IterateNext(item))
				if (!item->mDead && item->mGridX == x && item->mGridY == y && item->mGridItemType == mType) return false;
			return PlaceItem(b, x, y, (GridItemType)mType);
		}
	};
}
