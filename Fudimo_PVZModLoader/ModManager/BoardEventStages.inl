// 1051。带栈帧的中间阶段必须走所在函数的清理路径。
// 例如中断 PlantAfterPayment 不退费，接管方负责后续卡片处理和清理光标。
static bool DispatchPlanting(Register& reg, BoardEventStage theStage, Plant* thePlant = nullptr)
{
	return EventStages::Dispatch((Board*)reg.ebp, { .mStage = theStage,
		.mX = *(int*)(reg.esp + 0x1C), .mY = *(int*)(reg.esp + 0x18),
		.mSeedType = *(SeedType*)(reg.esp + 0x20), .mPlant = thePlant });
}

// 由 Mod 接管 StartLevel 时跳过剩余原版处理和旧回调，保留后续对战所需的调度状态。
static bool TakeStartLevel(Board* theBoard, BoardEventStage theStage)
{
	if (!EventStages::Dispatch(theBoard, { theStage })) return false;
	if (theBoard && theBoard == BoardEvents::gBoard)
	{
		BoardEvents::gStarted = true;
		if (GetGame(theBoard)) gGame.mStarted = true;
	}
	return true;
}

template<class InstallHook>
static void InstallBoardStages(InstallHook Install)
{
	Install((LPVOID)0x40B012, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.ebp, { BoardEventStage::InitializeAfterWaves }))
			reg.eip = 0x40B9B5;
		});
	Install((LPVOID)0x40B9AA, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.ebp, { BoardEventStage::InitializeBeforeChallenge }))
			reg.eip = 0x40B9B5;
		});
	Install((LPVOID)0x40BE00, [](Register& reg) {
		if (TakeStartLevel((Board*)reg.eax, BoardEventStage::StartLevelBegin))
			reg.eip = Asm_Ret(0);
		});
	Install((LPVOID)0x40BEF4, [](Register& reg) {
		if (EventStages::Dispatch(((LawnApp*)reg.ecx)->mBoard, { BoardEventStage::StartLevelBeforeMusic }))
			reg.eip = 0x40BF0B;
		});
	Install((LPVOID)0x4092E0, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.edi, { BoardEventStage::PickZombieWaveBegin }))
			reg.eip = Asm_Ret(0);
		});
	Install((LPVOID)0x412EF9, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.edi, { .mStage = BoardEventStage::SpawnWaveAfterChallenge, .mWave = ((Board*)reg.edi)->mCurrentWave }))
			reg.eip = 0x4130C4;
		});
	Install((LPVOID)0x413072, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.edi, { .mStage = BoardEventStage::SpawnWaveBeforeCount, .mWave = ((Board*)reg.edi)->mCurrentWave }))
			reg.eip = 0x4130C4;
		});
	Install((LPVOID)0x415920, [](Register& reg) {
		auto aBoard = (Board*)reg.ecx;
		if (EventStages::Dispatch(aBoard, { BoardEventStage::UpdateBegin }) || NewCrazyDaveManager::Update(aBoard))
			reg.eip = Asm_Ret(0);
		});
	Install((LPVOID)0x41594A, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.esi, { BoardEventStage::UpdateAfterObjects }))
			reg.eip = 0x415D2A;
		});
	Install((LPVOID)0x415B34, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.esi, { BoardEventStage::UpdateBeforeZombies }))
			reg.eip = 0x415D2A;
		});
	Install((LPVOID)0x415B3B, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.esi, { BoardEventStage::UpdateBeforeIce }))
			reg.eip = 0x415D2A;
		});
	Install((LPVOID)0x415D25, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.esi, { BoardEventStage::UpdateBeforeProgress }))
			reg.eip = 0x415D2A;
		});
	Install((LPVOID)0x41ACF0, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.ecx, { BoardEventStage::DrawBegin, *(Sexy::Graphics**)(reg.esp + 4) }))
			reg.eip = Asm_Ret(4);
		});
	Install((LPVOID)0x41AE26, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.esi, { BoardEventStage::DrawBeforeObjects, (Sexy::Graphics*)reg.edi }))
			reg.eip = 0x41AE38;
		});
	Install((LPVOID)0x411F20, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.ecx, { .mStage = BoardEventStage::MouseDownBegin, .mX = *(int*)(reg.esp + 4),
			.mY = *(int*)(reg.esp + 8), .mClickCount = *(int*)(reg.esp + 12) }) ||
			NewCrazyDaveManager::MouseDown((Board*)reg.ecx, *(int*)(reg.esp + 12)))
			reg.eip = Asm_Ret(12);
		});
	Install((LPVOID)0x411F73, [](Register& reg) {
		auto aHit = (HitResult*)(reg.esp + 0x10);
		if (EventStages::Dispatch((Board*)reg.edi, { .mStage = BoardEventStage::MouseDownAfterHitTest, .mX = *(int*)(reg.ebp + 8),
			.mY = reg.esi, .mClickCount = reg.ebx, .mHit = aHit }) ||
			NewCrazyDaveManager::BlockHit((Board*)reg.edi, aHit, reg.ebx))
			reg.eip = 0x412325;
		});
	Install((LPVOID)0x411F91, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.edi, { .mStage = BoardEventStage::MouseDownAfterChallenge, .mX = *(int*)(reg.ebp + 8),
			.mY = reg.esi, .mClickCount = reg.ebx, .mHit = (HitResult*)(reg.esp + 0x10) }))
			reg.eip = 0x412325;
		});
	Install((LPVOID)0x41255A, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.esi, { .mStage = BoardEventStage::MouseUpAfterWidget, .mX = *(int*)(reg.esp + 12),
			.mY = *(int*)(reg.esp + 16), .mClickCount = reg.ebp }))
			reg.eip = 0x41256A;
		});
	Install((LPVOID)0x412592, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.esi, { .mStage = BoardEventStage::MouseUpAfterChallenge, .mX = *(int*)(reg.esp + 16),
			.mY = *(int*)(reg.esp + 20), .mClickCount = reg.ebp }))
			reg.eip = 0x412799;
		});
	Install((LPVOID)0x40E760, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.ecx, { .mStage = BoardEventStage::MouseMoveBegin, .mX = *(int*)(reg.esp + 4), .mY = *(int*)(reg.esp + 8) }))
			reg.eip = Asm_Ret(8);
		});
	Install((LPVOID)0x41B831, [](Register& reg) {
		if (EventStages::Dispatch((Board*)reg.esi, { .mStage = BoardEventStage::KeyDownAfterTyping, .mKey = reg.edi }))
			reg.eip = 0x41B85D;
		});
	Install((LPVOID)0x40FD30, [](Register& reg) {
		if (EventStages::Dispatch((Board*)*(int*)(reg.esp + 4), { .mStage = BoardEventStage::PlantBegin, .mX = *(int*)(reg.esp + 8),
			.mY = *(int*)(reg.esp + 12), .mClickCount = reg.ecx }))
			reg.eip = Asm_Ret(12);
		});
	Install((LPVOID)0x40E020, [](Register& reg) {
		auto aStack = (int*)reg.esp;
		PlantingReason aReason = PLANTING_NOT_HERE;
		if (EventStages::Dispatch((Board*)aStack[1], { .mStage = BoardEventStage::CanPlantAtBegin,
			.mX = aStack[2], .mY = reg.eax, .mSeedType = (SeedType)aStack[3], .mReason = &aReason }))
		{
			reg.eax = aReason;
			reg.eip = Asm_Ret(12);
		}
		});
	Install((LPVOID)0x410754, [](Register& reg) {
		if (DispatchPlanting(reg, BoardEventStage::PlantAfterChecks)) reg.eip = 0x410F52;
		});
	Install((LPVOID)0x41084B, [](Register& reg) {
		if (DispatchPlanting(reg, BoardEventStage::PlantBeforeCost)) reg.eip = 0x410F52;
		});
	Install((LPVOID)0x41087E, [](Register& reg) {
		if (DispatchPlanting(reg, BoardEventStage::PlantAfterPayment)) reg.eip = 0x410F52;
		});
	Install((LPVOID)0x410AA1, [](Register& reg) {
		NewCrazyDaveManager::Planted((Board*)reg.ebp, (Plant*)reg.eax);
		if (DispatchPlanting(reg, BoardEventStage::PlantAfterCreation, (Plant*)reg.eax)) reg.eip = 0x410F52;
		});
	Install((LPVOID)0x410AD9, [](Register& reg) {
		if (DispatchPlanting(reg, BoardEventStage::PlantAfterUse)) reg.eip = 0x410F52;
		});
	// 原版校验工具和植物后才会走到铲子分支。截断时不替 Mod 清除光标。
	static auto Tool = [](Register& reg, BoardEventStage stage) {
		auto hit = (HitResult*)(reg.esp + 0x10);
		auto plant = hit->mObjectType == OBJECT_TYPE_PLANT ? (Plant*)hit->mObject : nullptr;
		if (EventStages::Dispatch((Board*)reg.edi, { .mStage = stage, .mX = plant ? plant->mPlantCol : -1,
			.mY = plant ? plant->mRow : -1, .mClickCount = *(int*)(reg.esp + 0x28),
			.mSeedType = plant ? plant->mSeedType : SEED_NONE, .mHit = hit, .mPlant = plant,
			.mCursorType = *(CursorType*)(reg.esp + 0x2C) }))
			reg.eip = 0x41126D;
	};
	Install((LPVOID)0x41112E, [](Register& reg) { Tool(reg, BoardEventStage::ToolAfterHitTest); });
	Install((LPVOID)0x4111C8, [](Register& reg) { Tool(reg, BoardEventStage::ToolBeforeShovel); });
	Install((LPVOID)0x4111D8, [](Register& reg) { Tool(reg, BoardEventStage::ToolAfterSound); });
	Install((LPVOID)0x4111E4, [](Register& reg) {
		auto board = (Board*)reg.edi;
		auto plant = (Plant*)reg.ebp;
		if (!plant->mDead)
		{
			// 原版在 Die 之前已计数。植物仍在时不补睡莲，也不推进铲除教程。
			if (board->mPlantsShoveled > 0) --board->mPlantsShoveled;
			reg.eip = 0x411268;
			return;
		}
		NewCrazyDaveManager::Shoveled(board, plant);
		Tool(reg, BoardEventStage::ToolAfterShovel);
		});
	Install((LPVOID)0x41123F, [](Register& reg) { Tool(reg, BoardEventStage::ToolBeforeTutorial); });
	Install((LPVOID)0x411268, [](Register& reg) { Tool(reg, BoardEventStage::ToolBeforeClear); });
	// ScoreCoin 内联的 AddSunMoney 只跳过加阳光，仍执行硬币统计等外层逻辑。
	static auto AddSun = [](Register& reg, int theExit) {
		auto aBoard = (Board*)reg.eax;
		if (EventStages::Dispatch(aBoard, { .mStage = BoardEventStage::AddSunMoneyBegin, .mSunMoney = reg.ecx }))
		{
			reg.eip = theExit;
			return;
		}
		reg.ecx = BoardEvents::AddSunMoney(aBoard, reg.ecx);
		if (EventStages::Dispatch(aBoard, { .mStage = BoardEventStage::AddSunMoneyAfterModifiers, .mSunMoney = reg.ecx }))
			reg.eip = theExit;
		else NewCrazyDaveManager::AddSun(aBoard, reg.ecx);
	};
	Install((LPVOID)0x41B960, [](Register& reg) { AddSun(reg, Asm_Ret()); });
	Install((LPVOID)0x430A11, [](Register& reg) { AddSun(reg, 0x430A9D); });
}
