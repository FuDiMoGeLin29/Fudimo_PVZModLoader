#pragma once

namespace
{
// 1051 会内联 StageIsNight、StageHasPool、StageHasRoof 等判断。
// 只换算 mov 取出的临时值，Board、Mod 回调、底图绘制和存档始终使用真实类型。
static_assert(offsetof(Board, mBackground) == 0x554C);
using BackgroundRegister = int32_t Register::*;

template<BackgroundRegister Value>
void __stdcall ReadTerrain(Register& reg)
{
	int& type = reg.*Value;
	if (type >= NUM_BACKGROUND_TYPES) type = ModResourceManager::GetTerrain(type);
}

// 自定义水路的位置来自最终选中的地图，不能用底图编号推断。
const MiniGameMap* WaterMap(int type)
{
	const auto* background = ModResourceManager::GetBackgroundMap(type);
	if (!background && ModResourceManager::GetBackgroundSettings(type).mTerrain != BACKGROUND_CUSTOM) return nullptr;
	if (const auto* current = MiniGameManager::GetCurrentMap(type)) return current;
	return background;
}

template<BackgroundRegister Value, bool Surface = false>
void __stdcall ReadWaterTerrain(Register& reg)
{
	int& type = reg.*Value;
	if (type < NUM_BACKGROUND_TYPES) return;
	const auto* map = WaterMap(type);
	type = ModResourceManager::GetTerrain(type);
	if (!map) return;
	// 原版水面特效固定在第 3、4 行。自定义地表由选中的 DrawMap 负责绘制。
	bool night = type == BACKGROUND_2_NIGHT || type == BACKGROUND_4_FOG || type == BACKGROUND_6_BOSS;
	if (!Surface && map->HasPool()) type = night ? BACKGROUND_4_FOG : BACKGROUND_3_POOL;
	else type = night ? BACKGROUND_2_NIGHT : BACKGROUND_1_DAY;
}

// 下列 cmp 之后只有 je、jne 或 sete 使用比较结果。保留其他标志及原版模式限制。
template<BackgroundRegister Source, BackgroundType Terrain, bool Override = true>
void __stdcall CompareTerrain(Register& reg)
{
	auto board = (Board*)(reg.*Source);
	int type = board->mBackground;
	int enabled = -1;
	if constexpr (Override && (Terrain == BACKGROUND_4_FOG || Terrain == BACKGROUND_2_NIGHT))
	{
		const auto* game = board->mApp ? ModResourceManager::GetMiniGame(board->mApp->mGameMode) : nullptr;
		if (game) enabled = Terrain == BACKGROUND_4_FOG ? game->mSettings.mFog : game->mSettings.mGraveStones;
		else if (type >= NUM_BACKGROUND_TYPES)
		{
			const auto& settings = ModResourceManager::GetBackgroundSettings(type);
			enabled = Terrain == BACKGROUND_4_FOG ? settings.mFog : settings.mGraveStones;
		}
	}
	if constexpr (Terrain == BACKGROUND_3_POOL)
	{
		if (type >= NUM_BACKGROUND_TYPES && WaterMap(type)) enabled = 0;
	}
	if (enabled < 0 && type < NUM_BACKGROUND_TYPES) return;
	bool equal = enabled >= 0 ? enabled != 0 : ModResourceManager::GetTerrain(type) == Terrain;
	reg.eflags = (reg.eflags & ~0x40) | (equal ? 0x40 : 0);
}

bool InstallBackgroundRules()
{
	bool success = true;
	auto install = [&](HookCallBack callback, std::initializer_list<int> sites) {
		for (int address : sites)
			if (HookBegin((LPVOID)address, callback, OriginalCodeLocation_Front) != ErrorOk) success = false;
	};

	// 这些位置均为 mov reg, [board + 0x554C]。跳过花园专用判断和 DrawBackdrop 的选图分支。
	install(ReadTerrain<&Register::eax>, {
		0x40B184, 0x412D09, 0x413A70, // 场地初始化、种植、阳光
		0x41C010, 0x41C0B0, 0x41C77A,           // 昼夜、屋顶、行坐标
		0x41CC95, 0x41CCBE, 0x41CD10, 0x41CD23,
		0x42573F, 0x425775, 0x4304F8,
		0x439217, 0x439431, 0x4397DD, 0x43B0FE, // 开场
		0x44D976, 0x45807D, 0x45DE85, 0x48579F, // 小推车、植物、选卡
		0x51E6F6, 0x52701E, 0x52CC2B, 0x53405F, 0x534135, 0x5347C0
	});
	install(ReadTerrain<&Register::ecx>, {
		0x416E5B, 0x417C80, 0x417CF0, 0x43B749, 0x44DA22, 0x484105, 0x52A865, 0x534734
	});
	install(ReadTerrain<&Register::ebx>, { 0x46C805, 0x46E95A, 0x527A25 });
	install(ReadTerrain<&Register::esi>, { 0x41C5A5 });
	install(ReadWaterTerrain<&Register::eax>, { 0x41C0D0, 0x42572B, 0x43941E, 0x439802, 0x43A538, 0x485719, 0x5348E2 });
	install(ReadWaterTerrain<&Register::ecx>, { 0x531D43 });
	install(ReadWaterTerrain<&Register::eax, true>, { 0x415F77, 0x41653F });

	// GetPosYBasedOnRow 的 mov 已在自定义地图入口的覆盖区内。在紧接的 cmp 之前换算。
	if (HookBegin((LPVOID)0x41C6CA, ReadTerrain<&Register::eax>) != ErrorOk) success = false;

	install(CompareTerrain<&Register::ebp, BACKGROUND_4_FOG>, { 0x40AE2C, 0x40B93D, 0x41A281, 0x41A61A, 0x41AA9E });
	install(CompareTerrain<&Register::esi, BACKGROUND_4_FOG>, { 0x415989, 0x43AF9A });
	install(CompareTerrain<&Register::edx, BACKGROUND_4_FOG>, { 0x416EBB, 0x41C1A3 });
	install(CompareTerrain<&Register::ecx, BACKGROUND_4_FOG>, { 0x45B870 });
	install(CompareTerrain<&Register::eax, BACKGROUND_4_FOG>, { 0x4840F1 });
	install(CompareTerrain<&Register::esi, BACKGROUND_2_NIGHT>, { 0x40A89E }); // 初始墓碑
	install(CompareTerrain<&Register::edx, BACKGROUND_2_NIGHT>, { 0x41C0A2 });
	install(CompareTerrain<&Register::edx, BACKGROUND_2_NIGHT, false>, { 0x426943 });
	install(CompareTerrain<&Register::ebp, BACKGROUND_3_POOL>, { 0x415FC1 }); // 白天水面反光
	return success;
}
}
