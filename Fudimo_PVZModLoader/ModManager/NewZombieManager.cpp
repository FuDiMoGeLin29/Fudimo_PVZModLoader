#include "NewZombieManager.h"
#include <malloc.h>
#include <map>
#include <algorithm>
#include "ModManager.h"
#include "../PatchFunction.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "../ModInterface/INewZombie.h"

static_assert(sizeof(ZombieDefinition) == 0x1C && NUM_ZOMBIE_TYPES == 33);
static_assert(offsetof(Board, mZombieAllowed) == 0x54D4);
static_assert(sizeof(ZombieAllowedLevels) == 51 * sizeof(int));

static int gZombieTypeCount = NUM_ZOMBIE_TYPES;
static std::vector<ZombieDefinition> gNewZombieDefinition;
static std::vector<ZombieAllowedLevels> gNewZombieAllowedLevels;
static std::vector<ZombieType> gBaseZombieType;
static std::vector<std::string> gZombieNames;
static std::vector<unsigned char> gZombieDefeated;
static std::vector<ZombieType> gAlmanacZombies;
static std::map<Board*, std::vector<unsigned char>> gExtraZombieAllowed;

// 1051 的两组计数在内存里首尾相接。Mod 局部变量的大小不能随注册数量变化。
// 只登记正常构造的 Mod 对象，游戏自己在 PickZombieWaves 中扩过栈的参数仍直接使用。
static_assert(offsetof(ZombiePicker, mZombieTypeCount) == 8 && sizeof(ZombiePicker) == 0x110);
static std::map<const ZombiePicker*, std::vector<int>> gModPickers;

static int* PickerBuffer(const ZombiePicker* picker)
{
	auto it = gModPickers.find(picker);
	auto original = reinterpret_cast<int*>(const_cast<ZombiePicker*>(picker));
	if (it == gModPickers.end() || gZombieTypeCount == NUM_ZOMBIE_TYPES) return original;
	auto& data = it->second;
	if (data.empty())
	{
		// 也允许 Mod 在注册阶段先构造，所有僵尸注册完毕后再使用。
		data.resize(2 + 2 * gZombieTypeCount);
		std::copy_n(picker->mZombieTypeCount, NUM_ZOMBIE_TYPES, data.data() + 2);
		std::copy_n(picker->mAllWavesZombieTypeCount, NUM_ZOMBIE_TYPES, data.data() + 2 + gZombieTypeCount);
	}
	return data.data();
}

namespace PVZArray
{
	extern "C" MODLOADOR_API int GetZombieTypeCount()
	{
		return gZombieTypeCount;
	}

	extern "C" MODLOADOR_API void InitModZombiePicker(ZombiePicker* picker, const ZombiePicker* other)
	{
		// 只登记由 SDK 构造的对象。赋值的目标可能是游戏已经扩容的栈内对象。
		if (!other)
		{
			gModPickers.try_emplace(picker);
			*picker = {};
			return;
		}
		if (picker == other) return;
		picker->mZombieCount = other->mZombieCount;
		picker->mZombiePoints = other->mZombiePoints;
		std::copy_n(PickerBuffer(other) + 2, 2 * gZombieTypeCount, PickerBuffer(picker) + 2);
	}

	extern "C" MODLOADOR_API void FreeModZombiePicker(ZombiePicker* picker)
	{
		gModPickers.erase(picker);
	}

	extern "C" MODLOADOR_API ZombiePicker* PrepareZombiePicker(ZombiePicker* picker)
	{
		int* data = PickerBuffer(picker);
		if (data && data != (int*)picker)
		{
			data[0] = picker->mZombieCount;
			data[1] = picker->mZombiePoints;
		}
		return reinterpret_cast<ZombiePicker*>(data);
	}
}

// 与 Board::CanZombieSpawnOnLevel 的两处读取使用同一张表。
ZombieAllowedLevels* NewZombieManager::GetAllowedLevels(int type)
{
	if ((unsigned)type >= (unsigned)gZombieTypeCount) return nullptr;
	if (!gNewZombieAllowedLevels.empty()) return &gNewZombieAllowedLevels[type];
	return reinterpret_cast<ZombieAllowedLevels*>(0x6A35B0) + type;
}

int* NewZombieManager::GetPickerCount(const ZombiePicker* picker, int type, bool allWaves)
{
	if ((unsigned)type >= (unsigned)gZombieTypeCount) return nullptr;
	return PickerBuffer(picker) + 2 + (allWaves ? gZombieTypeCount : 0) + type;
}

static void ResetPickerWave(ZombiePicker* picker)
{
	std::fill_n(PickerBuffer(picker), 2 + gZombieTypeCount, 0);
	picker->mZombieCount = picker->mZombiePoints = 0;
}

static void ResetPickerTotals(ZombiePicker* picker)
{
	std::fill_n(PickerBuffer(picker) + 2 + gZombieTypeCount, gZombieTypeCount, 0);
}

std::vector<unsigned char>& NewZombieManager::GetExtraZombieAllowed(Board* theBoard)
{
	auto& aAllowed = gExtraZombieAllowed[theBoard];
	if (aAllowed.empty() && gZombieTypeCount > (int)sizeof(Board::mZombieAllowed))
	{
		aAllowed.resize(gZombieTypeCount - sizeof(Board::mZombieAllowed));
	}
	return aAllowed;
}

// 1051 inlines this loop. Only the first 100 flags belong to Board itself.
void Challenge::InitZombieWavesFromList(ZombieType* theZombieList, int theListLength)
{
	if (!mBoard || !theZombieList)
		return;

	for (int i = 0; i < theListLength; ++i)
	{
		const int aType = theZombieList[i];
		if (aType < 0 || aType >= gZombieTypeCount)
			continue;
		if (aType < (int)sizeof(mBoard->mZombieAllowed))
		{
			mBoard->mZombieAllowed[aType] = true;
		}
		else
		{
			auto& anExtra = NewZombieManager::GetExtraZombieAllowed(mBoard);
			const size_t anIndex = aType - sizeof(mBoard->mZombieAllowed);
			if (anIndex < anExtra.size())
				anExtra[anIndex] = 1;
		}
	}
}

void NewZombieManager::FreeExtraZombieAllowed(Board* theBoard)
{
	gExtraZombieAllowed.erase(theBoard);
}

static void CheckZombieHook(HookError theError)
{
	if (theError != ErrorOk)
	{
		MessageBoxA(nullptr, "初始化僵尸出怪表失败，请检查游戏版本及其他 Mod。", "错误", MB_ICONERROR | MB_OK);
		exit(1);
	}
}

static void InitZombieAllowed()
{
	//原版清空 Board::mZombieAllowed 时也要清空上一次的扩展部分。
	CheckZombieHook(HookBegin((LPVOID)0x40ABB9, [](Register& reg) {
		NewZombieManager::FreeExtraZombieAllowed((Board*)reg.edi);
		}));

	//InitZombieWavesForLevel 写入，PickZombieType 读取。前 100 种仍由原指令处理。
	CheckZombieHook(HookBegin((LPVOID)0x40AB97, [](Register& reg) {
		if (reg.esi >= (int)sizeof(Board::mZombieAllowed))
		{
			auto& aAllowed = NewZombieManager::GetExtraZombieAllowed((Board*)reg.edi);
			aAllowed[reg.esi - sizeof(Board::mZombieAllowed)] = reg.al;
			reg.eip = 0x40AB9E;
		}
		}));
	CheckZombieHook(HookBegin((LPVOID)0x40D8C0, [](Register& reg) {
		if (reg.ebp >= (int)sizeof(Board::mZombieAllowed))
		{
			auto& aAllowed = NewZombieManager::GetExtraZombieAllowed((Board*)reg.esi);
			//后面是 lea、mov 和 je，只需要恢复 cmp 产生的零标志。
			constexpr int ZF = 0x40;
			if (aAllowed[reg.ebp - sizeof(Board::mZombieAllowed)])
			{
				reg.eflags &= ~ZF;
			}
			else
			{
				reg.eflags |= ZF;
			}
			reg.eip = 0x40D8C8;
		}
		}));
}

static void InitZombieTypeCount()
{
	//原版 cmp 的立即数会符号扩展，超过 127 时连同 jl 改用完整的 int 比较。
	if (gZombieTypeCount <= 127)
	{
		for (DWORD aAddress : { 0x40ABA3, 0x40D75A, 0x4092CE, 0x40DA95, 0x43A67B })
		{
			WriteMemoryType(aAddress, (BYTE)gZombieTypeCount);
		}
		return;
	}

	CheckZombieHook(HookBegin((LPVOID)0x40ABA1, [](Register& reg) {
		reg.eip = reg.esi < gZombieTypeCount ? 0x40AB90 : 0x40ABA6;
		}, OriginalCodeLocation_Without));
	CheckZombieHook(HookBegin((LPVOID)0x40D758, [](Register& reg) {
		reg.eip = reg.eax < gZombieTypeCount ? 0x40D720 : 0x40D75D;
		}, OriginalCodeLocation_Without));
	CheckZombieHook(HookBegin((LPVOID)0x4092CC, [](Register& reg) {
		reg.eip = reg.esi < gZombieTypeCount ? 0x4092A0 : 0x4092D1;
		}, OriginalCodeLocation_Without));
	CheckZombieHook(HookBegin((LPVOID)0x40DA93, [](Register& reg) {
		reg.eip = reg.ebp < gZombieTypeCount ? 0x40D8B0 : 0x40DA9C;
		}, OriginalCodeLocation_Without));
	CheckZombieHook(HookBegin((LPVOID)0x43A679, [](Register& reg) {
		reg.eip = reg.esi < gZombieTypeCount ? 0x43A625 : 0x43A67E;
		}, OriginalCodeLocation_Without));
}

//原版直接 sub esp。扩栈跨页时先让编译器逐页探测，避免越过 Windows 栈保护页。
static __declspec(noinline) void ProbeZombieStack(size_t theSize)
{
	volatile char* aStack = (volatile char*)_alloca(theSize);
	aStack[0] = 0;
}

static void InitZombiePicker()
{
	//PickZombieWaves 栈上的 ZombiePicker：数量、点数、本波计数、全关计数。
	//第一组计数起点不变，第二组连同内联的 PutZombieInWave 一起后移。
	const int aSize = (gZombieTypeCount - NUM_ZOMBIE_TYPES) * sizeof(int);
	WriteMemoryType(0x4092F4, 0x128 + 2 * aSize);
	WriteMemoryType(0x409287, 0x8C + aSize);
	for (DWORD aAddress : { 0x4095A8, 0x4095DD, 0x409612, 0x409647, 0x40967F })
	{
		WriteMemoryType(aAddress, 0xFC + aSize);
	}
	for (DWORD aAddress : { 0x4097E2, 0x409A0B, 0x40A0DF, 0x40A0ED })
	{
		WriteMemoryType(aAddress, 0xAC + aSize);
	}
	WriteMemoryType(0x409825, 0xB0 + aSize);
	for (DWORD aAddress : { 0x409A74, 0x409FAF, 0x409FDF, 0x40A009, 0x40A036, 0x40A069 })
	{
		WriteMemoryType(aAddress, 0x108 + aSize);
	}
	for (DWORD aAddress : { 0x409B39, 0x409B6E, 0x409BA3, 0x409BD8, 0x409C0D, 0x409C42,
		0x409C77, 0x409CAC, 0x409CE1, 0x409D27 })
	{
		WriteMemoryType(aAddress, 0x100 + aSize);
	}
	for (DWORD aAddress : { 0x409D75, 0x409DAA, 0x409DDF, 0x409E14, 0x409E49, 0x409E7E,
		0x409EB3, 0x409EE8, 0x409F1D, 0x409F5F })
	{
		WriteMemoryType(aAddress, 0xE8 + aSize);
	}
	WriteMemoryType(0x40DA31, 0x10C + aSize);
	CheckZombieHook(HookBegin((LPVOID)0x4090F0, [](Register& reg) {
		ResetPickerWave((ZombiePicker*)reg.eax);
		reg.ecx = 0;
		reg.eip = Asm_Ret(0);
		}));
	CheckZombieHook(HookBegin((LPVOID)0x409175, [](Register& reg) {
		ResetPickerTotals((ZombiePicker*)reg.eax);
		reg.eip = Asm_Ret(0);
		}));

	//PickZombieType 的栈上候选项各占两个 int，参数和三个返回分支同步调整。
	for (DWORD aAddress : { 0x40D8A2, 0x40DAEB, 0x40DAFE, 0x40DB11 })
	{
		WriteMemoryType(aAddress, 0x114 + 2 * aSize);
	}
	for (DWORD aAddress : { 0x40D8B3, 0x40D8F5, 0x40D95F, 0x40D971, 0x40D9C8,
		0x40D9DE, 0x40D9EA, 0x40D9F1 })
	{
		WriteMemoryType(aAddress, ReadMemoryType<int>(aAddress) + 2 * aSize);
	}

	//PlaceStreetZombies 也按波次中的类型直接索引栈上的计数表。
	WriteMemoryType(0x43A146, 0xB0 + aSize);
	WriteMemoryType(0x43A684, 0xB0 + aSize);
	WriteMemoryType(0x43A60D, 0xC4 + aSize);
	WriteMemoryType(0x43A663, 0xC4 + aSize);
	CheckZombieHook(HookBegin((LPVOID)0x43A191, [](Register& reg) {
		memset((int*)(reg.esp + 0x38) + NUM_ZOMBIE_TYPES, 0, (gZombieTypeCount - NUM_ZOMBIE_TYPES) * sizeof(int));
		}));

	//保留原版关卡、首次出现、旗帜波补齐和点数加权选择。补齐时不能写入下一波。
	CheckZombieHook(HookBegin((LPVOID)0x4092BB, [](Register& reg) {
		if (*(int*)reg.ebp >= MAX_ZOMBIES_IN_WAVE)
		{
			reg.eip = 0x4092D1;
		}
		}));
	//PickZombieWaves 会嵌套调用 PickZombieType，预览在另一条调用路径上。
	if (0x128 + 2 * aSize >= 0x1000)
	{
		CheckZombieHook(HookBegin((LPVOID)0x4092E6, [](Register& reg) {
			ProbeZombieStack(0x128 + 0x114 + 4 * gZombieTypeCount * sizeof(int));
			}));
	}
	if (0xB0 + aSize >= 0x1000)
	{
		CheckZombieHook(HookBegin((LPVOID)0x43A144, [](Register& reg) {
			ProbeZombieStack(0xB0 + gZombieTypeCount * sizeof(int));
			}));
	}
	if (gZombieTypeCount > (int)sizeof(Board::mZombieAllowed))
	{
		InitZombieAllowed();
	}
	InitZombieTypeCount();
}

// 1051 中除了按类型寻址的指令，还有直接引用旗帜、蹦极、扶梯、小丑等固定表项的波次。
// 下表记录操作数所在地址。整体平移时保留每条指令使用的类型下标和成员偏移。
static constexpr uintptr_t ORIGINAL_ZOMBIE_DEFS = 0x69DA80;
static constexpr DWORD gZombieDefinitionRefs[] = {
	// 图鉴
	0x4030FE, 0x4032B9, 0x403460, 0x40349E, 0x403A37, 0x403A87, 0x403B51, 0x403B6E,
	// PutZombieInWave 和 PickZombieWaves
	0x409274, 0x4095A1, 0x4095D6, 0x40960B, 0x409640, 0x409678, 0x4097D6, 0x40981A,
	0x409A04, 0x409A6A, 0x409B32, 0x409B67, 0x409B9C, 0x409BD1, 0x409C06, 0x409C3B,
	0x409C70, 0x409CA5, 0x409CDA, 0x409D12, 0x409D6E, 0x409DA3, 0x409DD8, 0x409E0D,
	0x409E42, 0x409E77, 0x409EAC, 0x409EE1, 0x409F16, 0x409F4E, 0x409FA8, 0x409FD5,
	0x40A002, 0x40A02F, 0x40A05F, 0x40A0CF,
	// 允许出怪、墓碑、提示、预览和挑战
	0x40D66F, 0x40D698, 0x40D70F, 0x40D72F, 0x40D777, 0x40D77D, 0x40D7A6, 0x40D7E5,
	0x40D8CB, 0x40F059, 0x40F060, 0x412A5E, 0x412CC1, 0x412DAC, 0x425D3A,
	// 资源预载。两处以 mStartingLevel 起止指针遍历原版 33 项，终点也要平移。
	0x439B29, 0x439B58, 0x439B8A, 0x439BBC, 0x439C00, 0x439C32, 0x439C64, 0x439F4A,
	0x439F8A, 0x439FBC, 0x439FEE, 0x4556C9, 0x45570C, 0x455879, 0x4558FC,
	0x46F91F, 0x5227B1, 0x530209, 0x5369EF, 0x536A62
};

static bool ZombieDefinitionOffset(DWORD theAddress, uintptr_t thePointer, uintptr_t& theOffset)
{
	theOffset = thePointer - ORIGINAL_ZOMBIE_DEFS;
	constexpr uintptr_t aSize = sizeof(ZombieDefinition) * NUM_ZOMBIE_TYPES;
	if (theAddress == 0x45570C || theAddress == 0x4558FC)
		return theOffset == aSize + offsetof(ZombieDefinition, mStartingLevel);
	return theOffset < aSize && theOffset % sizeof(int) == 0;
}

static void InitEmptyZombieChoice()
{
	// 两条原版路径都直接调用 Rand(权重总和)，总和为零时 0x5A9A47 的 div 会异常。
	// 使用原函数自己的收尾，兼容按实际僵尸数量扩过的栈帧。
	CheckZombieHook(HookBegin((LPVOID)0x40DABB, [](Register& reg) {
		if (reg.eax <= 0)
		{
			reg.eax = ZOMBIE_NORMAL;
			reg.eip = 0x40DAE5;
		}
		}));
	CheckZombieHook(HookBegin((LPVOID)0x40D84B, [](Register& reg) {
		if (reg.eax <= 0)
		{
			reg.eax = ZOMBIE_NORMAL;
			reg.eip = 0x40D86D;
		}
		}));
}

void NewZombieManager::InitNewZombie()
{
	if (!gModManager->getMods().empty()) InitEmptyZombieChoice();
	auto& aNewZombies = gModManager->getINewZombies();
	if (aNewZombies.empty())
	{
		return;
	}
	uintptr_t aOffsets[sizeof(gZombieDefinitionRefs) / sizeof(DWORD)];
	for (size_t i = 0; i < _countof(gZombieDefinitionRefs); ++i)
	{
		DWORD aRef = gZombieDefinitionRefs[i];
		if (!ZombieDefinitionOffset(aRef, ReadMemoryType<uintptr_t>(aRef), aOffsets[i]))
			CheckZombieHook(ErrorBadParameter);
	}
	//下面的栈偏移对应 1.0.0.1051，原函数已被改动时不能只扩展部分数组。
	if (ReadMemoryType<int>(0x4092F4) != 0x128 || ReadMemoryType<int>(0x40D8A2) != 0x114 ||
		ReadMemoryType<int>(0x43A146) != 0xB0 || ReadMemoryType<int>(0x5227B1) != 0x69DA80 ||
		ReadMemoryType<int>(0x40D6BF) != 0x6A35B4 || ReadMemoryType<BYTE>(0x40DA95) != NUM_ZOMBIE_TYPES)
	{
		CheckZombieHook(ErrorBadParameter);
	}
	//两个原版函数的局部数组同时在主线程栈上，给游戏调用链和回调预留空间。
	MEMORY_BASIC_INFORMATION aStack = {};
	if (!VirtualQuery(&aStack, &aStack, sizeof(aStack)) ||
		(uintptr_t)&aStack - (uintptr_t)aStack.AllocationBase <
			(aNewZombies.size() + NUM_ZOMBIE_TYPES) * 4ULL * sizeof(int) + 0x10000)
	{
		MessageBoxA(nullptr, "新增僵尸的出怪列表超出当前线程可用的栈空间。", "错误", MB_ICONERROR | MB_OK);
		exit(1);
	}
	gZombieTypeCount = NUM_ZOMBIE_TYPES + (int)aNewZombies.size();
	gNewZombieDefinition.resize(gZombieTypeCount);
	gNewZombieAllowedLevels.resize(gZombieTypeCount);
	gBaseZombieType.resize(gZombieTypeCount);
	gZombieNames.resize(gZombieTypeCount);
	gZombieDefeated.resize(gZombieTypeCount);
	memcpy(gNewZombieDefinition.data(), (void*)0x69DA80, sizeof(ZombieDefinition) * NUM_ZOMBIE_TYPES);
	memcpy(gNewZombieAllowedLevels.data(), (void*)0x6A35B0, sizeof(gNewZombieAllowedLevels[0]) * NUM_ZOMBIE_TYPES);
	memcpy(gZombieDefeated.data(), (void*)0x6A7178, NUM_ZOMBIE_TYPES);
	for (int i = 0; i < (int)aNewZombies.size(); i++)
	{
		ZombieType aType = (ZombieType)(NUM_ZOMBIE_TYPES + i);
		ZombieDefinition& aDef = gNewZombieDefinition[aType];
		aDef = aNewZombies[i]->GetZombieDefinition();
		ZombieType aBase = aDef.mZombieType;
		if (aBase < 0 || aBase >= NUM_ZOMBIE_TYPES)
		{
			aBase = ZOMBIE_NORMAL;
		}
		gBaseZombieType[aType] = aBase;
		aDef.mZombieType = aType;
		if (aDef.mZombieValue <= 0)
		{
			aDef.mZombieValue = 1;
		}
		if (aDef.mPickWeight < 0)
		{
			aDef.mPickWeight = 0;
		}
		if (aDef.mReanimationType < REANIM_NONE ||
			aDef.mReanimationType >= NUM_REANIMS + (int)gModManager->getINewReanimations().size())
		{
			aDef.mReanimationType = gNewZombieDefinition[aBase].mReanimationType;
		}
		gZombieNames[aType] = aDef.mZombieName ? aDef.mZombieName : "New Zombie";
		aDef.mZombieName = gZombieNames[aType].data();
		gNewZombieAllowedLevels[aType] = gNewZombieAllowedLevels[aBase];
		gNewZombieAllowedLevels[aType].mZombieType = aType;
		if (aNewZombies[i]->IsShownInAlmanac())
		{
			gAlmanacZombies.push_back(aType);
		}
	}

	for (size_t i = 0; i < _countof(gZombieDefinitionRefs); ++i)
		WriteMemoryType(gZombieDefinitionRefs[i], (uintptr_t)gNewZombieDefinition.data() + aOffsets[i]);
	WriteMemoryType(0x40D6BF, (uintptr_t)&gNewZombieAllowedLevels[0].mAllowedOnLevel[0]);
	WriteMemoryType(0x40D6D9, (uintptr_t)&gNewZombieAllowedLevels[0].mAllowedOnLevel[0]);
	for (DWORD aAddress : { 0x403B12, 0x403B9B, 0x530198 })
	{
		WriteMemoryType(aAddress, (uintptr_t)gZombieDefeated.data());
	}
	CheckZombieHook(HookBegin((LPVOID)0x44A60F, [](Register& reg) {
		memset(gZombieDefeated.data(), 0, gZombieDefeated.size());
		}));
	InitZombiePicker();
}

ZombieType NewZombieManager::GetBaseType(ZombieType theType)
{
	return theType >= NUM_ZOMBIE_TYPES && theType < gZombieTypeCount ? gBaseZombieType[theType] : theType;
}

int NewZombieManager::GetRegisteredCount()
{
	return (int)gAlmanacZombies.size();
}

int NewZombieManager::GetRegisteredType(int theIndex)
{
	return (size_t)theIndex < gAlmanacZombies.size() ? gAlmanacZombies[theIndex] : ZOMBIE_INVALID;
}

int NewZombieManager::GetRegisteredBaseType(int theIndex)
{
	return GetBaseType((ZombieType)GetRegisteredType(theIndex));
}
