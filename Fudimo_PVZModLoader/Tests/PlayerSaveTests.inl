// Isolated LOCALAPPDATA. The test never reads or removes real player data.
static int PlayerPrompt(HWND, const wchar_t*, const wchar_t*, UINT flags)
{
	return TestSavePrompt(nullptr, nullptr, nullptr, flags);
}
#define MessageBoxW PlayerPrompt
#include "ModManager/PlayerSave.cpp"
#undef MessageBoxW

namespace ExtensionTest
{
	struct PlayerData : IPlayerSave
	{
		std::map<unsigned long, int> values;
		bool enabled = true, invalid = false, migrate = false;
		int saves = 0, freed = 0, resets = 0;
		bool ShouldSave(PlayerInfo*) override { return enabled; }
		void ResetData(PlayerInfo* player, IExtraClass*) override
		{
			CHECK(ModResourceFiles::gOwner);
			values.erase(player->mId);
			++resets;
		}
		void SavingData(uint8_t*& data, int& size, PlayerInfo* player, IExtraClass*) override
		{
			++saves;
			data = (uint8_t*)&values[player->mId];
			size = invalid ? PlayerSave::MAX_ITEM_SIZE + 1 : sizeof(int);
		}
		void SavingDataFree(uint8_t*) override { ++freed; }
		void ReadingData(uint8_t* data, int size, PlayerInfo* player, IExtraClass*) override
		{
			CHECK(data && size == sizeof(int));
			memcpy(&values[player->mId], data, size);
		}
		bool ReadOldVersion(int version, uint8_t* data, int size, PlayerInfo* player, IExtraClass* extra) override
		{
			CHECK(version == 1);
			if (!migrate) { values[player->mId] = -5; return false; }
			ReadingData(data, size, player, extra);
			values[player->mId] += 100;
			return true;
		}
	};

	static void PlayerProfiles(const std::string& root, ModInformation& a, ModInformation& b)
	{
		wchar_t path[MAX_PATH] = {};
		auto len = GetEnvironmentVariableW(L"LOCALAPPDATA", path, MAX_PATH);
		CHECK(len < MAX_PATH && SetEnvironmentVariableA("LOCALAPPDATA", root.c_str()));
		PlayerData primary, secondary;
		CHECK(PlayerSave::Init() && !PlayerSave::gActive);
		CHECK(!PlayerSave::Register(&a, "History", 0, &primary));
		CHECK(!PlayerSave::Register(&a, "B:History", 1, &primary));
		CHECK(PlayerSave::Register(&a, "History", 1, &primary));
		CHECK(!PlayerSave::Register(&a, "History", 1, &primary));
		CHECK(PlayerSave::Register(&b, "History", 1, &secondary));
		CHECK(PlayerSave::Init() && PlayerSave::gActive);
		auto p = (PlayerInfo*)calloc(1, sizeof(PlayerInfo));
		p->mId = 123;
		auto file = PlayerSave::Path(123);
		// Protect against an unexpected environment/path resolver before exercising delete.
		auto expected = root + "\\Fudimo_PVZModLoader\\Player123.dat";
		wchar_t check[MAX_PATH];
		CHECK(MultiByteToWideChar(CP_ACP, 0, expected.c_str(), -1, check, MAX_PATH) && file == check);
		PlayerInfo* stack[64] = {};
		HookAsm::Register r = {};
		r.ebp = r.esp = (int)stack;
		r.esi = (int)p;
		stack[8 / 4] = stack[0xC4 / 4] = stack[0x80 / 4] = p;
		auto load = [&] { registered.at(0x4695DB)(r); };
		auto save = [&] { registered.at(0x469795)(r); };
		auto remove = [&] { registered.at(0x469922)(r); };
		registered.at(0x46B4AC)(r);
		CHECK(primary.resets == 1 && secondary.resets == 1);
		primary.values[123] = 8;
		secondary.values[123] = 12;
		r.eax = 256;
		save();
		CHECK(!primary.saves && GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES);
		r.eax = 1;
		save();
		CHECK(primary.saves == 1 && primary.freed == 1);
		p->mId = 124;
		load();
		CHECK(!primary.values.count(124) && secondary.values[123] == 12);
		primary.values[124] = 90;
		save();
		p->mId = 123;
		primary.values[123] = 67;
		secondary.invalid = true;
		CHECK(!PlayerSave::Save(p) && secondary.freed == secondary.saves);
		secondary.invalid = false;
		load();
		CHECK(primary.values[123] == 8 && secondary.values[123] == 12);
		primary.values[123] = 72;
		primary.enabled = false;
		save();
		primary.enabled = true;
		load();
		CHECK(primary.values[123] == 8);
		// Simulate a temporary uninstall and a different registration order.
		auto h = PlayerSave::gHandlers.back();
		PlayerSave::gHandlers.pop_back();
		primary.values[123] = 22;
		save();
		PlayerSave::gHandlers.insert(PlayerSave::gHandlers.begin(), h);
		load();
		CHECK(primary.values[123] == 22 && secondary.values[123] == 12);
		// Lock out replacement only. Saving must leave the previous complete file.
		HANDLE lock = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		CHECK(lock != INVALID_HANDLE_VALUE);
		primary.values[123] = 25;
		CHECK(!PlayerSave::Save(p));
		CloseHandle(lock);
		load();
		CHECK(primary.values[123] == 22);
		acceptCleanup = false;
		cleanupPrompts = 0;
		PlayerSave::gHandlers[0].mVersion = 2;
		load();
		CHECK(!secondary.values.count(123) && cleanupPrompts == 1);
		secondary.values[123] = 99;
		primary.values[123] = 28;
		save();
		secondary.migrate = true;
		load();
		CHECK(primary.values[123] == 28 && secondary.values[123] == 112 && cleanupPrompts == 1);
		save();
		load();
		CHECK(secondary.values[123] == 112);
		PlayerSave::gHandlers[1].mVersion = 2;
		acceptCleanup = true;
		load();
		CHECK(!primary.values.count(123) && cleanupPrompts == 2 && secondary.values[123] == 112);
		load();
		CHECK(cleanupPrompts == 2);
		// Truncated file: No preserves every byte and blocks writes, Yes removes only this player's file.
		SaveFile(expected, "PSV1");
		acceptCleanup = false;
		load();
		save();
		WIN32_FILE_ATTRIBUTE_DATA data;
		CHECK(cleanupPrompts == 3 && GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &data) && data.nFileSizeLow == 4);
		acceptCleanup = true;
		load();
		CHECK(cleanupPrompts == 4 && GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES);
		save();
		remove();
		CHECK(GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES && !primary.values.count(123));
		p->mId = 124;
		PlayerSave::gHandlers[0].mVersion = PlayerSave::gHandlers[1].mVersion = 1;
		load();
		CHECK(primary.values[124] == 90 && !ModResourceFiles::gOwner);
		remove();
		// ProfileMgr can reuse a deleted ID on the next startup. Never load another player's file.
		p->mId = 123;
		auto create = [&] { registered.at(0x46B4AC)(r); };
		create();
		primary.values[123] = 507;
		save();
		acceptCleanup = false;
		create();
		CHECK(!primary.values.count(123) && cleanupPrompts == 5);
		WIN32_FIND_DATAW old = {};
		HANDLE search = FindFirstFileW((file + L".*.bak").c_str(), &old);
		CHECK(search != INVALID_HANDLE_VALUE && FindClose(search));
		auto bak = file.substr(0, file.rfind(L'\\') + 1) + old.cFileName;
		PlayerSave::Records records;
		CHECK(PlayerSave::Read(bak, records) == PlayerSave::Result::Ok);
		int backupValue = 0;
		const auto& bytes = records.at({ a.mModId, "History" }).mBytes;
		CHECK(bytes.size() == sizeof(int));
		memcpy(&backupValue, bytes.data(), bytes.size());
		CHECK(backupValue == 507 && RemoveTestPath(DeleteFileW, bak.c_str()));
		primary.values[123] = 13;
		save();
		load();
		CHECK(primary.values[123] == 13);
		lock = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
		CHECK(lock != INVALID_HANDLE_VALUE);
		create();
		CHECK(PlayerSave::gConflicts.count(123) && !PlayerSave::gLoaded.count(123));
		CHECK(CloseHandle(lock));
		load();
		save();
		remove();
		CHECK(!primary.values.count(123) && GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES);
		acceptCleanup = true;
		create();
		CHECK(!PlayerSave::gConflicts.count(123) && GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES);
		CHECK(cleanupPrompts == 7 && !primary.values.count(123));
		remove();
		free(p);
		CHECK(RemoveTestPath(RemoveDirectoryA, (root + "\\Fudimo_PVZModLoader").c_str()));
		CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", len ? path : nullptr));
		PlayerSave::gHandlers.clear();
		PlayerSave::gLoaded.clear();
		PlayerSave::gActive = false;
		acceptCleanup = false;
		cleanupPrompts = 0;
		registered.clear();
		puts("PASS: profile ID reuse, backup, stale file lock, player slots, native success flag, order/uninstall, failure rollback, protected and migrated entries, removal");
	}
}
