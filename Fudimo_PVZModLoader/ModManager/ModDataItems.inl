// 本文件由 ModDataManager.cpp 包含。动画按稳定名称查找，定义表在所有 Mod 注册后才建立。
namespace ModDataManager
{
	static bool Number(const std::string& theText, int& theValue, int theMin, int theMax)
	{
		return ModIni::ParseInt(theText, theValue) && theValue >= theMin && theValue <= theMax;
	}

	static bool Number(const std::string& theText, float& theValue, float theMin, float theMax)
	{
		return ModIni::ParseFloat(theText, theValue) && theValue >= theMin && theValue <= theMax;
	}

	struct DataAnimation
	{
		std::string mName;
		std::string mTrack;
		float mScale;
		float mRate;

		DataAnimation(float theScale, float theRate) : mScale(theScale), mRate(theRate) {}

		bool Read(const Entry& e)
		{
			if (e.mKey == "Animation")
			{
				mName = e.mValue;
				return ModTypeManager::ValidName(mName.c_str());
			}
			if (e.mKey == "Track")
			{
				mTrack = e.mValue;
				return !mTrack.empty() && mTrack.size() <= 128;
			}
			if (e.mKey == "Scale") return Number(e.mValue, mScale, 0.1f, 5.0f);
			if (e.mKey == "AnimRate") return Number(e.mValue, mRate, 0.0f, 240.0f);
			return false;
		}

		ReanimationType Type(ReanimationType theDefault) const
		{
			if (mName.empty()) return theDefault;
			int aType = ModTypeManager::Find(ModType::Reanimation, mName.c_str());
			if (aType >= 0) return (ReanimationType)aType;
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Unknown animation %s, using default", mName.c_str());
			return theDefault;
		}
		const char* Track() const { return mTrack.empty() ? nullptr : mTrack.c_str(); }
	};

	class DataCoin : public INewCoin
	{
		std::string mId;
		CoinDefinition mDef;
		DataAnimation mAnim{ 1, 12 };
		int mSun = 0;
		int mCoins = 0;
	public:
		explicit DataCoin(const std::string& theId) : mId(theId) { mDef.mDisappearTime = 750; }
		const char* GetTypeId() override { return mId.c_str(); }
		bool Read(const Entry& e)
		{
			if (e.mKey == "Sun") return Number(e.mValue, mSun, 1, 9990);
			if (e.mKey == "Coins") return Number(e.mValue, mCoins, 1, 99999);
			if (e.mKey == "Width") return Number(e.mValue, mDef.mWidth, 1, 800);
			if (e.mKey == "Height") return Number(e.mValue, mDef.mHeight, 1, 600);
			if (e.mKey == "DisappearTime") return Number(e.mValue, mDef.mDisappearTime, 0, 1000000);
			return mAnim.Read(e);
		}
		bool Valid() const { return (mSun > 0) != (mCoins > 0); }

		CoinDefinition GetCoinDefinition() override
		{
			auto d = mDef;
			d.mReanimationType = mAnim.Type(mSun ? REANIM_SUN : REANIM_COIN_GOLD);
			d.mAnimTrack = mAnim.Track();
			d.mAnimRate = mAnim.mRate;
			d.mScale = mAnim.mScale;
			return d;
		}
		void Collect(Coin* theCoin, IExtraClass*) override
		{
			theCoin->mRenderOrder = RENDER_LAYER_ABOVE_UI + 2;
			if (mCoins && theCoin->mBoard) theCoin->mBoard->ShowCoinBank();
		}
		void GetCollectTarget(Coin*, IExtraClass*, float& x, float& y) override
		{
			x = mSun ? 15.0f : 39.0f;
			y = mSun ? 0.0f : 558.0f;
		}
		void ScoreCoin(Coin* theCoin, IExtraClass*) override
		{
			Board* b = theCoin->mBoard;
			if (mSun)
			{
				if (b) b->AddSunMoney(mSun);
				return;
			}
			if (!theCoin->mApp || !theCoin->mApp->mPlayerInfo) return;
			theCoin->mApp->mPlayerInfo->AddCoins(mCoins);
			if (b) b->mCoinsCollected = (std::min)(b->mCoinsCollected, INT_MAX - mCoins) + mCoins;
		}
	};

	class DataGridItem : public INewGridItem
	{
		std::string mId;
		GridItemDefinition mDef;
		DataAnimation mAnim{ 1, 12 };
	public:
		bool mBlocksPlanting = false;
		explicit DataGridItem(const std::string& theId) : mId(theId) {}
		const char* GetTypeId() override { return mId.c_str(); }
		bool Read(const Entry& e)
		{
			if (e.mKey == "LifeTime") return Number(e.mValue, mDef.mLifeTime, 0, 1000000);
			if (e.mKey == "OffsetX") return Number(e.mValue, mDef.mOffsetX, -4096, 4096);
			if (e.mKey == "OffsetY") return Number(e.mValue, mDef.mOffsetY, -4096, 4096);
			if (e.mKey == "BlocksPlanting") return ModIni::ParseBool(e.mValue, mBlocksPlanting);
			return mAnim.Read(e);
		}
		bool Valid() const { return !mAnim.mName.empty(); }

		GridItemDefinition GetGridItemDefinition() override
		{
			auto d = mDef;
			d.mReanimationType = mAnim.Type(REANIM_PORTAL_CIRCLE);
			d.mAnimTrack = mAnim.Track();
			d.mAnimRate = mAnim.mRate;
			d.mScale = mAnim.mScale;
			return d;
		}
	};

	class DataLawnMower : public INewLawnMower
	{
		std::string mId;
		LawnMowerDefinition mDef;
		DataAnimation mAnim{ 0.85f, 70 };
		std::string mStartTrack;
	public:
		explicit DataLawnMower(const std::string& theId) : mId(theId) {}
		const char* GetTypeId() override { return mId.c_str(); }
		bool Read(const Entry& e)
		{
			const auto& v = e.mValue;
			if (e.mKey == "Speed") return Number(v, mDef.mSpeed, 0.1f, 40.0f);
			if (e.mKey == "Altitude") return Number(v, mDef.mAltitude, -600, 600);
			if (e.mKey == "AutoTrigger") return ModIni::ParseBool(v, mDef.mAutoTrigger);
			if (e.mKey == "StartTrack")
			{
				mStartTrack = v;
				return !v.empty() && v.size() <= 128;
			}
			if (e.mKey == "AttackRect")
			{
				auto aList = Split(v);
				int x, y, w, h;
				if (aList.size() != 4 || !Number(aList[0], x, -800, 800) || !Number(aList[1], y, -600, 600) ||
					!Number(aList[2], w, 1, 800) || !Number(aList[3], h, 1, 600)) return false;
				mDef.mAttackRect = Sexy::Rect(x, y, w, h);
				return true;
			}
			return mAnim.Read(e);
		}
		bool Valid() const { return true; }
		LawnMowerDefinition GetLawnMowerDefinition() override
		{
			auto d = mDef;
			d.mReanimationType = mAnim.Type(REANIM_NONE);
			d.mIdleTrack = mAnim.Track();
			d.mStartTrack = mStartTrack.empty() ? nullptr : mStartTrack.c_str();
			d.mAnimRate = mAnim.mRate;
			d.mScale = mAnim.mScale;
			return d;
		}
	};
}
