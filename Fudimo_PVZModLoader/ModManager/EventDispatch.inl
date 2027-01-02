// Included by ModEventManager.cpp, inside ModEventManager.
struct Subscription
{
	ModEventToken mToken;
	ModInformation* mOwner;
	IModEventListener* mListener;
	ModEventSubscription mSettings;
	std::string mName;
	ModEventStatistics mStats{};
};

static std::list<Subscription> gSubscriptions[(int)ModEventKind::Count];
static ModEventToken gLastToken = 0;
static thread_local Dispatch* gCurrent = nullptr;
static bool gNeedsRemoval = false;
static bool gShuttingDown = false;

static bool OnDispatchThread()
{
	DWORD id = gGameThread.load();
	return id ? id == GetCurrentThreadId() : gModManager && gModManager->IsMainThread() && !gShuttingDown;
}

static bool ValidKind(ModEventKind kind)
{
	return kind >= ModEventKind::Plant && kind < ModEventKind::Count;
}

bool Listening(ModEventKind kind)
{
	return ValidKind(kind) && OnDispatchThread() && !gSubscriptions[(int)kind].empty();
}

// 安装时还不知道哪些 Mod 会在 LoadingCompleted 之后动态订阅。
bool MaySubscribe(ModEventKind kind)
{
	if (Listening(kind)) return true;
	if (gModManager)
		for (auto& mod : gModManager->getMods())
			if (mod.mModuleHandle && !mod.mDataOnly) return true;
	return false;
}

static void RemoveInactive()
{
	if (!gNeedsRemoval || gCurrent) return;
	for (auto& subscriptions : gSubscriptions)
		subscriptions.remove_if([](const Subscription& e) { return !e.mListener; });
	gNeedsRemoval = false;
}

void CloseSubscriptions()
{
	gShuttingDown = true;
	for (auto& subscriptions : gSubscriptions)
		for (auto& e : subscriptions) e.mListener = nullptr;
	gNeedsRemoval = true;
	RemoveInactive();
}

ModEventToken Subscribe(ModInformation* mod, const ModEventSubscription& settings, IModEventListener* listener)
{
	if (!mod || !listener || !OnDispatchThread() || !ValidKind(settings.mKind) || !ValidPriority(settings.mPriority) ||
		settings.mMinVersion < 1 || settings.mStage < -1 || settings.mType < -1 || listener->GetVTableVersion() < 1)
		return 0;
	if (settings.mKind == ModEventKind::Custom)
	{
		if (!ModTypeManager::ValidName(settings.mName) || settings.mStage != -1 || settings.mType != -1) return 0;
	}
	else if (settings.mName || (settings.mKind == ModEventKind::Board && settings.mType != -1)) return 0;
	auto& entries = gSubscriptions[(int)settings.mKind];
	auto pos = entries.begin();
	while (pos != entries.end() && pos->mSettings.mPriority <= settings.mPriority) ++pos;
	auto it = entries.insert(pos, { ++gLastToken, mod, listener, settings, settings.mName ? settings.mName : "" });
	it->mSettings.mName = nullptr; // the caller may have passed a temporary buffer
	return it->mToken;
}

static Subscription* FindSubscription(ModInformation* mod, ModEventToken token)
{
	if (!mod || !token || !OnDispatchThread()) return nullptr;
	for (auto& subscriptions : gSubscriptions)
		for (auto& e : subscriptions)
			if (e.mToken == token && e.mOwner == mod && e.mListener) return &e;
	return nullptr;
}

bool Unsubscribe(ModInformation* mod, ModEventToken token)
{
	auto e = FindSubscription(mod, token);
	if (!e) return false;
	// 即时失效，最外层回调退出后再回收节点。支持自行退订和移除下一位。
	e->mListener = nullptr;
	gNeedsRemoval = true;
	RemoveInactive();
	return true;
}

bool Statistics(ModInformation* mod, ModEventToken token, ModEventStatistics& stats, bool reset)
{
	auto sub = FindSubscription(mod, token);
	if (!sub || !sub->mSettings.mProfile) return false;
	stats = sub->mStats;
	if (reset) sub->mStats = {};
	return true;
}

const ModEventContext* CurrentEvent()
{
	return gCurrent ? &gCurrent->mContext : nullptr;
}

Dispatch::Dispatch(const ModEventContext& context, Sexy::Graphics* graphics, int version)
	: mContext(context), mGraphics(graphics), mPrevious(gCurrent), mLastToken(0),
	mVersion(version), mActive(Listening(context.mKind))
{
	if (mActive) mLastToken = gLastToken;
	gCurrent = this;
}

Dispatch::~Dispatch()
{
	gCurrent = mPrevious;
	if (!gCurrent && OnDispatchThread()) RemoveInactive();
}

bool Dispatch::Valid() const
{
	return mContext.mKind != ModEventKind::Board || mContext.mObject == BoardEvents::gBoard;
}

static long long Timestamp()
{
	LARGE_INTEGER now{};
	QueryPerformanceCounter(&now);
	return now.QuadPart;
}

static void UpdateStats(ModEventStatistics& stats, long long start, bool cancelled)
{
	static const long long frequency = [] {
		LARGE_INTEGER f{};
		QueryPerformanceFrequency(&f);
		return f.QuadPart;
	}();
	auto micros = (unsigned long long)((Timestamp() - start) * 1000000.0 / frequency);
	++stats.mCalls;
	if (cancelled) ++stats.mCancelled;
	stats.mTotalMicroseconds += micros;
	stats.mMaxMicroseconds = (std::max)(stats.mMaxMicroseconds, micros);
}

void Dispatch::Invoke(int priority, bool result)
{
	for (auto& e : gSubscriptions[(int)mContext.mKind])
	{
		auto& settings = e.mSettings;
		if (!result && (int)settings.mPriority > priority) break;
		if (!e.mListener || e.mToken > mLastToken || settings.mObserveResult != result ||
			(!result && (int)settings.mPriority < mNextPriority) ||
			(!result && mContext.IsCancelled() && !settings.mReceiveCancelled) ||
			(settings.mType >= 0 && settings.mType != mContext.mType) ||
			(settings.mStage >= 0 && settings.mStage != mContext.mStage) ||
			(mContext.mKind == ModEventKind::Custom && (e.mName != mContext.mName || mVersion < settings.mMinVersion)))
			continue;
		if (!Valid()) { Cancel(); break; }
		ModResourceFiles::Scope scope(*e.mOwner);
		struct DrawState
		{
			Sexy::Graphics* g;
			DrawState(Sexy::Graphics* graphics) : g(graphics) { if (g) g->PushState(); }
			~DrawState() { if (g) g->PopState(); }
		} draw(mGraphics);
		auto start = settings.mProfile ? Timestamp() : 0;
		if (result) e.mListener->OnResult(mContext);
		else
		{
			auto decision = e.mListener->OnEvent(mContext);
			if (decision == ModEventDecision::Deny || decision == ModEventDecision::Allow)
				mContext.mDecision = decision;
		}
		if (settings.mProfile) UpdateStats(e.mStats, start, mContext.IsCancelled());
	}
}

bool Dispatch::Before(EventPriority priority)
{
	if (!Valid()) { Cancel(); return false; }
	if (mActive && mNextPriority <= (int)priority)
	{
		Invoke((int)priority, false);
		mNextPriority = (int)priority + 1;
	}
	if (!Valid()) Cancel();
	return !mContext.IsCancelled();
}

bool Dispatch::Finish(ModEventDecision* decision)
{
	Before(EventPriority::Lowest);
	if (mActive && Valid()) Invoke((int)EventPriority::Lowest, true);
	if (!Valid()) Cancel();
	if (decision) *decision = mContext.mDecision;
	return mContext.IsCancelled();
}
