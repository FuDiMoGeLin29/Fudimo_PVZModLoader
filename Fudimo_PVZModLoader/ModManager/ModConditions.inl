// Shared by data and resource pack readers. Syntax is checked even in the skipped side of an expression.
namespace ModDataManager
{
	class Condition
	{
		std::string_view mInput;
		size_t mPos = 0;
		bool mValid = true;

		void Space()
		{
			while (mPos < mInput.size() && (mInput[mPos] == ' ' || mInput[mPos] == '\t')) ++mPos;
		}

		bool Take(std::string_view token)
		{
			Space();
			if (!mInput.substr(mPos).starts_with(token)) return false;
			mPos += token.size();
			return true;
		}

		bool Atom(int depth)
		{
			if (depth > 32) return mValid = false;
			if (Take("!")) return !Atom(depth + 1);
			if (Take("("))
			{
				bool value = Any(depth + 1);
				if (!Take(")")) mValid = false;
				return value;
			}
			if (Take("true")) return true;
			if (Take("false")) return false;
			bool pack = Take("pack");
			if ((!pack && !Take("mod")) || !Take("(")) return mValid = false;
			bool quoted = Take("\"");
			size_t end = mInput.find(quoted ? '"' : ')', mPos);
			if (end == std::string_view::npos) return mValid = false;
			std::string id = ModIni::Trim(std::string(mInput.substr(mPos, end - mPos)));
			mPos = end + (quoted ? 1 : 0);
			if (!Take(")") || id.empty() || !gModManager) return mValid = false;
			bool valid;
			auto mod = ModDependencies::Find(gModManager->getMods(), id.c_str(), &valid);
			if (!valid) mValid = false;
			return mod && (!pack || mod->mDataOnly);
		}

		bool All(int depth)
		{
			bool value = Atom(depth);
			while (mValid && Take("&&")) value = Atom(depth) && value;
			return value;
		}

		bool Any(int depth)
		{
			bool value = All(depth);
			while (mValid && Take("||")) value = All(depth) || value;
			return value;
		}

	public:
		explicit Condition(std::string_view input) : mInput(input) {}
		bool Evaluate(bool& result)
		{
			result = Any(0);
			Space();
			return mValid && mPos == mInput.size();
		}
	};

	bool FilterConditions(const ModInformation& mod, std::vector<ModIni::Entry>& lines, const char* path)
	{
		std::string previous, section;
		bool enabled = true;
		size_t count = 0;
		for (auto& line : lines)
		{
			if (line.mSection != previous)
			{
				previous = line.mSection;
				auto sep = previous.find(" ? ");
				section = ModIni::Trim(previous.substr(0, sep));
				enabled = true;
				if (sep != std::string::npos && (section.empty() ||
					!Condition(std::string_view(previous).substr(sep + 3)).Evaluate(enabled)))
				{
					ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s (%s:%d): invalid condition [%s]",
						mod.mModId.c_str(), path, line.mLine, previous.c_str());
					return false;
				}
			}
			if (!enabled) continue;
			line.mSection = section;
			if (&lines[count] != &line) lines[count] = std::move(line);
			++count;
		}
		lines.resize(count);
		return true;
	}
}
