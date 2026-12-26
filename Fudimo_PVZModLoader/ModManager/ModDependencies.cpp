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

	struct Requirement
	{
		std::string mId;
		std::string mOperator;
		std::string mVersion;
		bool mOptional = false;
	};
	using Index = std::map<std::string, ModInformation*>;

	static bool AlphaNumeric(char c)
	{
		return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
	}

	static Requirement Parse(const Index& theIndex, const std::string& theText)
	{
		Requirement aResult;
		aResult.mId = ModIni::Trim(theText);
		auto& id = aResult.mId;
		if (theIndex.count(id)) return aResult;
		if (id.starts_with('?'))
		{
			aResult.mOptional = true;
			id = ModIni::Trim(id.substr(1));
			if (theIndex.count(id)) return aResult;
		}
		for (std::string op : { ">=", "<=", "==", ">", "<", "=", "@" })
		{
			size_t i = id.find(op);
			if (i == std::string::npos || i == 0) continue;
			auto aVersion = ModIni::Trim(id.substr(i + op.size()));
			if (aVersion.empty() || aVersion[0] < '0' || aVersion[0] > '9') continue;
			bool aValid = true;
			for (char c : aVersion)
				if (!AlphaNumeric(c) && c != '.' && c != '-' && c != '_' && c != '+') aValid = false;
			if (!aValid) continue;
			aResult.mOperator = op;
			aResult.mVersion = aVersion;
			id = ModIni::Trim(id.substr(0, i));
			break;
		}
		return aResult;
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
		if (op.empty()) return true;
		int c = Compare(theMod.mModVersion.c_str(), theRequirement.mVersion.c_str());
		if (op == ">=") return c >= 0;
		if (op == ">") return c > 0;
		if (op == "<=") return c <= 0;
		if (op == "<") return c < 0;
		return c == 0;
	}

	ModInformation* Find(std::vector<ModInformation>& theMods, const char* theDependency)
	{
		if (!theDependency || !*theDependency) return nullptr;
		Index anIndex{ { FUDIMO_MOD_API_ID, &Api() } };
		for (auto& m : theMods) anIndex.emplace(m.mModId, &m);
		auto aRequirement = Parse(anIndex, theDependency);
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
				auto it = anIndex.find(r.mId);
				if (it == anIndex.end() || !Matches(r, *it->second))
				{
					if (r.mOptional && !r.mId.empty()) continue;
					theError = m.mModId + " 缺少满足要求的依赖 " + s;
					return false;
				}
				if (it->second == &Api()) continue;
				(r.mOptional ? anOptional : aRequired)[&m].push_back(it->second);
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
