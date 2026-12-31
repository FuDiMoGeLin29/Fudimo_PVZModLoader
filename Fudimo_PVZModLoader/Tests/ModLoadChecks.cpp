#include "../ModManager/ModLoadChecks.h"
#include <cassert>
#include <cstdio>

int main()
{
	DisabledFolders folders;
	assert(ParseDisabledFolders("\xEF\xBB\xBF  ExampleMod \r\n\nExample2\n", folders));
	assert(folders.count(L"  ExampleMod "));
	assert(folders.count(L"examplemod") && folders.count(L"Example2") && !folders.count(L"Example"));
	assert(ParseDisabledFolders(" Padded\r\" Twin\"\r\"Wide \"\r", folders));
	assert(folders.count(L"Padded") && folders.count(L" Padded"));
	assert(folders.count(L" Twin") && !folders.count(L"Twin"));
	assert(folders.count(L"Wide ") && !folders.count(L"Wide"));
	assert(!ParseDisabledFolders("\"Broken\r", folders));
	assert(!ParseDisabledFolders("\"bad\"name\"\n", folders));
	assert(ParseDisabledFolders("first\rSECOND\rfirst\r\n", folders));
	assert(folders.size() == 2 && folders.count(L"first") && folders.count(L"second"));
	assert(ParseDisabledFolders("\xEF\xBB\xBF\xE3\x80\x80\xE4\xB8\xAD\xE6\x96\x87\t", folders));
	assert(folders.count(L"\u4E2D\u6587"));
	assert(ParseDisabledFolders(std::string_view("\xff\xfe""A\0\r\0B\0", 8), folders));
	assert(folders.count(L"a") && folders.count(L"b"));
	assert(ParseDisabledFolders(std::string_view("\xfe\xff\0A\0\r\0B", 8), folders));
	assert(folders.count(L"a") && folders.count(L"b"));
	assert(ParseDisabledFolders(std::string_view("\xff\xfe\0\0""A\0\0\0", 8), folders) && folders.count(L"a"));
	assert(ParseDisabledFolders(std::string_view("\0\0\xfe\xff\0\0\0A", 8), folders) && folders.count(L"a"));
	assert(!ParseDisabledFolders("\xEF\xBB\xBF""A\r\n\xE2", folders));
	assert(!ParseDisabledFolders(std::string_view("\xff\xfe""A\0B", 5), folders));
	assert(!ParseDisabledFolders(std::string_view("\xff\xfe\0\xd8", 4), folders));
	assert(!ParseDisabledFolders(std::string_view("\0\0\xfe\xff\0\x11\0\0", 8), folders));
	assert(!ParseDisabledFolders(std::string_view("X\0Y", 3), folders));
	assert(folders.size() == 1 && folders.count(L"a"));
	std::string leaf;
	if (GetACP() == 936)
	{
		assert(ModPathToAnsi(L"A\u4E57B", leaf) && leaf == "A\x81\x5c""B");
		assert(ParseDisabledFolders(leaf, folders) && folders.count(L"a\u4E57b"));
	}

	wchar_t temp[MAX_PATH], path[MAX_PATH];
	DWORD size = GetTempPathW(MAX_PATH, temp);
	assert(size && size < MAX_PATH && GetTempFileNameW(temp, L"FDM", 0, path));
	HANDLE file = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
		FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	assert(file != INVALID_HANDLE_VALUE);
	assert(!ReadDisabledFolders(path, folders) && !folders.empty());
	assert(CloseHandle(file));
	assert(ReadDisabledFolders(path, folders) && folders.empty());
	puts("PASS: disabled list encodings, line endings, ordinal case, lock and missing file");

	std::vector<std::string> deps;
	const char* ids[] = { "First", "Second", nullptr };
	assert(CopyModDependencies(nullptr, 0, deps));
	assert(!CopyModDependencies(nullptr, 1, deps));
	assert(!CopyModDependencies(ids, -1, deps));
	assert(!CopyModDependencies(ids, 4097, deps));
	assert(!CopyModDependencies(ids, 3, deps) && deps.empty());
	assert(CopyModDependencies(ids, 2, deps));
	assert(deps.size() == 2 && deps[1] == "Second");
}
