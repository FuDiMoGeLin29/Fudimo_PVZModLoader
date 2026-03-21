#include "ModManager.h"
#include <Windows.h>
#include <tchar.h>

// 遍历指定目录，将子目录路径存入 vector（不递归）
bool ListDirectories(const std::string& path, std::vector<std::string>& directories) {
    std::string searchPath = path + "\\*";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);
    if (hFind == INVALID_HANDLE_VALUE) {
        return false; // 无法打开目录
    }

    do {
        // 跳过当前目录和父目录
        if (strcmp(findData.cFileName, ".") == 0 || strcmp(findData.cFileName, "..") == 0)
            continue;

        // 检查是否为目录
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            directories.push_back(path + "\\" + findData.cFileName);
        }
    } while (FindNextFileA(hFind, &findData) != 0);

    FindClose(hFind);
    return true;
}

std::string GetModNameFromFolder(const std::string& modPath) {
    std::string modName = modPath.substr(modPath.find_last_of("\\") + 1);
    //modName = modName.substr(0, modName.find_last_of("."));
    return modName;
}

std::string GetModNameFromDll(const std::string& modPath) {
    std::string modName = modPath.substr(modPath.find_last_of("\\") + 1);
    modName = modName.substr(0, modName.find_last_of("."));
    return modName;
}

void ModManager::LoadMods()
{
	char currentDir[MAX_PATH];
    if (!GetCurrentDirectoryA(MAX_PATH, currentDir))
    {
        MessageBoxA(NULL, "无法获取当前目录", "错误", MB_OK);
        exit(1);
        return;
    }
	std::string modsDir = std::string(currentDir) + "\\mods\\";
    std::vector<std::string> directories;
    if (!ListDirectories(modsDir, directories))
    {
        MessageBoxA(NULL, "无法打开目录", "错误", MB_OK);
        exit(1);
        return;
    }
    for (const auto& directory : directories) {
        ModInformation modInfo;
        std::string aModName = GetModNameFromFolder(directory);
        HMODULE hModule = LoadLibraryA((directory + "\\" + aModName + ".dll").c_str());
        if (!hModule)
        {
            MessageBoxA(NULL, "无法加载Mod DLL!", "错误", MB_OK);
            continue;
        }
    }
}
