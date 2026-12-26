#pragma once

#include <Windows.h>
#include <algorithm>
#include <cwchar>
#include <string>
#include <vector>

namespace Sexy { class Font; }

// The game owns narrow strings. Keep the original bytes, including DBCS trail
// bytes that happen to be '^', '{' or '}', through both measuring and drawing.
namespace TodText
{
	Sexy::Font* ResolveFont(Sexy::Font* theFont);

	inline size_t Next(const std::string& theText, size_t thePos, UINT theCodePage)
	{
		unsigned char c = theText[thePos++];
		if (c < 0x80 || thePos == theText.size()) return thePos;
		if (theCodePage == CP_UTF8)
		{
			if (c < 0xC2 || c > 0xF4) return thePos;
			int aCount = c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
			while (aCount-- && thePos < theText.size() && (theText[thePos] & 0xC0) == 0x80)
				++thePos;
		}
		else if (IsDBCSLeadByteEx(theCodePage == 54936 ? 936 : theCodePage, c))
		{
			if ((theCodePage == 936 || theCodePage == 54936) && theText.size() - thePos >= 3 &&
				theText[thePos] >= '0' && theText[thePos] <= '9' &&
				IsDBCSLeadByteEx(936, (BYTE)theText[thePos + 1]) &&
				theText[thePos + 2] >= '0' && theText[thePos + 2] <= '9')
				return thePos + 3;
			if ((unsigned char)theText[thePos] >= 0x40) ++thePos;
		}
		return thePos;
	}

	// Return only characters fully contained in the requested byte range.
	inline std::string Slice(const std::string& s, int theOffset, int theLength, UINT theCodePage = GetACP())
	{
		size_t aLeft = (std::max)(0, theOffset);
		if (aLeft >= s.size() || !theLength) return {};
		size_t aRight = theLength < 0 ? s.size() : (std::min)(s.size(), aLeft + (size_t)theLength);
		size_t i = 0;
		while (i < aLeft) i = Next(s, i, theCodePage);
		size_t aStart = i;
		while (i < aRight)
		{
			size_t j = Next(s, i, theCodePage);
			if (j > aRight) break;
			i = j;
		}
		return s.substr(aStart, i - aStart);
	}

	// The localized bitmap renderer allocates a surface by byte count.
	// Only extend the scratch copy if the measured ink would be clipped.
	inline std::string PadBitmapLine(std::string theLine, int theByteWidth, int thePixelWidth)
	{
		if (theByteWidth <= 0 || thePixelWidth <= 0) return theLine;
		size_t bytes = 1 + (thePixelWidth - 1) / theByteWidth;
		if (bytes > theLine.size()) theLine.resize(bytes, ' ');
		return theLine;
	}

	inline bool IsWord(char c)
	{
		return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
	}

	inline bool InSet(const std::string& s, size_t i, size_t j, UINT theCodePage, const wchar_t* theSet)
	{
		wchar_t c;
		if (j == i + 1) c = (unsigned char)s[i];
		else if (MultiByteToWideChar(theCodePage, 0, s.data() + i, (int)(j - i), &c, 1) != 1) return false;
		return c && std::wcschr(theSet, c);
	}

	// Both callbacks take [start, end) byte positions. Probe complete runs, not
	// isolated bytes. Exponential search also bounds work on long unbroken text.
	template<class Measure, class Emit>
	void ForLines(const std::string& s, int theWidth, Measure measure, Emit emit, UINT theCodePage = GetACP())
	{
		if (s.empty() || theWidth <= 0) return;
		std::vector<size_t> aPos;
		size_t i = 0;
		for (;;)
		{
			aPos.clear();
			aPos.push_back(i);
			while (i < s.size() && s[i] != '\n' && s[i] != '\r')
			{
				i = Next(s, i, theCodePage);
				aPos.push_back(i);
			}
			size_t aLast = aPos.size() - 1;
			if (!aLast) emit(i, i);
			for (size_t aStart = 0; aStart < aLast; )
			{
				// Always consume at least one complete character, even in a tiny rect.
				size_t aFit = aStart + 1;
				while (aFit < aLast)
				{
					size_t aProbe = aFit + (std::min)(aFit - aStart, aLast - aFit);
					if (measure(aPos[aStart], aPos[aProbe]) <= theWidth)
					{
						aFit = aProbe;
						continue;
					}
					while (aFit + 1 < aProbe)
					{
						size_t aMid = aFit + (aProbe - aFit) / 2;
						if (measure(aPos[aStart], aPos[aMid]) <= theWidth) aFit = aMid;
						else aProbe = aMid;
					}
					break;
				}
				if (aFit == aLast)
				{
					emit(aPos[aStart], aPos[aLast]);
					break;
				}

				// Prefer a nearby clause boundary. Do not break a Latin word or
				// number unless it cannot fit even at the beginning of a line.
				auto closes = [&](size_t k) {
					return InSet(s, aPos[k], aPos[k + 1], theCodePage,
						L",.!?;:)]}\uFF0C\u3002\uFF01\uFF1F\u3001\uFF1B\uFF1A\uFF09\u3011\u300B\u201D\u2019");
				};
				auto opens = [&](size_t k) {
					return InSet(s, aPos[k], aPos[k + 1], theCodePage, L"([{\uFF08\u3010\u300A\u201C\u2018");
				};
				// If a closing mark would start the next line, take its
				// preceding character (or the entire number/word) along.
				size_t aEnd = aFit;
				while (aEnd > aStart + 1 && closes(aEnd)) --aEnd;
				size_t aWord = aEnd;
				while (aWord > aStart && IsWord(s[aPos[aWord]]) && IsWord(s[aPos[aWord - 1]])) --aWord;
				if (aWord > aStart) aEnd = aWord;
				while (aEnd > aStart + 1 && opens(aEnd - 1)) --aEnd;
				for (size_t j = aEnd; j > aStart; --j)
				{
					if (!closes(j - 1) || closes(j)) continue;
					if (measure(aPos[aStart], aPos[j]) >= theWidth - theWidth / 5) aEnd = j;
					break;
				}

				size_t aTrim = aEnd;
				while (aTrim > aStart && s[aPos[aTrim - 1]] == ' ') --aTrim;
				if (aTrim != aStart) emit(aPos[aStart], aPos[aTrim]);
				aStart = aEnd;
				while (aStart < aLast && s[aPos[aStart]] == ' ') ++aStart;
			}
			if (i == s.size()) break;
			if (s[i++] == '\r' && i < s.size() && s[i] == '\n') ++i;
		}
	}

	template<class Measure>
	std::vector<std::string> Wrap(const std::string& s, int theWidth, Measure measure, UINT theCodePage = GetACP())
	{
		std::vector<std::string> aLines;
		ForLines(s, theWidth,
			[&](size_t i, size_t j) { return measure(s.substr(i, j - i)); },
			[&](size_t i, size_t j) { aLines.push_back(s.substr(i, j - i)); }, theCodePage);
		return aLines;
	}
}
