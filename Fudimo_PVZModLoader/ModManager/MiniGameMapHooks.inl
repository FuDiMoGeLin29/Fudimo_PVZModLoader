#pragma once

#include "MapPreview.inl"
#include "MapFog.inl"

// 此文件只在 MiniGameManager.cpp 的匿名命名空间内使用。地址和寄存器对应 1051。
namespace
{
using MapRegister = int32_t Register::*;

// 这些位置连续两条 lea 计算 (0x168 / 4 + x * 6 + y)。只替换最终索引，
// 让紧接着的原版 mov/cmp 读取扩展格子，保留它后面的分支、标志和浮点栈。
template<MapRegister BoardReg, MapRegister ColReg, MapRegister RowReg, MapRegister ResultReg, int Next>
void __stdcall MapGridIndex(Register& r)
{
	auto b = (Board*)(r.*BoardReg);
	if (auto map = ActiveMap(b))
	{
		r.*ResultReg = map->GroundIndex(b, r.*ColReg, r.*RowReg);
		r.eip = Next;
	}
}

// 1051 在植物、墓碑、出土粒子、弹坑和砸罐子等位置内联了 x * 80 + 40。
template<MapRegister BoardReg, MapRegister ColReg, MapRegister ResultReg, int Next>
void __stdcall MapGridPixelX(Register& r)
{
	if (auto map = ActiveMap((Board*)(r.*BoardReg)))
	{
		r.*ResultReg = map->mViewX + map->Left(r.*ColReg);
		r.eip = Next;
	}
}

// 墓碑本体与出土粒子使用同一组偏移，图案只在绘制本体时读取。
template<bool Draw>
void __stdcall MapGraveStone(Register& r)
{
	auto item = (GridItem*)r.ebp;
	auto b = item->mBoard;
	if (auto map = ActiveMap(b))
	{
		int x = item->mGridX, y = item->mGridY;
		bool valid = map->Contains(x, y);
		auto offset = valid ? map->Offset(b, x, y) : nullptr;
		r.edx = offset ? offset[0] : 0;
		if constexpr (Draw)
		{
			r.eax = offset ? offset[1] : 0;
			r.esi = valid ? (std::max)(0, map->Look(b, x, y)) : 0;
			r.eip = 0x44D3F6;
		}
		else
		{
			r.ecx = offset ? offset[1] : 0;
			r.eip = 0x44E0B8;
		}
	}
}

// 原版这些 cmp 后面只使用相等标志。不可把第七行当作 mWaveRowGotLawnMowered[0]。
template<MapRegister BoardReg, MapRegister RowReg, int Value>
void __stdcall MapRowEquals(Register& r)
{
	if (auto map = ActiveMap((Board*)(r.*BoardReg)))
	{
		bool equal = map->Row(r.*RowReg) == (Value < 0 ? r.ebp : Value);
		r.eflags = (r.eflags & ~0x40) | (equal ? 0x40 : 0);
		r.eip = r.fromAddress + (Value < 0 ? 7 : 8);
	}
}

bool IsMapSun(const Coin* coin)
{
	return coin && (coin->mType == COIN_SUN || coin->mType == COIN_SMALLSUN || coin->mType == COIN_LARGESUN);
}

bool IsMapPickup(const Coin* coin)
{
	return IsMapSun(coin) || (coin && (coin->mType == COIN_SILVER || coin->mType == COIN_GOLD ||
		coin->mType == COIN_DIAMOND || coin->mType > COIN_PRESENT_SURVIVAL_MODE));
}

// 地表和场地对象共用游戏画面的裁剪范围。视口原点只参与坐标换算。
void PrepareMapTerrain(Sexy::GraphicsState* g, const MiniGameMap& map)
{
	g->mTransX += map.mViewX - map.GetCameraX();
	g->mTransY += map.mViewY - map.GetCameraY();
}

// 所有场地对象保留游戏原有的裁剪范围。镜头只改变绘制位置，
// 不管是否滚动到尽头，跨过草坪四边的身体、装备和附件都应一起显示。
bool PrepareMapItem(Sexy::GraphicsState* g, const MiniGameMap& map, const RenderItem& item)
{
	if (item.mRenderObjectType == RENDER_ITEM_REANIMATION && item.mReanimation)
	{
		auto type = item.mReanimation->mReanimationType;
		if (type == REANIM_FINAL_WAVE || type == REANIM_READYSETPLANT || type == REANIM_ZOMBIES_WON) return false;
	}
	if (item.mRenderObjectType == RENDER_ITEM_COIN && item.mCoin && item.mCoin->mIsBeingCollected)
	{
		auto coin = item.mCoin;
		if (IsMapPickup(coin))
		{
			// 阳光和钻石的附件在第一次 UpdateCollected 后才切换到屏幕坐标。
			bool attachment = IsMapSun(coin) || coin->mType == COIN_DIAMOND;
			if (!attachment || coin->mCollectionDistance != 0) return false;
		}
		else
		{
			// 奖杯飞向画面中央，解锁礼盒飞向提示栏。植物礼盒和可用卡片仍在场上。
			if (coin->mCollectionDistance > 0 && coin->IsPresentWithAdvice()) return false;
			if (coin->mDisappearCounter > 0 && coin->mType != COIN_AWARD_PRESENT &&
				coin->mType != COIN_AWARD_CHOCOLATE && coin->IsLevelAward()) return false;
		}
	}
	g->mTransX -= map.GetCameraX();
	g->mTransY -= map.GetCameraY();
	return true;
}

bool MapObject(int type)
{
	switch (type)
	{
	case RENDER_ITEM_TOP_UI:
	case RENDER_ITEM_BOTTOM_UI:
	case RENDER_ITEM_COIN_BANK:
	case RENDER_ITEM_SCREEN_FADE:
	case RENDER_ITEM_BACKDROP:
	case RENDER_ITEM_DOOR_MASK:
	case RENDER_ITEM_STORM:
		return false;
	default:
		return !NewRenderManager::ScreenSpace(type);
	}
}

// 1051 的 TodPickFromSmoothArray 展开了六行求和。沿用它的归一化和两次间隔权重，
// 按地图行数遍历，避免在原版数组尾部覆盖 mZombiesInWave。
int PickMapRow(Board* b, MiniGameMap& map, ZombieType type)
{
	auto rake = b->GetRake();
	int picked = -1, fallback = -1;
	float total = 0;
	for (int y = 0; y < map.GetRows(); ++y)
	{
		auto& pick = map.mPicks[y];
		pick.mWeight = 0;
		if (map.Row(y) == PLANTROW_DIRT) continue;
		if (fallback < 0) fallback = y;
		if (!b->RowCanHaveZombieType(y, type)) continue;
		if (rake && rake->mGridItemState == GRIDITEM_STATE_RAKE_ATTRACTING && rake->mGridY == y)
		{
			picked = y;
			rake->mGridItemState = GRIDITEM_STATE_RAKE_WAITING;
		}
		int mowed = y < MAX_GRID_SIZE_Y ? b->mWaveRowGotLawnMowered[y] : map.mMowered[y];
		auto waves = (int64_t)b->mCurrentWave - mowed;
		pick.mWeight = waves <= 1 ? 0.01f : waves == 2 ? 0.5f : 1.0f;
		total += pick.mWeight;
	}
	// Mod 强制指定整张地图都不支持的种类时，至少保证原版调用方得到有效行号。
	if (total == 0) return fallback;
	if (picked < 0)
	{
		float adjusted = 0;
		for (auto& pick : map.mPicks)
		{
			if (!pick.mWeight) continue;
			float w = pick.mWeight / total;
			float first = (pick.mLastPicked + 1.0f) * w * 2 - 1;
			float second = (pick.mSecondLastPicked + 1.0f) * w - 1;
			pick.mWeight = w * std::clamp(first * 0.75f + second * 0.25f, 0.01f, 100.0f);
			adjusted += pick.mWeight;
		}
		float draw = Sexy::Rand(adjusted);
		for (int y = 0; y < map.GetRows(); ++y)
		{
			if (!map.mPicks[y].mWeight) continue;
			picked = y;
			draw -= map.mPicks[y].mWeight;
			if (draw <= 0) break;
		}
	}
	for (auto& pick : map.mPicks)
	{
		if (!pick.mWeight) continue;
		if (pick.mLastPicked < (float)INT_MAX) ++pick.mLastPicked;
		if (pick.mSecondLastPicked < (float)INT_MAX) ++pick.mSecondLastPicked;
	}
	auto& pick = map.mPicks[picked];
	pick.mSecondLastPicked = pick.mLastPicked;
	pick.mLastPicked = 0;
	return picked;
}

// 先换到地图坐标，再套用原版 OffsetYForPlanting。咖啡豆还会向上下探测睡眠中的蘑菇。
int PlantingRow(Board* b, const MiniGameMap& map, int x, int y, SeedType seed)
{
	if (!map.InView(x, y)) return -1;
	x = map.WorldX(x);
	y = map.WorldY(y);
	if (seed == SEED_INSTANT_COFFEE || seed == SEED_GRAVEBUSTER) y += 15;
	if (seed == SEED_SPIKEWEED || seed == SEED_SPIKEROCK) y -= 15;
	MiniGameCell cell;
	int row = map.WorldToCell(x, y, cell) ? cell.mRow : -1;
	if (seed == SEED_INSTANT_COFFEE)
	{
		for (int offset : { 0, 30, -50 })
		{
			if (!map.WorldToCell(x, y + offset, cell)) continue;
			PlantsOnLawn plants = {};
			b->GetPlantsOnLawn(cell.mCol, cell.mRow, &plants);
			if (plants.mNormalPlant && plants.mNormalPlant->mIsAsleep) return cell.mRow;
		}
	}
	return row;
}

MiniGameMap* SpawnMap(Zombie* z)
{
	if (z->mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE || z->mFromWave == Zombie::ZOMBIE_WAVE_UI)
		return nullptr;
	return ActiveMap(z->mBoard);
}

// 1051 的 add eax, imm32 为五字节，此时 eax 已经是游戏抽出的随机偏移。
template<int Offset>
void __stdcall MapSpawnX(Register& r)
{
	if (auto map = SpawnMap((Zombie*)r.edi))
	{
		r.eax += map->RightEdge() + Offset;
		r.eip = r.fromAddress + 5;
	}
}

// 持有咖啡豆、坚果或南瓜时，Board::UpdateCursor 会额外检查可高亮的植物。
template<int Next>
void __stdcall MapHighlightCell(Register& r)
{
	if (auto map = ActiveMap((Board*)r.edi))
	{
		r.esi = r.eax;
		r.eip = map->Contains(r.ebx, r.esi) ? Next : 0x40EEF0;
	}
}

void DrawMapIce(MiniGameMap& map, int row, Sexy::Graphics* g, Sexy::Image* ice, Sexy::Image* cap)
{
	if (!map.Contains(0, row) || map.IceTimer(row) <= 0 || !ice || !cap) return;
	int width = ice->GetWidth(), height = ice->GetHeight();
	if (width <= 0 || height <= 0) return;
	int start = map.IceMinX(row);
	int end = map.RightEdge();
	// 此时 mTransX 已包含镜头位移。按画面的实际裁剪区计算需要绘制的冰道段。
	float scale = g->mScaleX > 0 ? g->mScaleX : 1;
	int left = (int)std::floor(g->mClipRect.mX / scale - g->mTransX);
	int right = (std::min)(end, (int)std::ceil((g->mClipRect.mX + g->mClipRect.mWidth) / scale - g->mTransX));
	if (start >= right) return;
	int alpha = (std::min)(map.IceTimer(row), 10) * 255 / 10;
	if (alpha < 255)
	{
		g->SetColorizeImages(true);
		g->SetColor(Sexy::Color(255, 255, 255, alpha));
	}
	auto top = [&](int x) { return map.mViewY + (int)map.GetRowY((float)(x - map.mViewX), row) + 20; };
	// 从右端对齐重复贴图。只绘制镜头附近的部分，坡面分段取高度。
	for (int x = (std::max)(left, start + 13); x < right; )
	{
		int src = (width - (end - x) % width) % width;
		int span = (std::min)(width - src, right - x);
		if (top(x) != top(x + span - 1)) span = (std::min)(span, 4);
		g->DrawImage(ice, Sexy::Rect(x, top(x), span, height), Sexy::Rect(src, 0, span, height));
		x += span;
	}
	g->DrawImage(cap, start, top(start));
	// 外层每个 RenderItem 已 PushState，画完恢复原颜色和裁剪。
}

// 原版入场时间表只有六项。按实际行数在首尾时间之间均匀排开，仍从下往上入场。
// 直接遍历推车池，避免在大地图上逐行查找推车。
void UpdateMapMowerIntro(CutScene* scene, const MiniGameMap& map, const int* startTimes)
{
	auto& mowers = scene->mBoard->mLawnMowers;
	if (!mowers.mBlock || !mowers.mSize) return;

	int first = startTimes[0] + scene->mSodTime + scene->mGraveStoneTime + scene->mCrazyDaveTime;
	int span = startTimes[0] - startTimes[MAX_GRID_SIZE_Y - 1];
	LawnMower* mower = nullptr;
	while (mowers.IterateNext(mower))
	{
		if (!map.Contains(0, mower->mRow) || mower->mDead || mower->mMowerState != MOWER_READY) continue;
		int start = first - span * mower->mRow / (map.GetRows() - 1);
		if (scene->mCutsceneTime <= start) continue;
		mower->mVisible = true;
		mower->mPosX = (float)TodAnimateCurve(start, start + 250, scene->mCutsceneTime, -80, -21, CURVE_EASE_IN_OUT);
	}
}

// 普通关卡也可以监听滚轮。保留输入焦点和暂停检查，未消费时继续分发给小游戏和原版控件。
template<class Installer>
void InstallBoardWheel(Installer install)
{
	install((LPVOID)0x5395F9, [](Register& r) {
		auto manager = (Sexy::WidgetManager*)r.eax;
		auto b = gGame.mBoard ? gGame.mBoard : BoardEvents::gBoard;
		if (!b || !manager->mHasFocus || manager->mFocusWidget != b || !manager->mMouseIn) return;
		int delta = *(int*)(r.esp + 4);
		if (!delta) return;
		int x = manager->mLastMouseX - b->mX, y = manager->mLastMouseY - b->mY;
		BoardEventContext aWheel{ .mStage = BoardEventStage::MouseWheelBegin, .mX = x, .mY = y, .mWheelDelta = delta };
		if (EventStages::Dispatch(b, aWheel) || BoardEvents::Input(b, [=](IBoardEvent* e) {
			return e->GetVTableVersion() >= 2 && e->MouseWheel(b, x, y, delta);
			}))
		{
			r.eip = Asm_Ret(4);
			return;
		}
		auto map = ActiveMap(b);
		if (!map || !gGame.mStarted || gGame.mWon || b->mPaused || b->mLevelComplete ||
			b->mApp->mGameScene != SCENE_PLAYING || !map->InView(x, y)) return;
		auto game = gGame.mInfo->mMapCallbacks;
		aWheel.mStage = BoardEventStage::MouseWheelBeforeMap;
		if (EventStages::Dispatch(b, aWheel) ||
			(game && game->GetVTableVersion() >= 5 && game->MapMouseWheel(b, map, x, y, delta)))
			r.eip = Asm_Ret(4);
	});
}

// SeedPacket::FlashIfReady 分配完成后，EDI 仍为卡牌，EAX 为新粒子系统。
// 普通场地也可能有多页卡槽。自定义地图还需按卡片中心固定屏幕位置和缩放。
void __stdcall SeedPacketParticleCreated(Register& r)
{
	auto packet = (SeedPacket*)r.edi;
	auto particle = (TodParticleSystem*)r.eax;
	if (!particle) return;
	SeedBankPages::TrackParticle(packet, particle);

	auto map = ActiveMap(packet->mBoard);
	if (!map) return;
	auto bank = packet->mBoard->mSeedBank;
	map->PinScreenParticle(particle, (float)(bank->mX + packet->mX), (float)(bank->mY + packet->mY),
		packet->mWidth * 0.5f, packet->mHeight * 0.5f);
}

template<class Installer>
void InstallMapHooks(Installer install)
{
	InstallMapPreviewHooks(install);
	InstallMapFogHooks(install);
	// 世界中的对象始终保留场地坐标。只在绘制与鼠标输入边界处理镜头。
	install((LPVOID)0x4172CC, [](Register& r) {
		auto b = *(Board**)(r.ebp + 8);
		if (auto map = ActiveMap(b))
		{
			auto g = *(Sexy::Graphics**)(r.ebp + 12);
			// 还原 DrawBackdrop 之前的状态，避免下面的 DrawMap 叠加两次缩放。
			if (gMapGraphics == g)
			{
				gMapGraphics = nullptr;
				g->PopState();
			}
			LayoutStreetZombies(b, *map);
			MapViewTransform view(b, *map);
			auto draw = [&](auto source) {
				if (!source) return;
				g->PushState();
				PrepareMapTerrain(g, *map);
				BeginMapView(g, view);
				source->DrawMap(b, map, g);
				gMapGraphics = nullptr;
				g->PopState();
			};
			draw(gGame.mInfo->mMapBackground);
			draw(gGame.mInfo->mMapCallbacks);
			if (NewTerrainManager::Enabled())
			{
				g->PushState();
				PrepareMapTerrain(g, *map);
				BeginMapView(g, view);
				NewTerrainManager::Dispatch(b, map, g);
				gMapGraphics = nullptr;
				g->PopState();
			}
		}
		else NewTerrainManager::Dispatch(b, nullptr, *(Sexy::Graphics**)(r.ebp + 12));
	}, OriginalCodeLocation_Front);
	install((LPVOID)0x416FA0, [](Register& r) {
		auto b = *(Board**)(r.ebp + 8);
		auto map = ActiveMap(b);
		auto item = (RenderItem*)(r.ebx - offsetof(RenderItem, mGameObject));
		if (!map) return;
		auto g = *(Sexy::Graphics**)(r.ebp + 12);
		if (item->mRenderObjectType == RENDER_ITEM_BACKDROP)
		{
			MapViewTransform view(b, *map);
			if (view.mScale == 1) return;
			// 先补齐宽屏地图上下的留白，再画原版底图。允许 Mod 只覆盖部分地表。
			g->PushState();
			g->SetColor(Sexy::Color(44, 74, 38, 255));
			g->FillRect(-(int)g->mTransX, -(int)g->mTransY, 800, 600);
			g->PopState();
			g->PushState();
			g->mTransX -= map->GetCameraX();
			g->mTransY -= map->GetCameraY();
			BeginMapView(g, view);
		}
		else if (MapObject(item->mRenderObjectType))
		{
			g->PushState();
			if (PrepareMapItem(g, *map, *item)) BeginMapView(g, MapViewTransform(b, *map));
		}
	});
	install((LPVOID)0x41732E, [](Register& r) {
		auto item = (RenderItem*)(r.ebx - offsetof(RenderItem, mGameObject));
		if (ActiveMap(*(Board**)(r.ebp + 8)) && MapObject(item->mRenderObjectType))
		{
			gMapGraphics = nullptr;
			(*(Sexy::Graphics**)(r.ebp + 12))->PopState();
		}
	});

	// Projectile::Draw 的旋转/缩放分支用 Board 坐标直接构造矩阵，
	// 不经过 Graphics 的平移。这里只补镜头偏移，保留原版的抛物线和场地震动。
	install((LPVOID)0x46E7CF, [](Register& r) {
		auto shot = (Projectile*)r.esi;
		if (auto map = ActiveMap(shot->mBoard))
		{
			MapViewTransform view(shot->mBoard, *map);
			*(float*)(r.esp + 0x18) += view.mOffsetX - map->GetCameraX();
			*(float*)(r.esp + 0x1C) += view.mOffsetY - map->GetCameraY();
		}
	});

	install((LPVOID)0x41C680, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ecx))
		{
			r.eax = map->mViewX + map->Left(r.eax);
			r.eip = Asm_Ret();
		}
	});
	install((LPVOID)0x45DBB4, MapGridPixelX<&Register::edx, &Register::edi, &Register::eax, 0x45DBBD>);
	install((LPVOID)0x44D617, MapGridPixelX<&Register::ebx, &Register::ecx, &Register::eax, 0x44D620>);
	install((LPVOID)0x44E0F6, MapGridPixelX<&Register::eax, &Register::edi, &Register::esi, 0x44E0FF>);
	install((LPVOID)0x44D8AC, MapGridPixelX<&Register::ebx, &Register::edi, &Register::eax, 0x44D8B5>);
	install((LPVOID)0x44DB6A, MapGridPixelX<&Register::ebx, &Register::edi, &Register::eax, 0x44DB73>);
	install((LPVOID)0x429B2A, MapGridPixelX<&Register::ebp, &Register::ebx, &Register::eax, 0x429B33>);
	install((LPVOID)0x41C740, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebx))
		{
			int y = map->mViewY + (int)map->GetRowY((float)map->Left(r.ecx), r.eax);
			if (!map->HasRelief() && map->Ground(r.ecx, r.eax) == GRIDSQUARE_HIGH_GROUND) y -= HIGH_GROUND_HEIGHT;
			r.eax = y;
			r.eip = Asm_Ret();
		}
	});
	// 已经 push ecx。借用原版 fld、pop ecx、ret 4 返回浮点数。
	install((LPVOID)0x41C6C1, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.eax))
		{
			float& x = *(float*)(r.esp + 8);
			// 僵尸原版用身体左侧 +40 取坡面，+75 判断脚下的台阶。多层图统一在脚下采样。
			if (map->HasRelief() && *(int*)(r.esp + 4) == 0x5318E4) x += 35;
			x = map->mViewY + map->GetRowY(x - map->mViewX, r.ecx);
			r.eip = 0x41C71B;
		}
	});
	install((LPVOID)0x41C4C0, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ecx))
		{
			r.eax = r.eax < map->mViewX ? -1 : map->Column(r.eax - map->mViewX);
			r.eip = Asm_Ret();
		}
	});
	install((LPVOID)0x41C550, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.edx))
		{
			r.eax = map->BoardRow(r.eax, r.ecx);
			r.eip = Asm_Ret();
		}
	});
	install((LPVOID)0x41C2D0, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ecx))
		{
			int x = *(int*)(r.esp + 4);
			int worldX = map->WorldX(x);
			r.eax = map->InView(x, r.edx) && worldX >= 0 && worldX < map->GetWidth() ? map->Column(worldX) : -1;
			r.eip = Asm_Ret(4);
		}
	});
	install((LPVOID)0x41C320, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.esi))
		{
			r.eax = PlantingRow((Board*)r.esi, *map, *(int*)(r.esp + 4), *(int*)(r.esp + 8), (SeedType)r.eax);
			r.eip = Asm_Ret(8);
		}
	});

	// CursorPreview::Update 在调用 CanPlantAt 前另有一份 9×6 边界判断。
	install((LPVOID)0x438E0E, [](Register& r) {
		auto preview = (CursorPreview*)r.edi;
		if (auto map = ActiveMap(preview->mBoard))
			r.eip = map->Contains(r.esi, r.edx) ? 0x438E26 : 0x438EA0;
	});
	install((LPVOID)0x40ECC9, MapHighlightCell<0x40ECDD>);
	install((LPVOID)0x40EDB6, MapHighlightCell<0x40EDCA>);
	install((LPVOID)0x40EE81, MapHighlightCell<0x40EE8D>);

	// MouseHitTest 已经处理完菜单、卡槽和铲子按钮。此后的金币、阳光和植物
	// 共同使用平移过的坐标，不能在 PlantingPixelToGrid 或 HUD 上再加一次镜头。
	install((LPVOID)0x411893, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebp))
		{
			int& x = *(int*)(r.esp + 0x2C);
			int& y = *(int*)(r.esp + 0x30);
			x = map->mViewX + map->WorldX(x);
			y = map->mViewY + map->WorldY(y);
			r.edi = y;
		}
	});
	// 所有可见掉落物先交给原版 MouseHitTest。之后才限制按格子查找植物的范围，
	// 避免点击地图外空白处时铲掉最后一行或最后一列的植物。
	install((LPVOID)0x41190E, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebp))
			if (!map->InWorldView(*(int*)(r.esp + 0x2C) - map->mViewX, r.edi - map->mViewY))
				r.eip = 0x411BEF;
	});
	// Coin::Collect 已排除死亡对象，尚未记录拾取起点。阳光槽和钱币栏都使用屏幕坐标。
	install((LPVOID)0x43208E, [](Register& r) {
		auto coin = (Coin*)r.ebp;
		if (!IsMapPickup(coin) || coin->mIsBeingCollected) return;
		if (auto map = ActiveMap(coin->mBoard))
		{
			map->BoardToScreen(coin->mPosX, coin->mPosY);
			// 新掉落物切到界面绘制后不再随地图缩放，保持拾取瞬间的图标中心不变。
			if (coin->mType > COIN_PRESENT_SURVIVAL_MODE)
			{
				coin->mPosX += coin->mWidth * 0.5f * (map->GetZoom() - 1);
				coin->mPosY += coin->mHeight * 0.5f * (map->GetZoom() - 1);
			}
		}
	});
	// 关卡奖励在第一次 UpdateCollected 时才开始使用屏幕坐标。
	// 保留 Collect 中扇形抛出金币和生成粒子时的场地坐标。
	install((LPVOID)0x430F34, [](Register& r) {
		auto coin = (Coin*)r.esi;
		if (auto map = ActiveMap(coin->mBoard); map && coin->mDisappearCounter == 0)
		{
			map->BoardToScreen(coin->mCollectX, coin->mCollectY);
		}
	});
	install((LPVOID)0x430F01, [](Register& r) {
		auto coin = (Coin*)r.esi;
		if (auto map = ActiveMap(coin->mBoard); map && coin->mCollectionDistance == 0)
		{
			map->BoardToScreen(coin->mPosX, coin->mPosY);
		}
	});
	install((LPVOID)0x411636, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.esi))
			r.eip = map->Contains(r.edi, r.ebp) ? 0x411648 : 0x411706;
	});
	install((LPVOID)0x4111ED, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.edi))
		{
			r.esi = ((Plant*)r.ebp)->mRow;
			r.eip = map->Contains(r.edx, r.esi) ? 0x4111FA : 0x41123F;
		}
	});

	// 保留原版种植、查找占用层及重叠判定，只改 9 x 6 边界。
	install((LPVOID)0x40FE16, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebp))
			r.eip = map->Contains(r.ebx, r.esi) ? 0x40FE25 : 0x410EF3;
	});
	install((LPVOID)0x40E034, [](Register& r) {
		if (auto map = ActiveMap(*(Board**)(r.esp + 0x2C)))
			r.eip = map->Contains(r.ebp, r.edi) ? 0x40E043 : 0x40E511;
	});
	install((LPVOID)0x40D2B6, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.edx))
			r.eip = map->Contains(r.ebp, *(int*)(r.esp + 0x10)) ? 0x40D2C7 : 0x40D39A;
	});
	// 玉米加农炮升级时还要移除右侧的玉米投手。
	install((LPVOID)0x41096C, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebp))
			r.eip = map->Contains(r.edx, *(int*)(r.esp + 0x18)) ? 0x410971 : 0x4109D4;
	});
	install((LPVOID)0x40CE00, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.edx))
		{
			r.eax = map->Ground(r.eax, r.ecx) == GRIDSQUARE_POOL;
			r.eip = Asm_Ret();
		}
	});
	install((LPVOID)0x45EBD0, [](Register& r) {
		auto plant = (Plant*)r.ecx;
		if (auto map = ActiveMap(plant->mBoard))
		{
			r.eax = map->Ground(plant->mPlantCol, plant->mRow) == GRIDSQUARE_HIGH_GROUND;
			r.eip = Asm_Ret();
		}
	});
	install((LPVOID)0x408ED1, MapGridIndex<&Register::edx, &Register::edi, &Register::ebx, &Register::ecx, 0x408ED8>);
	install((LPVOID)0x40D01D, MapGridIndex<&Register::ebx, &Register::edi, &Register::esi, &Register::ecx, 0x40D024>);
	install((LPVOID)0x40E1F4, MapGridIndex<&Register::esi, &Register::ebp, &Register::edi, &Register::ecx, 0x40E1FB>);
	install((LPVOID)0x44D965, MapGridIndex<&Register::edx, &Register::eax, &Register::ecx, &Register::ecx, 0x44D96C>);
	install((LPVOID)0x46515A, MapGridIndex<&Register::edi, &Register::eax, &Register::ecx, &Register::ecx, 0x465161>);
	install((LPVOID)0x46C7BC, MapGridIndex<&Register::ebx, &Register::edi, &Register::esi, &Register::eax, 0x46C7C3>);
	install((LPVOID)0x46D1C3, MapGridIndex<&Register::ebp, &Register::eax, &Register::ecx, &Register::edx, 0x46D1CA>);
	// 位置和阴影已经初始化，尚未进入 Mod 的 Initialize 事件。斜坡上的弹影从实际出生点开始。
	install((LPVOID)0x46CA88, [](Register& r) {
		auto shot = (Projectile*)r.ebp;
		if (EventStages::gInitializationExit == shot) return;
		if (auto map = ActiveMap(shot->mBoard); map && map->HasRelief() && map->Contains(0, shot->mRow))
		{
			float x = shot->mPosX - map->mViewX;
			int col = map->Column((int)x);
			map->RecordLaunch(shot, col, shot->mRow);
			shot->mShadowY += map->GetRowY(x, shot->mRow) - map->Surface(col, shot->mRow);
		}
	});
	// 原版先检查僵尸、后检查高地。阻止断崖另一侧的僵尸抢先受到伤害。
	install((LPVOID)0x46D063, [](Register& r) {
		auto shot = (Projectile*)r.ebp;
		if (auto map = ActiveMap(shot->mBoard); map && map->HasRelief())
			r.eip = map->BlocksShot(shot, ((Zombie*)r.edx)->mX + 75) ? 0x46D04E : 0x46D077;
	});
	// 保留原版的离地距离、子弹种类与运动类型判断，命中后仍进入 DoImpact(nullptr)。
	install((LPVOID)0x46D186, [](Register& r) {
		auto shot = (Projectile*)r.esi;
		if (auto map = ActiveMap(shot->mBoard); map && map->HasRelief())
			r.eip = map->BlocksShot(shot, (int)shot->mPosX + 30) ? 0x46D1D1 : 0x46D1E0;
	});
	install((LPVOID)0x46E91C, [](Register& r) {
		// UpdateMotion 已经用实际坡面修正弹影与投掷物，跳过原版的第二次固定 30 像素偏移。
		if (auto map = ActiveMap((Board*)r.ebx); map && map->HasRelief()) r.eip = 0x46E95A;
		else MapGridIndex<&Register::ebx, &Register::eax, &Register::edx, &Register::eax, 0x46E923>(r);
	});
	install((LPVOID)0x5279DB, MapGridIndex<&Register::ebx, &Register::edi, &Register::ebp, &Register::edx, 0x5279E3>);
	install((LPVOID)0x52E551, [](Register& r) {
		auto b = ((Zombie*)r.ebp)->mBoard;
		if (auto map = ActiveMap(b))
		{
			r.ecx = map->GroundIndex(b, r.eax, r.ecx);
			r.eip = 0x52E558;
		}
	});
	install((LPVOID)0x52FA01, [](Register& r) {
		auto b = (Board*)r.ebx;
		if (auto map = ActiveMap(b))
		{
			// 多层图的站立高度已进入 GetPosYBasedOnRow。原版会逐帧接近目标 Y，
			// 不再额外切换 HEIGHT_UP_TO_HIGH_GROUND 和固定 30 像素的 mAltitude。
			r.ecx = map->GroundIndex(b, map->HasRelief() ? -1 : r.eax, ((Zombie*)r.ebp)->mRow);
			r.edx = 0;
			r.eip = 0x52FA08;
		}
	});
	install((LPVOID)0x44D3E5, MapGraveStone<true>);
	install((LPVOID)0x44E0AA, MapGraveStone<false>);
	// 判断墓碑吞噬者的遮挡高度前，DrawGraveStone 还会独立检查一次 9×6。
	install((LPVOID)0x44D4D2, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.esi))
			r.eip = map->Contains(r.edx, ((GridItem*)r.ebp)->mGridY) ? 0x44D4E2 : 0x44D58E;
	});

	// 原版出怪先判定行能否使用，再按僵尸种类筛选。继续调用后者，避免水生僵尸出现在草地。
	install((LPVOID)0x416110, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ecx))
		{
			r.eax = map->Row(r.eax) != PLANTROW_DIRT;
			r.eip = Asm_Ret();
		}
	});
	install((LPVOID)0x40DB25, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.esi))
			r.eip = map->Row(r.ebp) == PLANTROW_DIRT ? 0x40DB4E : 0x40DB2A;
	});
	install((LPVOID)0x40DB44, MapRowEquals<&Register::esi, &Register::ebp, 0>);
	install((LPVOID)0x40DB71, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.esi))
		{
			r.edi = map->Row(r.ebp);
			r.eip = 0x40DB78;
		}
	});
	install((LPVOID)0x40DC50, [](Register& r) {
		auto b = (Board*)r.eax;
		auto map = ActiveMap(b);
		if (!map) return;
		r.eax = PickMapRow(b, *map, *(ZombieType*)(r.esp + 4));
		r.eip = Asm_Ret(4);
	});
	install((LPVOID)0x40DDC0, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.eax); map && !map->Contains(0, *(int*)(r.esp + 8)))
		{
			r.eax = 0;
			r.eip = Asm_Ret(8);
		}
	});
	// 原版小推车对象池容量独立于地图行数。
	install((LPVOID)0x40BC7A, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebp))
		{
			r.ebx = (int)map->mRows.data();
			r.eip = 0x40BC80;
		}
	});
	install((LPVOID)0x40BD1E, [](Register& r) {
		auto b = (Board*)r.ebp;
		if (auto map = ActiveMap(b))
			r.eip = r.edi < map->GetRows() && b->mLawnMowers.CanAlloc() ? 0x40BC80 : 0x40BD27;
	});
	// CutScene::UpdateIntro，保留原版跳过生存模式重新选卡的判断。
	install((LPVOID)0x43BE70, [](Register& r) {
		auto scene = (CutScene*)r.ebp;
		auto map = ActiveMap(scene->mBoard);
		if (!map || map->GetRows() <= MAX_GRID_SIZE_Y) return;
		if (!(gGame.mInfo->mFlags & MINIGAME_NO_MOWERS))
			UpdateMapMowerIntro(scene, *map, (const int*)0x6AA2AC);
		r.eip = 0x43BEE8;
	});
	install((LPVOID)0x458E86, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.eax); map && (unsigned)r.ecx >= MAX_GRID_SIZE_Y)
		{
			if (map->Contains(0, r.ecx)) map->mMowered[r.ecx] = r.edx;
			r.eip = 0x458E8D;
		}
	});
	// mPlantRow 的内联读取。向上、向下换行的僵尸会额外访问相邻行。
	install((LPVOID)0x45809B, MapRowEquals<&Register::ebx, &Register::esi, 2>);
	install((LPVOID)0x458966, MapRowEquals<&Register::edx, &Register::ecx, 2>);
	install((LPVOID)0x45F2E0, MapRowEquals<&Register::eax, &Register::esi, 0>);
	install((LPVOID)0x45F317, MapRowEquals<&Register::eax, &Register::ebx, 0>);
	install((LPVOID)0x45F39C, MapRowEquals<&Register::eax, &Register::ecx, 0>);
	install((LPVOID)0x45F428, MapRowEquals<&Register::eax, &Register::ecx, 0>);
	install((LPVOID)0x46D608, MapRowEquals<&Register::edx, &Register::ecx, 2>);
	install((LPVOID)0x52440D, MapRowEquals<&Register::eax, &Register::ecx, 2>);
	install((LPVOID)0x525BAE, MapRowEquals<&Register::edx, &Register::ecx, 2>);
	install((LPVOID)0x52878F, MapRowEquals<&Register::esi, &Register::eax, 0>);
	install((LPVOID)0x52879E, MapRowEquals<&Register::esi, &Register::eax, 0>);
	install((LPVOID)0x5287B1, MapRowEquals<&Register::esi, &Register::eax, 2>);
	install((LPVOID)0x528ABA, MapRowEquals<&Register::ecx, &Register::eax, 0>);
	install((LPVOID)0x528AC9, MapRowEquals<&Register::ecx, &Register::eax, 0>);
	install((LPVOID)0x528ADB, MapRowEquals<&Register::ecx, &Register::eax, -1>);
	install((LPVOID)0x52B81E, MapRowEquals<&Register::ecx, &Register::eax, 2>);
	install((LPVOID)0x52B84F, MapRowEquals<&Register::ecx, &Register::esi, 0>);
	install((LPVOID)0x52B892, MapRowEquals<&Register::ecx, &Register::edx, 0>);
	install((LPVOID)0x532B02, MapRowEquals<&Register::ecx, &Register::eax, 2>);
	install((LPVOID)0x5335B9, MapRowEquals<&Register::edx, &Register::edi, 2>);
	install((LPVOID)0x52B859, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ecx))
		{
			r.ebp = map->Row(r.eax - 1);
			r.eip = 0x52B860;
		}
	});
	install((LPVOID)0x52B89C, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ecx))
		{
			r.eax = map->Row(r.eax + 1);
			r.eip = 0x52B8A3;
		}
	});

	// Board::UpdateIce 已将行号与绘制顺序加一。替换行指针与结束条件，其余逻辑沿用原版。
	install((LPVOID)0x414254, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebx))
		{
			int row = *(int*)(r.esp + 0x10);
			r.eip = 0x414266;
			if (!map->Contains(0, row)) return;
			*(int*)(r.esp + 0x14) = r.eax;
			r.ebp = (int)&map->IceTimer(row);
			r.eip = 0x414121;
		}
	});
	// 冰面融化后把起点移到本关的右边界，并让原版回收已有粒子。
	install((LPVOID)0x414171, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebx))
		{
			*(int*)(r.ebp - 0x18) = map->RightEdge();
			r.eip = r.esi ? 0x41417E : 0x414246;
		}
	});
	// 原版固定取第九列的地面高度。斜坡上按冰道左端所在列定位。
	install((LPVOID)0x414194, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebx))
		{
			int x = *(int*)(r.esp + 0x1C);
			r.ecx = x < map->mViewX ? 0 : map->Column(x - map->mViewX);
			r.eip = 0x414199;
		}
	});

	// CanAddBobSled 在整张地图查找足够长的冰道。原版要求至少铺设 100 像素。
	install((LPVOID)0x40DD90, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.eax))
		{
			r.eax = 0;
			for (int y = 0; y < map->GetRows(); ++y)
			{
				if (map->IceTimer(y) > 0 && map->IceMinX(y) < map->RightEdge() - 100)
				{
					r.eax = 1;
					break;
				}
			}
			r.eip = Asm_Ret();
		}
	});
	install((LPVOID)0x416140, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ecx))
		{
			// 1051 Board::DrawIce 读取的 IMAGE_ICE 和 IMAGE_ICE_CAP。
			DrawMapIce(*map, r.eax, *(Sexy::Graphics**)(r.esp + 4),
				*(Sexy::Image**)0x6A7788, *(Sexy::Image**)0x6A79A0);
			r.eip = Asm_Ret(4);
		}
	});

	// 冰道和火焰只把额外行放到扩展数组。原有六行的读写和存档保持不变。
	install((LPVOID)0x40DBED, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.esi); map && r.ebp >= MAX_GRID_SIZE_Y)
			r.eip = map->IceTimer(r.ebp) ? 0x40DBF7 : 0x40DC37;
	});
	install((LPVOID)0x40DFC0, [](Register& r) {
		auto b = (Board*)r.esi;
		if (auto map = ActiveMap(b))
		{
			int row = r.eax;
			r.eax = 0;
			if (map->Contains(0, row))
			{
				int x = map->IceMinX(row);
				int timer = map->IceTimer(row);
				r.eax = timer > 0 && x <= map->RightEdge() - 50 &&
					*(int*)(r.esp + 4) >= map->Column(x + 12 - map->mViewX);
			}
			r.eip = Asm_Ret(4);
		}
	});
	install((LPVOID)0x466985, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.eax); map && (unsigned)r.edx >= MAX_GRID_SIZE_Y)
		{
			if (map->Contains(0, r.edx)) map->IceTimer(r.edx) = 20;
			r.eip = 0x466990;
		}
	});
	install((LPVOID)0x5281DB, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.edx); map && (unsigned)r.ecx >= MAX_GRID_SIZE_Y)
		{
			if (!map->Contains(0, r.ecx))
			{
				r.eip = 0x52822D;
				return;
			}
			int& timer = map->IceTimer(r.ecx);
			r.eax = (std::max)(500, timer);
			r.ecx = (int)&timer;
			r.eip = 0x5281F5;
		}
	});
	// fild 的两个浮点操作数仍由原版压栈，替换寻址用的索引。
	install((LPVOID)0x528203, [](Register& r) {
		auto b = ((Zombie*)r.esi)->mBoard;
		if (auto map = ActiveMap(b); map && r.eax >= MAX_GRID_SIZE_Y)
			r.eax = ((uintptr_t)&map->IceMinX(r.eax) - (uintptr_t)b->mIceMinX) / 4;
	});
	install((LPVOID)0x52A890, [](Register& r) {
		auto b = (Board*)r.edx;
		if (auto map = ActiveMap(b))
		{
			r.eip = 0x52A8D6;
			if (!map->Contains(0, r.ecx)) return;
			int& x = map->IceMinX(r.ecx);
			int& timer = map->IceTimer(r.ecx);
			x = (std::min)(timer > 0 ? x : map->RightEdge(), r.eax);
			if (r.eax < map->RightEdge())
				timer = 3000;
		}
	});
	install((LPVOID)0x41D450, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebx); map && !map->Contains(0, *(int*)(r.esp + 4)))
			r.eip = Asm_Ret(4);
	});
	install((LPVOID)0x41D479, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebx); map && r.esi >= MAX_GRID_SIZE_Y)
		{
			r.ebp = (int)&map->mFwoosh[r.esi * 12];
			r.eip = 0x41D480;
		}
	});
	install((LPVOID)0x41D711, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.ebx); map && map->GetRows() > MAX_GRID_SIZE_Y)
		{
			auto& row = *(int*)(r.esp + 0x10);
			auto& ptr = *(int*)(r.esp + 0x0C);
			if (row == 1 && ptr == (int)&gGame.mBoard->mFwooshID[MAX_GRID_SIZE_Y - 1][0])
			{
				ptr = (int)&map->mFwoosh[(MAX_GRID_SIZE_Y - 1) * 12];
				row += map->GetRows() - MAX_GRID_SIZE_Y;
			}
		}
	});

	// 右边界跟随整张地图，不随镜头移动。保留左边界、喷雾寿命、碰撞和死亡回调。
	install((LPVOID)0x46CE9D, [](Register& r) {
		auto shot = (Projectile*)r.ebp;
		if (auto map = ActiveMap(shot->mBoard))
			r.eip = shot->mPosX > map->RightEdge() ? 0x46D047 :
				map->BlocksShot(shot, (int)shot->mPosX + 30) ? 0x46D04E : 0x46CEB1;
	});
	// 杨桃的星星还会单独判定上下界。上下各保留原版草地的 40、20 像素余量。
	install((LPVOID)0x46CF74, [](Register& r) {
		auto shot = (Projectile*)r.ebp;
		if (auto map = ActiveMap(shot->mBoard))
			r.eip = shot->mPosY < map->mViewY - 40 || shot->mPosY > map->BottomEdge() ? 0x46D047 : 0x46CF9C;
	});
	// Board::UpdateSunSpawning 已抽好 100..649 的横坐标，保留原版抽样次数。
	// 只在生成时使用当前视口。阳光开始下落后和其他场地对象一样留在原地。
	install((LPVOID)0x413BEA, [](Register& r) {
		if (auto map = ActiveMap((Board*)r.esi))
		{
			auto& x = *(int*)r.esp;
			auto& y = *(int*)(r.esp + 4);
			int width = map->GetVisibleWidth();
			x = map->mViewX + map->GetCameraX() + (x - 40) * width / 720;
			y = map->mViewY + map->GetCameraY() - 20;
		}
	});
	install((LPVOID)0x43071E, [](Register& r) {
		auto coin = (Coin*)r.ebp;
		if (auto map = ActiveMap(coin->mBoard); map && IsMapSun(coin))
		{
			// 原版落点在草坪顶边以下 220..469 像素，按可见草坪高度换算。
			int top = map->mViewY + map->GetCameraY();
			int bottom = top + map->GetVisibleHeight();
			float x = coin->mPosX + coin->mWidth / 2 - map->mViewX;
			int first = map->mViewY + (int)map->GetRowY(x, 0);
			int last = map->mViewY + (int)map->GetRowY(x, map->GetRows());
			if (first < bottom && last > top)
			{
				top = (std::max)(top, first);
				bottom = (std::min)(bottom, last);
			}
			r.eax = top + (220 + r.eax) * (bottom - top) / 500;
			if (map->HasRelief()) r.eax = map->mViewY + map->LandingY(x, r.eax - map->mViewY);
			r.eip = 0x430723;
		}
	});
	// 普通掉落物原版的 80..521 限制会把第七、八行的战利品吸回上方。
	install((LPVOID)0x4307EC, [](Register& r) {
		auto coin = (Coin*)r.ebp;
		if (auto map = ActiveMap(coin->mBoard))
		{
			float x = coin->mPosX + coin->mWidth / 2 - map->mViewX;
			int first = map->mViewY + (int)map->GetRowY(x, 0);
			int last = map->mViewY + (int)map->GetRowY(x, map->GetRows());
			coin->mGroundY = std::clamp(r.eax, first, (std::max)(first, last - 59));
			if (map->HasRelief()) coin->mGroundY = map->mViewY + map->LandingY(x, coin->mGroundY - map->mViewY);
			r.eip = 0x43080A;
		}
	});
	// 掉落阳光和金币的反弹边界。原版随后还会减去对象宽度。
	install((LPVOID)0x430B52, [](Register& r) {
		if (auto map = ActiveMap(((Coin*)r.ebp)->mBoard))
		{
			r.eax = map->RightEdge();
			r.eip = 0x430B57;
		}
	});
	install((LPVOID)0x458A34, [](Register& r) {
		auto mower = (LawnMower*)r.ebp;
		if (auto map = ActiveMap(mower->mBoard))
			r.eip = mower->mPosX > map->RightEdge() ? 0x458A44 : 0x458A4B;
	});
	// 魅惑和其他反向行走的僵尸，保留 50 像素缓冲区。原版已判断行走方向。
	install((LPVOID)0x52B290, [](Register& r) {
		auto z = (Zombie*)r.esi;
		if (auto map = ActiveMap(z->mBoard))
			r.eip = z->mPosX > map->RightEdge() + 50 ? 0x52B2A0 : 0x52B2A9;
	});
	install((LPVOID)0x52AD86, [](Register& r) {
		auto z = (Zombie*)r.esi;
		if (auto map = ActiveMap(z->mBoard))
		{
			z->mPosX += 10.0f;
			r.eip = z->mX > map->RightEdge() + 50 ? 0x52AD9B : 0x52ADA6;
		}
	});
	install((LPVOID)0x40DF48, [](Register& r) {
		auto z = (Zombie*)r.ecx;
		if (auto map = ActiveMap(z->mBoard))
			r.eip = z->mPosX > map->RightEdge() - 80 ? 0x40DF58 : 0x40DF5D;
	});
	install((LPVOID)0x531BEC, [](Register& r) {
		if (auto map = ActiveMap(((Zombie*)r.esi)->mBoard))
			r.eip = *(int*)(r.esp + 8) > map->RightEdge() ? 0x531AB6 : 0x531BFA;
	});
	install((LPVOID)0x46208E, [](Register& r) {
		if (auto map = ActiveMap(((Zombie*)r.ebx)->mBoard))
			r.eip = *(int*)(r.esp + 0x28) > map->RightEdge() ? 0x46218F : 0x46209C;
	});
	install((LPVOID)0x462D48, [](Register& r) {
		auto plant = (Plant*)r.edi;
		if (auto map = ActiveMap(plant->mBoard))
		{
			plant->mX = r.eax;
			r.eip = r.eax > map->RightEdge() ? 0x462D52 : 0x462D58;
		}
	});
	install((LPVOID)0x468176, [](Register& r) {
		if (auto map = ActiveMap(((Plant*)r.ecx)->mBoard))
		{
			r.edx = ((Plant*)r.ecx)->mX + 60;
			r.esi = ((Plant*)r.ecx)->mY;
			r.ecx = ((Plant*)r.ecx)->mHeight;
			*(int*)r.eax = r.edx;
			r.edi = map->RightEdge();
			r.eip = 0x468189;
		}
	});
	// 撑杆、冰车、投石车和巨人会在普通出生点之后再次设置横坐标。
	install((LPVOID)0x5225A4, MapSpawnX<-20>);
	install((LPVOID)0x522CE0, MapSpawnX<70>);
	install((LPVOID)0x522DF4, MapSpawnX<0>);
	install((LPVOID)0x522E96, MapSpawnX<25>);
	install((LPVOID)0x523D3D, MapSpawnX<45>);
	// 雪橇队员会使用队长的坐标，只移动队长。
	install((LPVOID)0x52310D, [](Register& r) {
		auto z = (Zombie*)r.edi;
		if (auto map = SpawnMap(z)) z->mPosX = (float)map->RightEdge() + 80;
	});
	install((LPVOID)0x523E4E, [](Register& r) {
		auto z = (Zombie*)r.edi;
		if (z->mZombieType == ZOMBIE_FLAG)
			if (auto map = SpawnMap(z)) z->mPosX = (float)map->RightEdge();
	});
}
}
