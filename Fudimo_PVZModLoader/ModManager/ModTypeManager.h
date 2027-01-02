#pragma once
#include "../ModInterface/Internal/ModType.h"
#include "ModInformation.h"
#include "../ModInterface/IRegistryEvent.h"
#include <map>
#include <string>
#include <vector>

// 运行时仍使用原版编号。名称索引只用于注册、查找和读档。
namespace ModTypeManager
{
	using TypeName = std::pair<ModType, std::string>;
	bool ValidName(const char* theName);
	bool LocalName(const char* theName);
	const ModInformation* Caller(void* theReturnAddress);
	// 只在 Mod 接口入口补全短名。存档、数据包和内部索引仍然只使用完整名称。
	class ScopedName
	{
		const char* mOriginal;
		std::string mFullName;
	public:
		ScopedName(const char* theName, void* theReturnAddress, bool theTagEntry = false);
		const char* Get() const { return mFullName.empty() ? mOriginal : mFullName.c_str(); }
	};
	bool RegisterTag(ModType theKind, const char* theTag, const char* theEntry);
	bool RegisterAlias(ModInformation* theMod, ModType theKind, const char* theOldId, const char* theNewId);
	// 带原版编号的新增对象在注册阶段保留名字，所有 Mod 完成注册后统一合并。
	inline std::map<TypeName, int> gRegisteredTypes;
	// Native IDs are available during ModInit. Only merge extension IDs once the counts are final.
	void BeginRegistration();
	void FinishRegistration();
	bool Bind(ModInformation* theMod, ModType theKind, const char* theName, ModTypeReference& theReference, bool theRequired);
	bool ResolveBindings();
	bool OnMissing(ModInformation* theMod, IMissingMappingEvent* theEvent);
	std::string ResolveSaveId(ModType theKind, const std::string& theOwner, const std::string& theId);
	int FindSaved(ModType theKind, const char* theName);
	inline void Init() { BeginRegistration(); FinishRegistration(); }
	const std::vector<int>& GetTypes(ModType theKind);
	inline bool gDefinitionsReady = false;
	void FinishTags(bool theGameModes);
	void AddGame(const std::string& theMod, const std::string& theId, int theType);
	int Find(ModType theKind, const char* theName);
	int Query(ModType kind, const ModInformation* mod, const char* typeId, bool start);
	std::string AudioName(ModType kind, const ModInformation* mod, const char* id);
	void AddSound(const std::string& name, const int* liveId);
	// Save-state keys identify registered samples, even before a device assigns a slot.
	struct SoundKey { const char* name; const int* liveId; };
	const std::vector<SoundKey>& SoundKeys();
	int FindSoundKey(const char* name);
	const char* GetName(ModType theKind, int theType);
	const std::vector<int>* GetTag(ModType theKind, const char* theName);

	// 只接受同一 Mod 已明确声明并完成解析的旧名。存档仍写当前名称。
	inline std::map<TypeName, std::string> gAliases;

	inline const std::string* GetAlias(ModType theKind, const std::string& theModId, const std::string& theId)
	{
		if (gAliases.empty() || theModId.find(':') != std::string::npos) return nullptr;
		auto it = gAliases.find({ theKind, theModId + ":" + theId });
		return it == gAliases.end() ? nullptr : &it->second;
	}
}
