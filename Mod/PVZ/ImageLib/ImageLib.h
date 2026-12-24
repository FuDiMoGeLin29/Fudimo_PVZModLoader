#pragma once
#include "../PVZForward.h"

namespace ImageLib
{
class Image
{
public:
	int mWidth;
	int mHeight;
	unsigned long* mBits;

	Image();
	virtual ~Image();
	int GetWidth() const { return mWidth; }
	int GetHeight();
	unsigned long* GetBits();
};
}

PakInterfaceBase* GetPakPtr_ImageLib();  // 0x5CC070

PFILE* p_fopen_ImageLib(const char* theFileName);  // 0x5CC110

int p_fclose_ImageLib(PFILE* theFile);  // 0x5CC170

int p_fseek_ImageLib(PFILE* theFile, long theOffset);  // 0x5CC1B0

int p_ftell_ImageLib(PFILE* theFile);  // 0x5CC1E0

int p_fread_ImageLib(void* thePtr, int theSize, int theCount, PFILE* theFile);  // 0x5CC210

ImageLib::Image* GetPNGImage();  // 0x5CC310

ImageLib::Image* GetTGAImage();  // 0x5CC4B0

int ReadBlobBlock(PFILE* fp, char* data);  // 0x5CC610

ImageLib::Image* GetGIFImage();  // 0x5CC650

namespace ImageLib { bool WriteJPEGImage(const std_string_PVZ& theFileName, ImageLib::Image* theImage, int theQuality); }  // 0x5CD0F0

namespace ImageLib { bool WritePNGImage(const std_string_PVZ& theFileName, ImageLib::Image* theImage); }  // 0x5CFA30

ImageLib::Image* GetJPEGImage();  // 0x5CFD40

namespace ImageLib { void InitJPEG2000(); }  // 0x5CFFB0

namespace ImageLib { void CloseJPEG2000(); }  // 0x5D0080

namespace ImageLib { void SetJ2KCodecKey(const std_string_PVZ& theKey); }  // 0x5D00B0

void Pak_seek(void* data_source, int offset);  // 0x5D00C0

void Pak_read(void* ptr, int size, void* data_source);  // 0x5D00E0

namespace ImageLib { ImageLib::Image* GetJPEG2000Image(); }  // 0x5D0110
