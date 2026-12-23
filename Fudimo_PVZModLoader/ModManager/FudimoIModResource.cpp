#include "FudimoIModResource.h"
#include "ModManager.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include <direct.h>
#include <intrin.h>

namespace
{
	LawnApp* GetLawnApp()
	{
		return *(LawnApp**)0x6A9EC0;
	}

	//LawnApp 中还没有声明音效管理器和音乐接口
	void* GetSoundManager(LawnApp* theApp)
	{
		return *(void**)((char*)theApp + 0x4B4);
	}

	void* GetMusicInterface(LawnApp* theApp)
	{
		return *(void**)((char*)theApp + 0x374);
	}

	bool EnterModDirectory(ModInformation* theMod, std::string& theOldDirectory)
	{
		char aBuffer[MAX_PATH];
		if (_getcwd(aBuffer, MAX_PATH) == nullptr)
		{
			return false;
		}
		theOldDirectory = aBuffer;
		return _chdir(theMod->mDllDirectory.c_str()) == 0;
	}

	// int DSoundManager::LoadSound(const std::string&) [0x5C6B90]
	int CallLoadSound(void* theSoundManager, const char* theFileName)
	{
		std_string_PVZ aPath(theFileName);
		int aResult = -1;
		uintptr_t func = 0x5C6B90;
		_asm
		{
			lea eax, aPath
			push eax
			mov ecx, theSoundManager
			call func
			mov aResult, eax
		}
		return aResult;
	}

	// bool BassMusicInterface::LoadMusic(int, const std::string&) [0x5C8A10]
	bool CallLoadMusic(void* theMusicInterface, int theSongId, const char* theFileName)
	{
		std_string_PVZ aPath(theFileName);
		unsigned char aResult = 0;
		uintptr_t func = 0x5C8A10;
		_asm
		{
			lea eax, aPath
			push eax
			push theSongId
			mov ecx, theMusicInterface
			call func
			mov aResult, al
		}
		return aResult != 0;
	}

	// void BassMusicInterface::PlayMusic(int, int, bool) [0x5C8D20]
	void CallPlayMusic(void* theMusicInterface, int theSongId, int theOffset, bool theNoLoop)
	{
		uintptr_t func = 0x5C8D20;
		_asm
		{
			movzx eax, byte ptr theNoLoop
			push eax
			push theOffset
			push theSongId
			mov ecx, theMusicInterface
			call func
		}
	}

	// void BassMusicInterface::StopMusic(int) [0x5C8E50]
	void CallStopMusic(void* theMusicInterface, int theSongId)
	{
		uintptr_t func = 0x5C8E50;
		_asm
		{
			push theSongId
			mov ecx, theMusicInterface
			call func
		}
	}

	// void LawnApp::PlaySample(int) [0x4560C0]
	void CallPlaySample(LawnApp* theApp, int theSoundId)
	{
		uintptr_t func = 0x4560C0;
		_asm
		{
			push theSoundId
			mov ecx, theApp
			call func
		}
	}
}

int FudimoIModResource::LoadNewSound(const char* theFilename)
{
	if (!mAudioReady || theFilename == nullptr)
	{
		return -1;
	}
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod == nullptr)
	{
		return -1;
	}
	LawnApp* anApp = GetLawnApp();
	if (anApp == nullptr)
	{
		return -1;
	}
	void* aSoundManager = GetSoundManager(anApp);
	if (aSoundManager == nullptr)
	{
		return -1;
	}
	std::string aOldDirectory;
	if (!EnterModDirectory(aMod, aOldDirectory))
	{
		return -1;
	}
	int aResult = CallLoadSound(aSoundManager, theFilename);
	_chdir(aOldDirectory.c_str());
	return aResult;
}

void FudimoIModResource::PlayNewSound(int theSoundId)
{
	if (!mAudioReady || theSoundId < 0)
	{
		return;
	}
	LawnApp* anApp = GetLawnApp();
	if (anApp != nullptr)
	{
		CallPlaySample(anApp, theSoundId);
	}
}

int FudimoIModResource::LoadNewMusic(const char* theFilename)
{
	if (!mAudioReady || theFilename == nullptr)
	{
		return -1;
	}
	ModInformation* aMod = gModManager->getCurrentMod(_ReturnAddress());
	if (aMod == nullptr)
	{
		return -1;
	}
	LawnApp* anApp = GetLawnApp();
	if (anApp == nullptr)
	{
		return -1;
	}
	void* aMusicInterface = GetMusicInterface(anApp);
	if (aMusicInterface == nullptr)
	{
		return -1;
	}

	std::string aKey = aMod->mModId + "|" + theFilename;
	auto anExisting = mMusicIds.find(aKey);
	if (anExisting != mMusicIds.end())
	{
		return anExisting->second;
	}

	int aMusicId = mNextMusicId++;
	std::string aOldDirectory;
	if (!EnterModDirectory(aMod, aOldDirectory))
	{
		return -1;
	}
	bool aLoaded = CallLoadMusic(aMusicInterface, aMusicId, theFilename);
	_chdir(aOldDirectory.c_str());
	if (!aLoaded)
	{
		return -1;
	}
	mMusicIds[aKey] = aMusicId;
	return aMusicId;
}

void FudimoIModResource::PlayNewMusic(int theMusicId, bool theLoop)
{
	if (!mAudioReady || theMusicId < 0)
	{
		return;
	}
	LawnApp* anApp = GetLawnApp();
	if (anApp == nullptr)
	{
		return;
	}
	void* aMusicInterface = GetMusicInterface(anApp);
	if (aMusicInterface == nullptr)
	{
		return;
	}
	CallPlayMusic(aMusicInterface, theMusicId, 0, !theLoop);
}

void FudimoIModResource::StopNewMusic(int theMusicId)
{
	if (!mAudioReady || theMusicId < 0)
	{
		return;
	}
	LawnApp* anApp = GetLawnApp();
	if (anApp == nullptr)
	{
		return;
	}
	void* aMusicInterface = GetMusicInterface(anApp);
	if (aMusicInterface == nullptr)
	{
		return;
	}
	CallStopMusic(aMusicInterface, theMusicId);
}

void FudimoIModResource::Init()
{
	//游戏资源加载完成后才可以使用音频接口
	HookBegin((LPVOID)0x452CB0, [](Register& reg) {
		gModManager->getIModResource()->mAudioReady = true;
		});
}
