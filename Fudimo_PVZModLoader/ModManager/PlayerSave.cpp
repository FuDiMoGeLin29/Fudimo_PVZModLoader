#include "ExtendedState.h"
#include "PlayerSave.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include "../ModInterface/IPlayerSave.h"
#include "ModManager.h"
#include "FudimoIExtraClass.h"
#include "ModResourceFiles.h"
#include "ModTypeManager.h"
#include "ModLoaderLogger.h"
#include <map>
#include <set>

namespace PlayerSave
{
	using Key = std::pair<std::string, std::string>;
	using Bytes = std::vector<uint8_t>;
	struct Handler
	{
		Key mKey;
		ModInformation* mMod;
		int mVersion;
		IPlayerSave* mSave;
		Stage mStage = nullptr;
	};
	struct Record
	{
		int mVersion = 0;
		Bytes mBytes;
	};
	using Records = std::map<Key, Record>;
	static constexpr int HEADER = 0x31565350; // PSV1
	static constexpr int MAX_ITEMS = 4096;
	static constexpr int MAX_ITEM_SIZE = 4 << 20;
	static constexpr int MAX_FILE_SIZE = 16 << 20;
	static std::vector<Handler> gHandlers;
	// 只给读过的玩家写档。拒绝清理不兼容数据时，保护对应的项，其余项照常保存。
	static std::map<unsigned long, std::set<Key>> gLoaded;
	// 新建玩家遇到遗留文件且无法备份时，本次运行不允许该编号读写旧数据。
	static std::set<unsigned long> gConflicts;
	static bool gActive = false;
	static bool gBusy = false;

	bool Register(ModInformation* theMod, const char* theName, int theVersion, IPlayerSave* theSave, Stage stage)
	{
		if (!theMod || theMod->mModId.empty() || theMod->mModId.size() > MAX_SYNCED_MOD_ID_SIZE ||
			!ModTypeManager::LocalName(theName) || theVersion < 1 || !theSave ||
			theSave->GetVTableVersion() != 1 || gHandlers.size() >= MAX_ITEMS) return false;
		Key aKey(theMod->mModId, theName);
		for (const auto& h : gHandlers)
			if (h.mKey == aKey) return false;
		gHandlers.push_back({ aKey, theMod, theVersion, theSave, stage });
		return true;
	}

	// 文件名只来自原版玩家 ID，不拼接玩家名或 Mod 提供的文本。
	static std::wstring Path(unsigned long theId)
	{
		wchar_t aPath[MAX_PATH] = {};
		DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", aPath, MAX_PATH);
		if (!n || n >= MAX_PATH) return {};
		std::wstring aDir = std::wstring(aPath) + L"\\Fudimo_PVZModLoader";
		if (!CreateDirectoryW(aDir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return {};
		return aDir + L"\\Player" + std::to_wstring(theId) + L".dat";
	}

	class Reader
	{
		const Bytes& mBytes;
		size_t mPos = 0;
	public:
		explicit Reader(const Bytes& theBytes) : mBytes(theBytes) {}
		size_t Remaining() const { return mBytes.size() - mPos; }

		bool Int(int& theValue)
		{
			if (Remaining() < sizeof(int)) return false;
			memcpy(&theValue, mBytes.data() + mPos, sizeof(int));
			mPos += sizeof(int);
			return true;
		}

		bool Name(std::string& theName)
		{
			int n;
			if (!Int(n) || n < 1 || n > MAX_SYNCED_MOD_ID_SIZE || n > (int)Remaining()) return false;
			theName.assign((const char*)mBytes.data() + mPos, n);
			mPos += n;
			return theName.find('\0') == std::string::npos;
		}

		bool Data(Bytes& theData)
		{
			int n;
			if (!Int(n) || n < 0 || n > MAX_ITEM_SIZE || n > (int)Remaining()) return false;
			theData.assign(mBytes.begin() + mPos, mBytes.begin() + mPos + n);
			mPos += n;
			return true;
		}
	};

	enum class Result { Ok, Invalid, Error };

	static Result Read(const std::wstring& thePath, Records& theRecords)
	{
		if (thePath.empty()) return Result::Error;
		HANDLE file = CreateFileW(thePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND ? Result::Ok : Result::Error;
		LARGE_INTEGER aSize;
		if (!GetFileSizeEx(file, &aSize))
		{
			CloseHandle(file);
			return Result::Error;
		}
		if (aSize.QuadPart < 8 || aSize.QuadPart > MAX_FILE_SIZE)
		{
			CloseHandle(file);
			return Result::Invalid;
		}
		Bytes aBytes((size_t)aSize.QuadPart);
		DWORD n = 0;
		bool ok = ReadFile(file, aBytes.data(), (DWORD)aBytes.size(), &n, nullptr) && n == aBytes.size();
		CloseHandle(file);
		if (!ok) return Result::Error;

		Reader aReader(aBytes);
		int aHeader, aCount;
		if (!aReader.Int(aHeader) || aHeader != HEADER || !aReader.Int(aCount) || aCount < 0 || aCount > MAX_ITEMS) return Result::Invalid;
		for (int i = 0; i < aCount; ++i)
		{
			Key aKey;
			Record aRecord;
			if (!aReader.Name(aKey.first) || !aReader.Name(aKey.second) ||
				!aReader.Int(aRecord.mVersion) || aRecord.mVersion < 1 || !aReader.Data(aRecord.mBytes) ||
				!theRecords.emplace(aKey, std::move(aRecord)).second) return Result::Invalid;
		}
		return aReader.Remaining() ? Result::Invalid : Result::Ok;
	}

	static size_t Size(const Key& theKey, size_t theBytes)
	{
		return 4 * sizeof(int) + theKey.first.size() + theKey.second.size() + theBytes;
	}

	static bool Write(const std::wstring& thePath, const Records& theRecords)
	{
		if (thePath.empty() || theRecords.size() > MAX_ITEMS) return false;
		Bytes aBytes;
		auto AddInt = [&](int i) {
			const uint8_t* p = (const uint8_t*)&i;
			aBytes.insert(aBytes.end(), p, p + sizeof(i));
		};
		auto Add = [&](const auto& value) {
			AddInt((int)value.size());
			aBytes.insert(aBytes.end(), value.begin(), value.end());
		};
		AddInt(HEADER);
		AddInt((int)theRecords.size());
		for (const auto& [key, record] : theRecords)
		{
			if (record.mBytes.size() > MAX_ITEM_SIZE || Size(key, record.mBytes.size()) > MAX_FILE_SIZE - aBytes.size()) return false;
			Add(key.first);
			Add(key.second);
			AddInt(record.mVersion);
			Add(record.mBytes);
		}

		// 同目录暂存，写出或替换失败时保留旧文件。
		auto aTemp = thePath + L"." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(GetTickCount64()) + L".tmp";
		HANDLE file = CreateFileW(aTemp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE) return false;
		DWORD n = 0;
		bool ok = WriteFile(file, aBytes.data(), (DWORD)aBytes.size(), &n, nullptr) && n == aBytes.size() && FlushFileBuffers(file);
		CloseHandle(file);
		if (ok && MoveFileExW(aTemp.c_str(), thePath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
		DeleteFileW(aTemp.c_str());
		return false;
	}

	static void Reset(PlayerInfo* thePlayer)
	{
		gLoaded.erase(thePlayer->mId);
		for (auto& h : gHandlers)
		{
			ModResourceFiles::Scope scope(*h.mMod);
			h.mSave->ResetData(thePlayer, gModManager->getIExtraClass());
		}
	}

	static bool Create(PlayerInfo* thePlayer)
	{
		ExtendedState::PlayerScope active(thePlayer);
		Reset(thePlayer);
		auto anId = thePlayer->mId;
		gConflicts.insert(anId);
		auto aPath = Path(anId);
		if (aPath.empty()) return false;
		// ProfileMgr 读档后用现有的最大 ID + 1。旧玩家在没有加载 Mod 时被删除，可能留下同号文件。
		DWORD aFlags = GetFileAttributesW(aPath.c_str());
		if (aFlags == INVALID_FILE_ATTRIBUTES)
		{
			if (GetLastError() != ERROR_FILE_NOT_FOUND) return false;
		}
		else
		{
			if (aFlags & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) return false;
			int aChoice = MessageBoxW(nullptr, L"新玩家的编号下存在旧的 Mod 扩展存档。是否删除旧的扩展存档？\n"
				L"选“否”将旧文件保留为同目录下的 .bak 备份。新玩家不会继承旧进度。", L"Fudimo",
				MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
			if (aChoice == IDYES)
			{
				if (!DeleteFileW(aPath.c_str())) return false;
			}
			else
			{
				FILETIME aTime;
				GetSystemTimeAsFileTime(&aTime);
				auto aBackup = aPath + L"." + std::to_wstring(aTime.dwHighDateTime) + L"." +
					std::to_wstring(aTime.dwLowDateTime) + L".bak";
				if (!MoveFileExW(aPath.c_str(), aBackup.c_str(), MOVEFILE_WRITE_THROUGH)) return false;
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Player %lu: old Mod data saved as %ls", anId, aBackup.c_str());
			}
		}
		gConflicts.erase(anId);
		gLoaded.try_emplace(anId);
		return true;
	}

	static bool Load(PlayerInfo* thePlayer)
	{
		ExtendedState::PlayerScope active(thePlayer);
		Reset(thePlayer);
		auto anId = thePlayer->mId;
		if (gConflicts.count(anId)) return false;
		auto aPath = Path(anId);
		Records aRecords;
		auto aResult = Read(aPath, aRecords);
		auto extra = gModManager->getIExtraClass();
		if (aResult == Result::Error) return false;
		if (aResult == Result::Invalid)
		{
			if (MessageBoxW(nullptr, L"玩家的 Mod 扩展存档损坏。是否清除此玩家的扩展存档？\n"
				L"选“否”保留文件并暂停写入。原版玩家资料不受影响。", L"Fudimo",
				MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return true;
			if (!DeleteFileW(aPath.c_str())) return false;
			aRecords.clear();
		}
		auto& aBlocked = gLoaded[anId];
		// Resolve every extra block before any user callback runs.
		for (auto& h : gHandlers)
		{
			if (!h.mStage) continue;
			auto it = aRecords.find(h.mKey);
			if (it == aRecords.end()) continue;
			auto& d = it->second;
			if (d.mVersion == h.mVersion && h.mStage(h.mSave, thePlayer, d.mBytes.data(), (int)d.mBytes.size())) continue;
			h.mSave->ResetData(thePlayer, extra);
			aBlocked.insert(h.mKey);
		}
		for (auto& h : gHandlers)
		{
			auto it = aRecords.find(h.mKey);
			if (it == aRecords.end() || aBlocked.count(h.mKey)) continue;
			ModResourceFiles::Scope scope(*h.mMod);
			auto& d = it->second;
			// IObjectSave 的参数可写。一个 Mod 修改读缓冲不能影响随后清理其他项时的写回。
			auto data = d.mBytes;
			auto p = data.empty() ? nullptr : data.data();
			int n = (int)data.size();
			if (d.mVersion == h.mVersion) h.mSave->ReadingData(p, n, thePlayer, extra);
			else if (!h.mSave->ReadOldVersion(d.mVersion, p, n, thePlayer, extra))
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Player %lu: incompatible %s:%s v%d -> v%d",
					anId, h.mKey.first.c_str(), h.mKey.second.c_str(), d.mVersion, h.mVersion);
				h.mSave->ResetData(thePlayer, extra);
				aBlocked.insert(h.mKey);
			}
		}
		if (!aBlocked.empty() && MessageBoxW(nullptr, L"有玩家扩展数据无法转换到当前 Mod 版本。是否只删除不兼容的项？\n"
			L"选“否”将保留这些项并暂停写入，其他进度照常保存。", L"Fudimo",
			MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES)
		{
			for (const auto& key : aBlocked) aRecords.erase(key);
			if (!Write(aPath, aRecords)) return false;
			aBlocked.clear();
		}
		return true;
	}

	static bool Save(PlayerInfo* thePlayer)
	{
		ExtendedState::PlayerScope active(thePlayer);
		auto it = gLoaded.find(thePlayer->mId);
		if (it == gLoaded.end()) return true;
		auto aPath = Path(thePlayer->mId);
		Records aRecords;
		// 未安装的 Mod 不参与回调，原样保留其记录，重新安装后仍能读取。
		if (Read(aPath, aRecords) != Result::Ok) return false;
		size_t aTotal = 2 * sizeof(int);
		for (const auto& [key, record] : aRecords) aTotal += Size(key, record.mBytes.size());
		bool changed = false;
		for (auto& h : gHandlers)
		{
			if (it->second.count(h.mKey)) continue;
			ModResourceFiles::Scope scope(*h.mMod);
			if (!h.mSave->ShouldSave(thePlayer)) continue;
			uint8_t* p = nullptr;
			int n = 0;
			h.mSave->SavingData(p, n, thePlayer, gModManager->getIExtraClass());
			auto [pos, inserted] = aRecords.try_emplace(h.mKey);
			auto& aRecord = pos->second;
			if (!inserted) aTotal -= Size(h.mKey, aRecord.mBytes.size());
			bool valid = n >= 0 && n <= MAX_ITEM_SIZE && (!n || p) && aRecords.size() <= MAX_ITEMS && Size(h.mKey, n) <= MAX_FILE_SIZE - aTotal;
			if (valid)
			{
				aTotal += Size(h.mKey, n);
				if (inserted || aRecord.mVersion != h.mVersion || (int)aRecord.mBytes.size() != n ||
					(n && memcmp(p, aRecord.mBytes.data(), n)))
				{
					aRecord.mVersion = h.mVersion;
					aRecord.mBytes.clear();
					if (n) aRecord.mBytes.assign(p, p + n);
					changed = true;
				}
			}
			if (p) h.mSave->SavingDataFree(p);
			if (!valid) return false;
		}
		return !changed || Write(aPath, aRecords);
	}

	static bool Remove(PlayerInfo* thePlayer)
	{
		ExtendedState::PlayerScope active(thePlayer);
		Reset(thePlayer);
		if (gConflicts.count(thePlayer->mId)) return false;
		auto aPath = Path(thePlayer->mId);
		return !aPath.empty() && (DeleteFileW(aPath.c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND);
	}

	static void Run(PlayerInfo* thePlayer, bool (*theAction)(PlayerInfo*))
	{
		if (!gActive || gBusy || !thePlayer) return;
		gBusy = true;
		if (!theAction(thePlayer))
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot update Mod data for player %lu", thePlayer->mId);
		gBusy = false;
	}

	bool Init()
	{
		using namespace HookAsm;
		if (gHandlers.empty()) return true;
		// 1051 的 LoadDetails 在异常恢复或找不到 user*.dat 时也经过相同的收尾。
		if (HookBegin((LPVOID)0x4695DB, [](HookAsm::Register& r) {
			Run(*(PlayerInfo**)(r.ebp + 8), Load);
			}) != ErrorOk) return false;
		// AddProfile 已将唯一 ID 写入 map 中的对象。失败分支不经过这里。
		if (HookBegin((LPVOID)0x46B4AC, [](HookAsm::Register& r) {
			Run((PlayerInfo*)r.esi, Create);
			}) != ErrorOk) return false;
		// WriteBytesToFile 返回 AL 且清掉两个实参，原版的 PlayerInfo* 位于 ESP + 0xC4。
		if (HookBegin((LPVOID)0x469795, [](HookAsm::Register& r) {
			if (r.eax & 0xFF) Run(*(PlayerInfo**)(r.esp + 0xC4), Save);
			}, OriginalCodeLocation_Front) != ErrorOk) return false;
		if (HookBegin((LPVOID)0x469922, [](HookAsm::Register& r) {
			Run(*(PlayerInfo**)(r.esp + 0x80), Remove);
			}) != ErrorOk) return false;
		gActive = true;
		return true;
	}
}
