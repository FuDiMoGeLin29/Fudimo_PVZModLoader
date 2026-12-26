#include "../PVZ/PVZ.h"
#include "NewPlantNeedManager.h"
#include "HookInstaller.h"

namespace NewPlantNeedManager
{
	static NewTypeTable<INewPottedPlantNeed, ModType::PottedPlantNeed, PLANTNEED_PHONOGRAPH + 1> gNeeds;

	static constexpr int FIRST_TOOL = GRIDITEM_STATE_BRAIN_SQUISHED + 1;
	static NewTypeTable<INewZenTool, ModType::ZenTool, FIRST_TOOL> gTools;
	static std::vector<GridItemState> gBaseTools;

	GridItemState Register(INewZenTool* tool, ModInformation* mod)
	{
		if (!tool || !mod || tool->GetVTableVersion() != 1) return (GridItemState)-1;
		ModResourceFiles::Scope scope(*mod);
		auto base = tool->GetBaseTool();
		if (base != GRIDITEM_STATE_NORMAL &&
			(base < GRIDITEM_STATE_ZEN_TOOL_WATERING_CAN || base > GRIDITEM_STATE_ZEN_TOOL_PHONOGRAPH))
			return (GridItemState)-1;
		int type = gTools.Register(mod, tool);
		if (type >= 0) gBaseTools.push_back(base);
		return (GridItemState)type;
	}

	bool CanUse(ZenGarden* garden, Plant* plant, GridItemState type)
	{
		auto e = gTools.Find(type);
		if (!e || !garden || !plant || plant->mDead || !garden->mBoard || plant->mBoard != garden->mBoard ||
			!garden->mApp || garden->mApp->mGameMode != GAMEMODE_CHALLENGE_ZEN_GARDEN) return false;
		auto player = garden->mApp->mPlayerInfo;
		if (!player || (unsigned)plant->mPottedPlantIndex >= MAX_POTTED_PLANTS ||
			plant->mPottedPlantIndex >= player->mNumPottedPlants ||
			player->mPottedPlant[plant->mPottedPlantIndex].mWhichZenGarden != garden->mGardenType) return false;
		ModResourceFiles::Scope scope(*e->mMod);
		return e->mObject->CanUseOn(garden, plant);
	}

	void InitializeTool(GridItem* tool, Plant* plant)
	{
		if (auto e = gTools.Find(tool->mGridItemState))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->Initialize(tool, plant);
		}
	}

	void DrawTool(GridItem* tool, Sexy::Graphics* g)
	{
		if (auto e = gTools.Find(tool->mGridItemState))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			g->PushState();
			e->mObject->Draw(tool, g);
			g->PopState();
		}
	}

	static void __stdcall UpdateTool(HookAsm::Register& r)
	{
		auto tool = (GridItem*)r.eax;
		if (tool->mGridItemState < FIRST_TOOL) return;
		r.eip = Asm_Ret(0);
		if (tool->mDead) return;
		if (auto e = gTools.Find(tool->mGridItemState))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			if (tool->mGridItemCounter < INT_MAX) ++tool->mGridItemCounter;
			if (!e->mObject->Update(tool) || tool->mDead) return;
			auto garden = (ZenGarden*)r.edi;
			garden->DoFeedingTool((int)tool->mPosX, (int)tool->mPosY, tool->mGridItemState);
		}
		if (!tool->mDead) tool->GridItemDie();
	}

	PottedPlantNeed Register(INewPottedPlantNeed* need, ModInformation* mod)
	{
		int type = gNeeds.Register(mod, need, true);
		return type < 0 ? PLANTNEED_NONE : (PottedPlantNeed)type;
	}

	PottedPlantNeed SavedType(PottedPlantNeed type) { return gNeeds.SavedType(type); }
	PottedPlantNeed RestoreType(PottedPlantNeed type) { return gNeeds.RestoreType(type); }

	bool Init()
	{
		using R = HookAsm::Register;
		DataArrayHooks::Installer hooks;
		// 即使本次没有安装原 Mod，也保留玩家文件中未识别的负编号，不显示空白气泡。
		hooks.Add(0x51EA30, [](R& r) {
			auto pot = (PottedPlant*)r.esi;
			auto type = pot->mPlantNeed;
			if ((unsigned)type <= PLANTNEED_PHONOGRAPH) return;
			r.eax = PLANTNEED_NONE;
			if (auto e = gNeeds.Find(type))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				if (e->mObject->IsActive(pot)) r.eax = type;
			}
			r.eip = Asm_Ret(0);
		});
		hooks.Add(0x51E9B9, [](R& r) {
			if ((unsigned)((PottedPlant*)r.esi)->mPlantNeed > PLANTNEED_PHONOGRAPH) r.eip = 0x51EA09;
		}, OriginalCodeLocation_Front);
		if (gNeeds.Empty() && gTools.Empty()) return hooks.Finish();
		if (!gTools.Empty()) hooks.Add(0x520AC0, UpdateTool);
		hooks.Add(0x521F72, [](R& r) {
			if (auto e = gNeeds.Find(r.esi))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				auto g = (Sexy::Graphics*)r.edi;
				g->PushState();
				e->mObject->DrawIcon(g, 61, 7);
				g->PopState();
				r.eip = 0x521FC6;
			}
		});
		// 金水壶逐株判定，单独经过范围灌溉分支。
		hooks.Add(0x51F324, [](R& r) {
			if (auto e = gNeeds.Find(r.eax))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				auto garden = (ZenGarden*)r.edi;
				auto plant = (Plant*)r.ebx;
				if (e->mObject->AcceptTool(garden, plant, GRIDITEM_STATE_ZEN_TOOL_GOLD_WATERING_CAN))
					garden->PlantFulfillNeed(plant);
				r.eip = 0x51F331;
			}
		});
		hooks.Add(0x51F3F8, [](R& r) {
			auto garden = *(ZenGarden**)(r.ebp + 8);
			auto plant = (Plant*)r.edi;
			auto& tool = *(GridItemState*)(r.ebp + 0x14);
			auto custom = gTools.Find(tool);
			if (custom)
			{
				ModResourceFiles::Scope scope(*custom->mMod);
				if (!CanUse(garden, plant, tool) || !custom->mObject->Apply(garden, plant) || plant->mDead)
				{
					r.ebx = GRIDITEM_STATE_ZEN_TOOL_FERTILIZER;
					r.eip = 0x51F453;
					return;
				}
			}
			if (auto e = gNeeds.Find(r.eax))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				r.ebx = GRIDITEM_STATE_ZEN_TOOL_FERTILIZER;
				r.eip = e->mObject->AcceptTool(garden, plant, tool) && !plant->mDead ? 0x51F448 : 0x51F453;
			}
			else if (custom)
				tool = gBaseTools[tool - FIRST_TOOL]; // 只改本次调用的参数副本，保留物品的真实编号。
		});
		hooks.Add(0x51E12A, [](R& r) {
			auto pot = (PottedPlant*)r.edi;
			if (auto e = gNeeds.Find(pot->mPlantNeed))
			{
				ModResourceFiles::Scope scope(*e->mMod);
				e->mObject->OnFulfilled((ZenGarden*)r.ebp, (Plant*)r.esi, pot);
			}
		}, OriginalCodeLocation_Front);
		return hooks.Finish();
	}
}
