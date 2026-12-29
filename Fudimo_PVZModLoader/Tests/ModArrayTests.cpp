// Link with the offline test DLL, never the live game. Use the Mod include directory.
#include "PVZ/PVZ.h"
#include "PVZ/SexyAppFramework/MemoryImage.h"
#include <cassert>
#include <cstdio>

extern "C" __declspec(dllimport) void RunPixelFieldTest(void (*client)(Sexy::MemoryImage*));
extern "C" __declspec(dllimport) void RunModArrayTest(void (*client)(Board*, ZombiePicker*, int));

// The SDK normally defines this storage in Challenge.cpp.
decltype(gZombieAllowedLevels) gZombieAllowedLevels{};

// Invalid indices return thread-local scratch storage. Keep the offline constructor out of the game.
GameObject::GameObject() : mApp(nullptr), mBoard(nullptr) {}
SeedPacket::SeedPacket() : mPacketType(SEED_NONE) {}
static_assert(sizeof(SeedBank) == 0x350 && offsetof(SeedBank, mCutSceneDarken) == 0x348, "SeedBank ABI");
static_assert(std::is_same<decltype(std::declval<const SeedBank&>().mSeedPackets[0]), const SeedPacket&>::value,
	"Const indexing must preserve a reference to the actual packet");

static void CheckModFields(Board* b, ZombiePicker* game, int type)
{
	assert(PVZArray::GetZombieTypeCount() == type + 1 && !gZombieAllowedLevels.Contains(type + 1));
	assert(gZombieAllowedLevels[type].mZombieType == type);
	gZombieAllowedLevels[type].mAllowedOnLevel[49] = 1;
	auto& bank = *b->mSeedBank;
	const auto& packets = bank.mSeedPackets;
	assert(bank.mNumPackets == 23 && packets.Contains(10) && packets.Contains(22));
	assert(!packets.Contains(-1) && !packets.Contains(23) && !packets.Contains(INT_MAX));
	for (int i = 0; i < bank.mNumPackets; ++i)
	{
		bank.mSeedPackets[i].mTimesUsed = 999 + i;
		if (i >= 10) assert(packets[i].mIndex == i && packets[i].mBoard == b);
	}
	bank.mSeedPackets[9].mPacketType = SEED_CACTUS;
	bank.mSeedPackets[10].mPacketType = SEED_SNOWPEA;
	bank.mSeedPackets[22].mRefreshCounter = 456;
	bank.mSeedPackets[-1].mPacketType = SEED_SUNFLOWER;
	bank.mSeedPackets[23].mRefreshCounter = 44;
	assert(packets[9].mPacketType == SEED_CACTUS && packets[10].mPacketType == SEED_SNOWPEA);
	assert(packets[22].mRefreshCounter == 456 && &packets[0] != &packets[10]);
	for (int i = 0; i < bank.mNumPackets; ++i) assert(packets[i].mTimesUsed == 999 + i);
	const auto& read = *b;
	assert(type == 132 && read.mGridSquareType.Contains(11, 7));
	b->mGridSquareType[11][7] = GRIDSQUARE_POOL;
	b->mGridSquareType[0][0] = GRIDSQUARE_DIRT;
	b->mGridCelLook[0][0] = 26;
	b->mGridCelLook[11][7] = 9;
	b->mGridCelOffset[11][7][1] = -2;
	b->mGridCelFog[11][8] = 230;
	b->mPlantRow[7] = PLANTROW_POOL;
	b->mRowPickingArray[7].mWeight = 1.5f;
	b->mZombieAllowed[type] = true;
	assert(read.mGridSquareType[11][7] == GRIDSQUARE_POOL && read.mGridCelFog[11][8] == 230);
	assert(read.mZombieAllowed[type] && !b->mZombieAllowed.Contains(type + 1));
	b->mGridSquareType[12][0] = GRIDSQUARE_HIGH_GROUND;
	b->mGridCelLook[9][-1] = -3;
	assert(!read.mGridCelFog.Contains(11, 9) && !read.mGridSquareType.Contains(-1, 1));

	struct LocalPicker
	{
		int before = 123;
		ZombiePicker picker;
		int after = 456;
	} local;
	auto& picker = local.picker;
	assert(!picker.mAllWavesZombieTypeCount[type]);
	picker.mZombieCount = 3;
	picker.mZombiePoints = 17;
	picker.mZombieTypeCount[type] = 77;
	picker.mAllWavesZombieTypeCount[0] = 88;
	int* data = (int*)PVZArray::PrepareZombiePicker(&picker);
	assert(data[0] == 3 && data[1] == 17 && data[type + 2] == 77 && data[type + 3] == 88);
	++game->mZombieTypeCount[type];
	game->mAllWavesZombieTypeCount[0] += 2;
	ZombiePicker copy = *game;
	assert(copy.mZombieTypeCount[type] == 23 && copy.mAllWavesZombieTypeCount[0] == 35);
	// Assignment to the game's already-expanded object must not turn its address into a Mod-owned key.
	*game = picker;
	assert(PVZArray::PrepareZombiePicker(game) == game);
	assert(game->mZombieCount == 3 && game->mZombiePoints == 17);
	assert(game->mZombieTypeCount[type] == 77 && game->mAllWavesZombieTypeCount[0] == 88);
	*game = copy;
	assert(PVZArray::PrepareZombiePicker(game) == game);
	copy = picker;
	++copy.mAllWavesZombieTypeCount[0];
	assert(copy.mZombieCount == 3 && copy.mZombiePoints == 17 && copy.mAllWavesZombieTypeCount[0] == 89);
	assert(picker.mAllWavesZombieTypeCount[0] == 88 && local.before == 123 && local.after == 456);
}

int main()
{
	RunModArrayTest(CheckModFields);
	RunPixelFieldTest([](Sexy::MemoryImage* image) {
		auto* pixels = image->mBits;
		const auto* view = image;
		assert(pixels && view->mBits[1] == 0x00FF0088);
		pixels[0] = 0xFEED;
		image->mBits = pixels;
		assert(!image->mColorTable && !image->mColorIndices && !image->mNativeAlphaData);
		assert(!image->mRLAlphaData && !image->mRLAdditiveData);
	});
	puts("PASS: public Mod headers and loader resolver across DLLs, 23 seed slots, map, local and native pickers");
}
