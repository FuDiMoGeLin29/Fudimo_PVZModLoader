#include "ModDependencies.h"
#include "ModIni.h"
#include <charconv>
#include <map>
#include <set>

namespace ModDependencies
{
	// 内置 API 参与版本约束，但不占用 Mod 索引或分配任何对象编号。
	static ModInformation& Api()
	{
		static ModInformation aInfo = [] {
			ModInformation aMod;
			aMod.mModId = FUDIMO_MOD_API_ID;
			aMod.mModVersion = FUDIMO_MOD_API_LEVEL;
			return aMod;
		}();
		return aInfo;
	}

	enum class Relation { Required, Optional, Before, After, Conflict };
	struct Requirement
	{
		std::string mId;
		std::string mOperator;
		std::string mVersion;
		std::string mUpper;
		Relation mRelation = Relation::Required;
		bool mValid = true;
	};
	using Index = std::map<std::string, ModInformation*>;

	static bool AlphaNumeric(char c)
	{
		return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
	}

	static int Compare(const char* a, const char* b);

	static bool Version(const std::string& value)
	{
		if (value.empty() || value[0] < '0' || value[0] > '9') return false;
		for (char c : value)
			if (!AlphaNumeric(c) && c != '.' && c != '-' && c != '_' && c != '+') return false;
		return true;
	}

	static Requirement Parse(const Index& theIndex, const std::string& text)
	{
		Requirement r;
		auto& id = r.mId;
		id = ModIni::Trim(text);
		// Old IDs containing operators still take precedence over the expression grammar.
		if (theIndex.count(id)) return r;
		if (id.starts_with('?')) r.mRelation = Relation::Optional;
		else if (id.starts_with('!')) r.mRelation = Relation::Conflict;
		else if (id.starts_with("BEFORE:")) r.mRelation = Relation::Before;
		else if (id.starts_with("AFTER:")) r.mRelation = Relation::After;
		if (r.mRelation != Relation::Required)
		{
			size_t prefix = r.mRelation == Relation::Before ? 7 : r.mRelation == Relation::After ? 6 : 1;
			id = ModIni::Trim(id.substr(prefix));
			if (theIndex.count(id)) return r;
		}

		size_t pos = id.find_first_of("[(><=@");
		if (pos != std::string::npos)
		{
			std::string spec = id.substr(pos);
			id = ModIni::Trim(id.substr(0, pos));
			if (spec.front() == '[' || spec.front() == '(')
			{
				const size_t split = spec.find(',');
				r.mValid = spec.size() >= 4 && split != std::string::npos &&
					(spec.back() == ']' || spec.back() == ')');
				if (!r.mValid) return r;
				r.mOperator = { spec.front(), spec.back() };
				r.mVersion = ModIni::Trim(spec.substr(1, split - 1));
				r.mUpper = ModIni::Trim(spec.substr(split + 1, spec.size() - split - 2));
				r.mValid = (!r.mVersion.empty() || !r.mUpper.empty()) &&
					(r.mVersion.empty() || Version(r.mVersion)) && (r.mUpper.empty() || Version(r.mUpper));
				if (r.mValid && !r.mVersion.empty() && !r.mUpper.empty())
				{
					int cmp = Compare(r.mVersion.c_str(), r.mUpper.c_str());
					r.mValid = cmp < 0 || (!cmp && r.mOperator == "[]");
				}
			}
			else
			{
				size_t len = spec.size() > 1 && spec[1] == '=' && spec[0] != '@' ? 2 : 1;
				r.mOperator = spec.substr(0, len);
				r.mVersion = ModIni::Trim(spec.substr(len));
				r.mValid = Version(r.mVersion);
			}
		}
		r.mValid = r.mValid && !id.empty() && !id.starts_with('?') && !id.starts_with('!') &&
			id.find_first_of("],)\r\n") == std::string::npos;
		return r;
	}

	static std::string Next(const char*& p)
	{
		while (*p && !AlphaNumeric(*p)) ++p;
		const char* aStart = p;
		while (AlphaNumeric(*p)) ++p;
		return p == aStart ? "0" : std::string(aStart, p);
	}

	static bool Number(const std::string& theToken, long long& theNumber)
	{
		auto aEnd = theToken.data() + theToken.size();
		auto aResult = std::from_chars(theToken.data(), aEnd, theNumber);
		return aResult.ec == std::errc() && aResult.ptr == aEnd;
	}

	static int Compare(const char* a, const char* b)
	{
		while (*a || *b)
		{
			auto x = Next(a), y = Next(b);
			long long i, j;
			if (Number(x, i) && Number(y, j))
			{
				if (i != j) return i < j ? -1 : 1;
			}
			else if (int c = _stricmp(x.c_str(), y.c_str())) return c;
		}
		return 0;
	}

	static bool Matches(const Requirement& theRequirement, const ModInformation& theMod)
	{
		auto& op = theRequirement.mOperator;
		if (!theRequirement.mValid) return false;
		if (op.empty()) return true;
		if (op[0] == '[' || op[0] == '(')
		{
			if (theMod.mModVersion.empty()) return false;
			const char* actual = theMod.mModVersion.c_str();
			if (!theRequirement.mVersion.empty())
			{
				int low = Compare(actual, theRequirement.mVersion.c_str());
				if (low < 0 || (!low && op[0] == '(')) return false;
			}
			if (theRequirement.mUpper.empty()) return true;
			int high = Compare(actual, theRequirement.mUpper.c_str());
			return high < 0 || (!high && op[1] == ']');
		}
		int c = Compare(theMod.mModVersion.c_str(), theRequirement.mVersion.c_str());
		if (op == ">=") return c >= 0;
		if (op == ">") return c > 0;
		if (op == "<=") return c <= 0;
		if (op == "<") return c < 0;
		return c == 0;
	}

	ModInformation* Find(std::vector<ModInformation>& theMods, const char* theDependency, bool* theValid)
	{
		if (theValid) *theValid = false;
		if (!theDependency || !*theDependency) return nullptr;
		Index anIndex{ { FUDIMO_MOD_API_ID, &Api() } };
		for (auto& m : theMods) anIndex.emplace(m.mModId, &m);
		auto aRequirement = Parse(anIndex, theDependency);
		if (!aRequirement.mValid || (aRequirement.mRelation != Relation::Required && aRequirement.mRelation != Relation::Optional)) return nullptr;
		if (theValid) *theValid = true;
		auto it = anIndex.find(aRequirement.mId);
		return it != anIndex.end() && Matches(aRequirement, *it->second) ? it->second : nullptr;
	}

	bool Resolve(std::vector<ModInformation>& theMods, std::vector<ModInformation*>& theOrder, std::string& theError)
	{
		theOrder.clear();
		theError.clear();
		Index anIndex{ { FUDIMO_MOD_API_ID, &Api() } };
		for (auto& m : theMods)
			if (!anIndex.emplace(m.mModId, &m).second)
			{
				theError = "重复的 ModId " + m.mModId;
				return false;
			}

		// 必需依赖保持旧版深度优先顺序。先把整张依赖表检查完，再执行第一个 ModInit。
		using Edges = std::map<ModInformation*, std::vector<ModInformation*>>;
		Edges aRequired, anOptional;
		for (auto& m : theMods)
		{
			for (const auto& s : m.mDependModIds)
			{
				auto r = Parse(anIndex, s);
				if (!r.mValid)
				{
					theError = m.mModId + " 依赖表达式无效 " + s;
					return false;
				}
				auto it = anIndex.find(r.mId);
				if (it == anIndex.end() || !Matches(r, *it->second))
				{
					if (r.mRelation != Relation::Required) continue;
					theError = m.mModId + " 缺少满足要求的依赖 " + s;
					return false;
				}
				auto other = it->second;
				if (r.mRelation == Relation::Conflict)
				{
					theError = m.mModId + " 与 " + other->mModId + " " + other->mModVersion + " 互斥";
					return false;
				}
				if (other == &Api()) continue;
				// Explicit ordering only constrains enabled, matching mods. Unlike '?', it must not be broken.
				if (r.mRelation == Relation::Before) aRequired[other].push_back(&m);
				else if (r.mRelation == Relation::Optional) anOptional[&m].push_back(other);
				else aRequired[&m].push_back(other);
			}
		}

		std::map<ModInformation*, size_t> aRank;
		std::set<ModInformation*> aPath;
		std::vector<std::pair<ModInformation*, size_t>> aStack;
		for (auto& m : theMods)
		{
			if (aRank.count(&m)) continue;
			aStack.emplace_back(&m, 0);
			aPath.insert(&m);
			while (!aStack.empty())
			{
				auto& [p, i] = aStack.back();
				const auto& aDeps = aRequired[p];
				if (i == aDeps.size())
				{
					aRank.emplace(p, aRank.size());
					aPath.erase(p);
					aStack.pop_back();
					continue;
				}
				auto aTarget = aDeps[i++];
				if (aRank.count(aTarget)) continue;
				if (!aPath.insert(aTarget).second)
				{
					theError = "依赖循环 " + p->mModId + " -> " + aTarget->mModId;
					return false;
				}
				aStack.emplace_back(aTarget, 0);
			}
		}

		// 可选依赖只是顺序偏好。出现可选环时按原顺序打破环，绝不越过必需依赖。
		Edges aUsers, anOptionalUsers;
		std::map<ModInformation*, size_t> aWaiting, aPreferred;
		std::map<size_t, ModInformation*> aReady, aDeferred;
		auto enqueue = [&](ModInformation* p) {
			if (aWaiting[p] == 0) (aPreferred[p] ? aDeferred : aReady).emplace(aRank.at(p), p);
		};
		for (auto& m : theMods)
		{
			for (auto p : aRequired[&m]) aUsers[p].push_back(&m);
			for (auto p : anOptional[&m]) anOptionalUsers[p].push_back(&m);
			aWaiting[&m] = aRequired[&m].size();
			aPreferred[&m] = anOptional[&m].size();
			enqueue(&m);
		}
		while (!aReady.empty() || !aDeferred.empty())
		{
			auto& q = aReady.empty() ? aDeferred : aReady;
			auto p = q.begin()->second;
			q.erase(q.begin());
			theOrder.push_back(p);
			for (auto u : aUsers[p])
				if (!--aWaiting[u]) enqueue(u);
			for (auto u : anOptionalUsers[p])
				if (!--aPreferred[u] && aDeferred.erase(aRank.at(u))) enqueue(u);
		}
		return theOrder.size() == theMods.size();
	}
}
