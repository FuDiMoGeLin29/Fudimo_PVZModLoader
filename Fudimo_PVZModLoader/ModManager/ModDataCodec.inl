// Included in ModDataManager. All text is borrowed from the input file for the duration of ReadData.
static bool CheckField(const ModDataField& field)
{
	return ModIni::ValidKey(field.mKey) && field.mType >= ModDataType::Integer && field.mType <= ModDataType::Type &&
		std::isfinite(field.mMin) && std::isfinite(field.mMax) && field.mMin <= field.mMax &&
		(field.mType != ModDataType::Type || (field.mKind >= ModType::Plant && field.mKind < ModType::Count));
}

bool Decode(const ModDataField& field, const char* text, ModDecodedValue& result)
{
	if (!text || !CheckField(field) || strpbrk(text, "\r\n")) return false;
	ModDecodedValue value;
	value.mKey = field.mKey;
	value.mType = field.mType;
	value.mText = text;
	auto within = [&](double n) { return n >= field.mMin && n <= field.mMax; };
	switch (field.mType)
	{
	case ModDataType::Integer:
		if (!ModIni::ParseInt(text, value.mInt) || !within(value.mInt)) return false;
		break;
	case ModDataType::Real:
		if (!ModIni::ParseFloat(text, value.mReal) || !within(value.mReal)) return false;
		break;
	case ModDataType::Boolean:
		if (!ModIni::ParseBool(text, value.mBool)) return false;
		break;
	case ModDataType::Text:
		if (!within((double)strlen(text))) return false;
		break;
	case ModDataType::Type:
		value.mInt = ModTypeManager::Find(field.mKind, text);
		if (value.mInt < 0) return false;
		break;
	default: return false;
	}
	result = value;
	return true;
}

bool Encode(const ModDataField& field, const ModDecodedValue& value, char* buffer, int capacity)
{
	if (!buffer || capacity <= 0 || value.mType != field.mType || !CheckField(field)) return false;
	char number[64];
	const char* text = nullptr;
	auto format = [&](auto n) {
		auto end = std::to_chars(number, number + sizeof(number) - 1, n);
		if (end.ec == std::errc()) { *end.ptr = 0; text = number; }
	};
	switch (field.mType)
	{
	case ModDataType::Integer: format(value.mInt); break;
	case ModDataType::Real: format(value.mReal); break;
	case ModDataType::Boolean: text = value.mBool ? "true" : "false"; break;
	case ModDataType::Text: text = value.mText; break;
	case ModDataType::Type: text = ModTypeManager::GetName(field.mKind, value.mInt); break;
	default: return false;
	}
	ModDecodedValue checked;
	if (!text || strlen(text) >= (size_t)capacity || !Decode(field, text, checked) ||
		(field.mType == ModDataType::Type && checked.mInt != value.mInt)) return false;
	memmove(buffer, text, strlen(text) + 1);
	return true;
}

struct LiveReader
{
	ModInformation* mMod;
	IReloadableDataReader* mReader;
	std::map<std::string, ModDataField> mFields;
};

static std::map<std::string, LiveReader> gLiveReaders;

bool RegisterReloadable(ModInformation* mod, const char* name, IReloadableDataReader* reader,
	const ModDataField* fields, int count)
{
	if (!mod || !ModIni::ValidKey(name) || !ModTypeManager::LocalName(mod->mModId.c_str()) || mod->mModId == "pvz" ||
		!reader || reader->GetVTableVersion() < 1 || count <= 0 || count > 256 || !fields) return false;
	std::string key = mod->mModId + ":" + name;
	if (gReaders.count(key) || gLiveReaders.count(key)) return false;
	for (auto& [id, r] : gLiveReaders) if (r.mReader == reader) return false;
	LiveReader entry{ mod, reader };
	for (int i = 0; i < count; ++i)
	{
		if (!CheckField(fields[i])) return false;
		auto [it, inserted] = entry.mFields.emplace(fields[i].mKey, fields[i]);
		if (!inserted) return false;
		it->second.mKey = it->first.c_str();
	}
	return gLiveReaders.emplace(key, std::move(entry)).second;
}

// 读入和校验失败都走相同的回滚流程。某个 Mod 的回滚抛异常时，其余 Mod 仍要清理临时数据。
template<class Callback>
static bool CallReload(ModInformation* owner, const char* stage, Callback callback)
{
	ModResourceFiles::Scope scope(*owner);
	try
	{
		if constexpr (std::is_void_v<decltype(callback())>)
		{
			callback();
			return true;
		}
		else return callback();
	}
	catch (...)
	{
		ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s: exception in %s", owner->mModId.c_str(), stage);
		return false;
	}
}

class DataReload
{
	std::vector<LiveReader*> mStarted;
public:
	DataReload() = default;
	DataReload(const DataReload&) = delete;
	DataReload& operator=(const DataReload&) = delete;
	~DataReload()
	{
		for (auto it = mStarted.rbegin(); it != mStarted.rend(); ++it)
		{
			CallReload((*it)->mMod, "data Rollback", [&] { (*it)->mReader->Rollback(); });
		}
	}

	bool Begin()
	{
		for (auto& [name, reader] : gLiveReaders)
		{
			mStarted.push_back(&reader);
			if (!CallReload(reader.mMod, "data Begin", [&] { return reader.mReader->Begin(); }))
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot start data reload for [%s]", name.c_str());
				return false;
			}
		}
		return true;
	}

	bool Read(ModInformation& mod, const std::vector<Entry>& lines)
	{
		if (mStarted.empty()) return true;
		std::map<std::string, std::vector<const Entry*>> sections;
		for (const auto& e : lines)
			if (gLiveReaders.count(e.mSection)) sections[e.mSection].push_back(&e);
		for (auto& [name, rows] : sections)
		{
			auto& reader = gLiveReaders.at(name);
			std::vector<ModDecodedValue> values;
			std::set<std::string> keys;
			for (auto row : rows)
			{
				auto field = reader.mFields.find(row->mKey);
				auto& value = values.emplace_back();
				if (field == reader.mFields.end() || !keys.insert(row->mKey).second ||
					!Decode(field->second, row->mValue.c_str(), value))
				{
					Invalid(mod, *row);
					return false;
				}
				value.mLine = row->mLine;
			}
			for (auto& [key, field] : reader.mFields)
				if (field.mRequired && !keys.count(key))
				{
					ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s\\data\\Fudimo.ini(%d): [%s] missing %s",
						mod.mDllDirectory.c_str(), rows.front()->mLine, name.c_str(), key.c_str());
					return false;
				}
			ModDataRecord record{ mod.mModId.c_str(), name.c_str(), values.data(), (int)values.size() };
			if (!CallReload(reader.mMod, "ReadData", [&] { return reader.mReader->ReadData(record); }))
			{
				Invalid(mod, *rows.front());
				return false;
			}
		}
		return true;
	}

	bool Validate()
	{
		for (auto& [name, reader] : gLiveReaders)
		{
			if (!CallReload(reader.mMod, "data Validate", [&] { return reader.mReader->Validate(); }))
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Validation failed for [%s]", name.c_str());
				return false;
			}
		}
		return true;
	}

	void Commit()
	{
		for (auto reader : mStarted)
		{
			CallReload(reader->mMod, "data Commit", [&] { reader->mReader->Commit(); });
		}
		mStarted.clear();
	}
};
