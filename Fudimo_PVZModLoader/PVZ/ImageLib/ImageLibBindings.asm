.686p
.model flat
option casemap:none

.const
PVZ_5CC070 dd 05CC070h
PVZ_5CC110 dd 05CC110h
PVZ_5CC170 dd 05CC170h
PVZ_5CC1B0 dd 05CC1B0h
PVZ_5CC1E0 dd 05CC1E0h
PVZ_5CC210 dd 05CC210h
PVZ_5CC250 dd 05CC250h
PVZ_5CC290 dd 05CC290h
PVZ_5CC2B0 dd 05CC2B0h
PVZ_5CC2C0 dd 05CC2C0h
PVZ_5CC310 dd 05CC310h
PVZ_5CC4B0 dd 05CC4B0h
PVZ_5CC610 dd 05CC610h
PVZ_5CC650 dd 05CC650h
PVZ_5CD0F0 dd 05CD0F0h
PVZ_5CFA30 dd 05CFA30h
PVZ_5CFD40 dd 05CFD40h
PVZ_5CFFB0 dd 05CFFB0h
PVZ_5D0080 dd 05D0080h
PVZ_5D00B0 dd 05D00B0h
PVZ_5D00C0 dd 05D00C0h
PVZ_5D00E0 dd 05D00E0h
PVZ_5D0110 dd 05D0110h

.code

;  ImageLib::Image::Image()
??0Image@ImageLib@@QAE@XZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	mov eax, dword ptr [ebp-16]
	call dword ptr [PVZ_5CC250]
	mov eax, dword ptr [ebp-16]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
??0Image@ImageLib@@QAE@XZ endp

;  ImageLib::Image::~Image()
??1Image@ImageLib@@UAE@XZ proc public
	jmp dword ptr [PVZ_5CC290]
??1Image@ImageLib@@UAE@XZ endp

; int ImageLib::Image::GetHeight()
?GetHeight@Image@ImageLib@@QAEHXZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	mov eax, dword ptr [ebp-16]
	call dword ptr [PVZ_5CC2B0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetHeight@Image@ImageLib@@QAEHXZ endp

; unsigned long* ImageLib::Image::GetBits()
?GetBits@Image@ImageLib@@QAEPAKXZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	mov eax, dword ptr [ebp-16]
	call dword ptr [PVZ_5CC2C0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetBits@Image@ImageLib@@QAEPAKXZ endp

; PakInterfaceBase* GetPakPtr_ImageLib()
?GetPakPtr_ImageLib@@YAPAVPakInterfaceBase@@XZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5CC070]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetPakPtr_ImageLib@@YAPAVPakInterfaceBase@@XZ endp

; PFILE* p_fopen_ImageLib(const char* theFileName)
?p_fopen_ImageLib@@YAPAVPFILE@@PBD@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	mov eax, dword ptr [ebp+8]
	call dword ptr [PVZ_5CC110]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?p_fopen_ImageLib@@YAPAVPFILE@@PBD@Z endp

; int p_fclose_ImageLib(PFILE* theFile)
?p_fclose_ImageLib@@YAHPAVPFILE@@@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	mov esi, dword ptr [ebp+8]
	call dword ptr [PVZ_5CC170]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?p_fclose_ImageLib@@YAHPAVPFILE@@@Z endp

; int p_fseek_ImageLib(PFILE* theFile, long theOffset)
?p_fseek_ImageLib@@YAHPAVPFILE@@J@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	mov esi, dword ptr [ebp+12]
	mov edi, dword ptr [ebp+8]
	call dword ptr [PVZ_5CC1B0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?p_fseek_ImageLib@@YAHPAVPFILE@@J@Z endp

; int p_ftell_ImageLib(PFILE* theFile)
?p_ftell_ImageLib@@YAHPAVPFILE@@@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	mov esi, dword ptr [ebp+8]
	call dword ptr [PVZ_5CC1E0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?p_ftell_ImageLib@@YAHPAVPFILE@@@Z endp

; int p_fread_ImageLib(void* thePtr, int theSize, int theCount, PFILE* theFile)
?p_fread_ImageLib@@YAHPAXHHPAVPFILE@@@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	push dword ptr [ebp+8]
	mov esi, dword ptr [ebp+20]
	mov edi, dword ptr [ebp+16]
	mov ebx, dword ptr [ebp+12]
	call dword ptr [PVZ_5CC210]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?p_fread_ImageLib@@YAHPAXHHPAVPFILE@@@Z endp

; ImageLib::Image* GetPNGImage()
?GetPNGImage@@YAPAVImage@ImageLib@@XZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5CC310]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetPNGImage@@YAPAVImage@ImageLib@@XZ endp

; ImageLib::Image* GetTGAImage()
?GetTGAImage@@YAPAVImage@ImageLib@@XZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5CC4B0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetTGAImage@@YAPAVImage@ImageLib@@XZ endp

; int ReadBlobBlock(PFILE* fp, char* data)
?ReadBlobBlock@@YAHPAVPFILE@@PAD@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	push dword ptr [ebp+12]
	mov eax, dword ptr [ebp+8]
	call dword ptr [PVZ_5CC610]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?ReadBlobBlock@@YAHPAVPFILE@@PAD@Z endp

; ImageLib::Image* GetGIFImage()
?GetGIFImage@@YAPAVImage@ImageLib@@XZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5CC650]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetGIFImage@@YAPAVImage@ImageLib@@XZ endp

; bool ImageLib::WriteJPEGImage(const std_string_PVZ& theFileName, ImageLib::Image* theImage, int theQuality)
?WriteJPEGImage@ImageLib@@YA_NABVstd_string_PVZ@@PAVImage@1@H@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	push dword ptr [ebp+16]
	push dword ptr [ebp+12]
	push dword ptr [ebp+8]
	call dword ptr [PVZ_5CD0F0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?WriteJPEGImage@ImageLib@@YA_NABVstd_string_PVZ@@PAVImage@1@H@Z endp

; bool ImageLib::WritePNGImage(const std_string_PVZ& theFileName, ImageLib::Image* theImage)
?WritePNGImage@ImageLib@@YA_NABVstd_string_PVZ@@PAVImage@1@@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	push dword ptr [ebp+12]
	push dword ptr [ebp+8]
	call dword ptr [PVZ_5CFA30]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?WritePNGImage@ImageLib@@YA_NABVstd_string_PVZ@@PAVImage@1@@Z endp

; ImageLib::Image* GetJPEGImage()
?GetJPEGImage@@YAPAVImage@ImageLib@@XZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5CFD40]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetJPEGImage@@YAPAVImage@ImageLib@@XZ endp

; void ImageLib::InitJPEG2000()
?InitJPEG2000@ImageLib@@YAXXZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5CFFB0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?InitJPEG2000@ImageLib@@YAXXZ endp

; void ImageLib::CloseJPEG2000()
?CloseJPEG2000@ImageLib@@YAXXZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5D0080]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?CloseJPEG2000@ImageLib@@YAXXZ endp

; void ImageLib::SetJ2KCodecKey(const std_string_PVZ& theKey)
?SetJ2KCodecKey@ImageLib@@YAXABVstd_string_PVZ@@@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	mov eax, dword ptr [ebp+8]
	call dword ptr [PVZ_5D00B0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?SetJ2KCodecKey@ImageLib@@YAXABVstd_string_PVZ@@@Z endp

; void Pak_seek(void* data_source, int offset)
?Pak_seek@@YAXPAXH@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	push dword ptr [ebp+12]
	push dword ptr [ebp+8]
	call dword ptr [PVZ_5D00C0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?Pak_seek@@YAXPAXH@Z endp

; void Pak_read(void* ptr, int size, void* data_source)
?Pak_read@@YAXPAXH0@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	push dword ptr [ebp+16]
	push dword ptr [ebp+12]
	push dword ptr [ebp+8]
	call dword ptr [PVZ_5D00E0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?Pak_read@@YAXPAXH0@Z endp

; ImageLib::Image* ImageLib::GetJPEG2000Image()
?GetJPEG2000Image@ImageLib@@YAPAVImage@1@XZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5D0110]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetJPEG2000Image@ImageLib@@YAPAVImage@1@XZ endp

end
