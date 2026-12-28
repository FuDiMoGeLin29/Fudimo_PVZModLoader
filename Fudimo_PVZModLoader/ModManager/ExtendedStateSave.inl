	// Each binding is one existing BRD1 / PSV1 record. No pointers, runtime type
	// numbers or raw game objects are written. All nested lengths are bounded.
	struct Writer
	{
		Bytes data;
		bool Put(const void* p, size_t n)
		{
			if (!n) return true;
			if (!p || n > MaxBlock - data.size()) return false;
			auto bytes = (const uint8_t*)p;
			data.insert(data.end(), bytes, bytes + n);
			return true;
		}
		bool Number(unsigned value) { return Put(&value, sizeof(value)); }
		bool Name(const std::string& value) { return Number((unsigned)value.size()) && Put(value.data(), value.size()); }
	};
	struct Reader
	{
		const uint8_t* data;
		size_t size, pos = 0;
		bool Skip(size_t n)
		{
			if (n > size - pos) return false;
			pos += n;
			return true;
		}
		bool Number(unsigned& value)
		{
			if (!Skip(sizeof(value))) return false;
			memcpy(&value, data + pos - sizeof(value), sizeof(value));
			return true;
		}
		bool Name(std::string& value, unsigned limit)
		{
			unsigned n;
			if (!Number(n) || !n || n > limit || !Skip(n)) return false;
			value.assign((const char*)data + pos - n, n);
			return value.find('\0') == std::string::npos;
		}
	};

	struct Binding final : IBoardSave, IPlayerSave
	{
		ModInformation* mod;
		ExtraClassKey key;
		std::string local;
		size_t size = 0;
		std::vector<Handler> handlers;
		Storage board;
		std::map<unsigned long, Storage> players;
		Storage previewBoard;
		std::map<unsigned long, Storage> previewPlayers;
		Bytes output;
		bool saving = false;

		Binding(ModInformation* owner, ExtraClassKey k) : mod(owner), key(k), local(k.mName ? k.mName : "")
		{
			key.mName = k.mName ? local.c_str() : nullptr;
		}
		Storage& Data(Context c)
		{
			return key.mScope == Scope::Board ? board : players[c.player->mId];
		}

		bool Write(Context c, Storage& table, IExtraClass* extra)
		{
			Writer w;
			std::vector<Pending> objects;
			if (!Snapshot(key, c, table, !handlers.empty(), objects) ||
				objects.size() > MaxBlock / (size + 4) ||
				!w.Number((unsigned)size) || !w.Number((unsigned)handlers.size())) return false;
			for (auto& h : handlers)
				if (!w.Name(h.name) || !w.Number(h.version)) return false;
			if (!w.Number((unsigned)objects.size())) return false;
			for (const auto& record : objects)
			{
				Instance obj;
				if (!Resolve(key, c, nullptr, record.index, obj) || obj.generation != record.generation) return false;
				if (key.mTarget == Target::Type)
				{
					auto name = TypeNameForKey(key.mKind, obj.index.first);
					if (!name || TypeKey(key.mKind, name) != (int)obj.index.first || !w.Name(name)) return false;
				}
				else if (!w.Number(obj.index.first) || !w.Number(obj.index.second) || !w.Number(obj.generation)) return false;
				if (size && !w.Put(table.Get(obj, size), size)) return false;
				for (const auto& h : handlers)
				{
					if (!Resolve(key, c, nullptr, record.index, obj) || obj.generation != record.generation) return false;
					bool ok = false;
					Dispatch(key, c, obj, h, [&](auto* save, auto* object) {
						int n = 0;
						uint8_t* data = nullptr;
						save->SavingData(data, n, object, extra);
						ok = n >= 0 && w.Number((unsigned)n) && w.Put(data, (size_t)n);
						if (data) save->SavingDataFree(data);
					});
					if (!ok) return false;
				}
			}
			output.swap(w.data);
			return true;
		}

		bool Decode(Context c, const uint8_t* data, int len)
		{
			if (!data || len <= 0 || (size_t)len > MaxBlock) return false;
			Reader r{ data, (size_t)len };
			Batch batch;
			unsigned count;
			if (!r.Number(batch.extra) || batch.extra > MaxExtra || !r.Number(count) || count > MaxSaves) return false;
			bool incompatible = batch.extra != 0 && batch.extra != size;
			std::set<std::string> names;
			for (unsigned k = 0; k < count; ++k)
			{
				std::string name;
				unsigned version;
				if (!r.Name(name, MAX_SYNCED_MOD_ID_SIZE) || !ModTypeManager::LocalName(name.c_str()) ||
					!names.insert(name).second || !r.Number(version) || !version || version > INT_MAX) return false;
				int found = -1;
				for (size_t h = 0; h < handlers.size(); ++h)
					if (handlers[h].name == name && (unsigned)handlers[h].version == version) { found = (int)h; break; }
				batch.handlers.push_back(found);
				if (found < 0) incompatible = true;
			}
			size_t minimum = (key.mTarget == Target::Type ? 7u : 12u) + batch.extra + 4 * batch.handlers.size();
			if (!r.Number(count) || count > (r.size - r.pos) / minimum) return false;
			std::set<Index> seen;
			for (unsigned k = 0; k < count; ++k)
			{
				Pending v{};
				bool keep = true;
				if (key.mTarget == Target::Type)
				{
					std::string name;
					if (!r.Name(name, MAX_SYNCED_MOD_ID_SIZE * 2 + 1) || !ModTypeManager::ValidName(name.c_str())) return false;
					int type = TypeKey(key.mKind, name.c_str());
					if (type < 0) { incompatible = true; keep = false; }
					else v.index.first = (unsigned)type;
				}
				else if (!r.Number(v.index.first) || !r.Number(v.index.second) || !r.Number(v.generation) ||
					(key.mTarget != Target::GridSquare && v.index.second)) return false;
				if (keep && !seen.insert(v.index).second) return false;
				v.offset = r.pos;
				if (!r.Skip(batch.extra)) return false;
				for (size_t h = 0; h < batch.handlers.size(); ++h)
				{
					unsigned n;
					if (!r.Number(n) || !r.Skip(n)) return false;
				}
				if (keep) batch.records.push_back(v);
			}
			if (r.pos != r.size || (incompatible && (c.player || !HasWarning::ConfirmCleanup()))) return false;
			batch.data.assign(data, data + len);
			auto& table = Data(c);
			table.pending = std::move(batch);
			table.hadRecord = true;
			return true;
		}

		void Apply(Context c, Storage& table)
		{
			auto& batch = table.pending;
			if (batch.extra != size || !size) return;
			for (const auto& r : batch.records)
			{
				Instance obj;
				if (Resolve(key, c, nullptr, r.index, obj) && obj.generation == r.generation)
					memcpy(table.Get(obj, size), batch.data.data() + r.offset, size);
			}
		}
		void Notify(Context c, Storage& table, IExtraClass* extra)
		{
			Batch batch;
			std::swap(batch, table.pending);
			if (batch.handlers.empty()) return;
			ModResourceFiles::Scope scope(*mod);
			for (const auto& v : batch.records)
			{
				Reader r{ batch.data.data(), batch.data.size(), v.offset + batch.extra };
				for (int handler : batch.handlers)
				{
					unsigned n;
					if (!r.Number(n) || !r.Skip(n)) return;
					if (handler < 0) continue;
					if (c.board && c.board != gBoard) return;
					Instance obj;
					if (!Resolve(key, c, nullptr, v.index, obj) || obj.generation != v.generation) break;
					Dispatch(key, c, obj, handlers[handler], [&](auto* save, auto* object) {
						save->ReadingData(n ? batch.data.data() + r.pos - n : nullptr, (int)n, object, extra);
					});
				}
			}
		}

		void Save(Context c, uint8_t*& data, int& n, IExtraClass* extra)
		{
			data = nullptr;
			n = -1;
			if (saving || (c.board && c.board != gBoard)) return;
			saving = true;
			if (Write(c, Data(c), extra))
			{
				data = output.data();
				n = (int)output.size();
				Data(c).hadRecord = true;
			}
			saving = false;
		}
		void SavingDataFree(uint8_t*) override { Bytes{}.swap(output); }
		bool ShouldSave(Board*) override { return !handlers.empty() || !board.slots.empty(); }
		void SavingData(uint8_t*& data, int& n, Board* b, IExtraClass* extra) override
		{ Save({ b, nullptr }, data, n, extra); }
		void ReadingData(uint8_t*, int, Board*, IExtraClass*) override {} // staged before OnLoaded
		static bool Stage(IBoardSave* save, Board* b, const uint8_t* data, int n)
		{ return static_cast<Binding*>(save)->Decode({ b, nullptr }, data, n); }

		bool ShouldSave(PlayerInfo* p) override
		{
			auto it = players.find(p->mId);
			return !handlers.empty() || (it != players.end() && (it->second.hadRecord || !it->second.slots.empty()));
		}
		void ResetData(PlayerInfo* p, IExtraClass*) override { players.erase(p->mId); }
		void SavingData(uint8_t*& data, int& n, PlayerInfo* p, IExtraClass* extra) override
		{ Save({ nullptr, p }, data, n, extra); }
		void ReadingData(uint8_t*, int, PlayerInfo* p, IExtraClass* extra) override
		{ Notify({ nullptr, p }, players[p->mId], extra); }
		static bool Stage(IPlayerSave* save, PlayerInfo* p, const uint8_t* data, int n)
		{
			auto self = static_cast<Binding*>(save);
			if (!self->Decode({ nullptr, p }, data, n)) return false;
			self->Apply({ nullptr, p }, self->players[p->mId]);
			return true;
		}
	};
