#include "ModArtwork.h"
#include <algorithm>
#include <charconv>
#include <memory>
#include <wincodec.h>
#include <wrl/client.h>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace ModArtwork
{
	using Microsoft::WRL::ComPtr;
	constexpr DWORD MAX_BYTES = 8 * 1024 * 1024;
	constexpr UINT MAX_SIDE = 4096;
	constexpr UINT MAX_PIXELS = 8 * 1024 * 1024;

	// 清单图片跟随各自的 Mod 分发，不按文件名借用其他 Mod 的同名资源。
	static bool GetPath(const ModInformation& theMod, const std::string& theName, std::wstring& thePath)
	{
		if (theName.empty() || theName.size() >= MAX_PATH || theMod.mDllDirectory.empty()) return false;
		wchar_t aName[MAX_PATH], aDirectory[MAX_PATH];
		if (!MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, theName.c_str(), -1, aName, MAX_PATH) ||
			!MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, theMod.mDllDirectory.c_str(), -1, aDirectory, MAX_PATH))
			return false;

		std::wstring aRelative(aName);
		if (aRelative.find_first_of(L":*?\"<>|") != std::wstring::npos) return false;
		for (auto c : aRelative) if (c < 32) return false;
		thePath = aDirectory;
		for (size_t i = 0;;)
		{
			auto aSeparator = aRelative.find_first_of(L"/\\", i);
			auto aPart = aRelative.substr(i, aSeparator - i);
			if (aPart.empty() || aPart.back() == L'.' || aPart.back() == L' ') return false;
			thePath += L"\\" + aPart;
			DWORD aFlags = GetFileAttributesW(thePath.c_str());
			if (aFlags == INVALID_FILE_ATTRIBUTES || (aFlags & FILE_ATTRIBUTE_REPARSE_POINT)) return false;
			if (aSeparator == std::wstring::npos) return !(aFlags & FILE_ATTRIBUTE_DIRECTORY);
			if (!(aFlags & FILE_ATTRIBUTE_DIRECTORY)) return false;
			i = aSeparator + 1;
		}
	}

	static bool ReadBytes(const ModInformation& theMod, const std::string& theName, std::vector<BYTE>& theBytes)
	{
		std::wstring aPath;
		if (!GetPath(theMod, theName, aPath)) return false;
		HANDLE aHandle = CreateFileW(aPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
			FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
		if (aHandle == INVALID_HANDLE_VALUE) return false;
		std::unique_ptr<void, decltype(&CloseHandle)> aFile(aHandle, CloseHandle);
		BY_HANDLE_FILE_INFORMATION aInfo{};
		if (GetFileType(aHandle) != FILE_TYPE_DISK || !GetFileInformationByHandle(aHandle, &aInfo) ||
			(aInfo.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) || aInfo.nFileSizeHigh ||
			aInfo.nFileSizeLow < 8 || aInfo.nFileSizeLow > MAX_BYTES) return false;
		theBytes.resize(aInfo.nFileSizeLow);
		DWORD aRead = 0;
		return ReadFile(aHandle, theBytes.data(), aInfo.nFileSizeLow, &aRead, nullptr) && aRead == aInfo.nFileSizeLow;
	}

	static bool ReadResource(HMODULE theModule, unsigned int theId, std::vector<BYTE>& theBytes)
	{
		if (!theModule || !theId || theId > 65535) return false;
		auto aRes = FindResourceW(theModule, MAKEINTRESOURCEW(theId), MAKEINTRESOURCEW(10)); // RT_RCDATA
		if (!aRes) return false;
		auto aSize = SizeofResource(theModule, aRes);
		if (aSize < 8 || aSize > MAX_BYTES) return false;
		auto aData = static_cast<const BYTE*>(LockResource(LoadResource(theModule, aRes)));
		if (!aData) return false;
		theBytes.assign(aData, aData + aSize);
		return true;
	}

	struct Apartment
	{
		HRESULT mResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		~Apartment() { if (SUCCEEDED(mResult)) CoUninitialize(); }
	};

	static bool Decode(std::vector<BYTE>& theBytes, int theWidth, int theHeight, Picture& theImage)
	{
		if (theBytes.size() < 8 || theWidth < 1 || theHeight < 1 || theWidth > MAX_SIDE || theHeight > MAX_SIDE)
			return false;
		bool aPng = !memcmp(theBytes.data(), "\x89PNG\r\n\x1A\n", 8);
		if (!aPng && memcmp(theBytes.data(), "\xFF\xD8\xFF", 3)) return false;

		Apartment anApartment;
		if (FAILED(anApartment.mResult) && anApartment.mResult != RPC_E_CHANGED_MODE) return false;
		ComPtr<IWICImagingFactory> aFactory;
		ComPtr<IWICStream> aStream;
		ComPtr<IWICBitmapDecoder> aDecoder;
		ComPtr<IWICBitmapFrameDecode> aFrame;
		UINT w = 0, h = 0;
		if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&aFactory))) ||
			FAILED(aFactory->CreateStream(&aStream)) ||
			FAILED(aStream->InitializeFromMemory(theBytes.data(), (DWORD)theBytes.size())) ||
			FAILED(CoCreateInstance(aPng ? CLSID_WICPngDecoder : CLSID_WICJpegDecoder, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&aDecoder))) ||
			FAILED(aDecoder->Initialize(aStream.Get(), WICDecodeMetadataCacheOnDemand)) ||
			FAILED(aDecoder->GetFrame(0, &aFrame)) || FAILED(aFrame->GetSize(&w, &h)) ||
			!w || !h || w > MAX_SIDE || h > MAX_SIDE || w * h > MAX_PIXELS) return false;

		// 窗口只缓存合适尺寸的副本。先以预乘透明色缩放，最后转成游戏的直通 alpha。
		double aScale = (std::min)((double)theWidth / w, (double)theHeight / h);
		int aWidth = (std::max)(1, (int)(w * aScale + 0.5));
		int aHeight = (std::max)(1, (int)(h * aScale + 0.5));
		ComPtr<IWICBitmapSource> aSource;
		ComPtr<IWICBitmapScaler> aScaler;
		ComPtr<IWICBitmapSource> aResult;
		if (FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, aFrame.Get(), &aSource)) ||
			FAILED(aFactory->CreateBitmapScaler(&aScaler)) ||
			FAILED(aScaler->Initialize(aSource.Get(), aWidth, aHeight, aScale < 1 ? WICBitmapInterpolationModeFant : WICBitmapInterpolationModeNearestNeighbor)) ||
			FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppBGRA, aScaler.Get(), &aResult))) return false;

		Picture aPicture;
		aPicture.mWidth = aWidth;
		aPicture.mHeight = aHeight;
		aPicture.mPixels.resize(aWidth * aHeight);
		if (FAILED(aResult->CopyPixels(nullptr, aWidth * 4, aWidth * aHeight * 4, (BYTE*)aPicture.mPixels.data()))) return false;
		theImage = std::move(aPicture);
		return true;
	}

	bool Load(const ModInformation& theMod, const std::string& theName, int theWidth, int theHeight, Picture& theImage)
	{
		if (theName.empty()) return false;
		std::vector<BYTE> aBytes;
		if (theName.front() == '@')
		{
			unsigned int anId = 0;
			auto anEnd = theName.data() + theName.size();
			auto aParse = std::from_chars(theName.data() + 1, anEnd, anId);
			if (aParse.ec != std::errc() || aParse.ptr != anEnd || theMod.mDataOnly ||
				!ReadResource(theMod.mModuleHandle, anId, aBytes)) return false;
		}
		else if (!ReadBytes(theMod, theName, aBytes)) return false;
		return Decode(aBytes, theWidth, theHeight, theImage);
	}

	bool LoadDefaultIcon(Picture& theImage)
	{
		std::vector<BYTE> aBytes;
		return ReadResource((HMODULE)&__ImageBase, 101, aBytes) && Decode(aBytes, 40, 40, theImage);
	}
}
