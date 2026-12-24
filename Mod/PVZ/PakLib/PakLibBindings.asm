.686p
.model flat
option casemap:none

.const
PVZ_5D7B10 dd 05D7B10h
PVZ_5D84D0 dd 05D84D0h
PVZ_5D8A30 dd 05D8A30h

.code

; PakInterfaceBase* GetPakPtr()
?GetPakPtr@@YAPAVPakInterfaceBase@@XZ proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	call dword ptr [PVZ_5D7B10]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?GetPakPtr@@YAPAVPakInterfaceBase@@XZ endp

; void FixFileName(const char* theFileName, char* theUpperName)
?FixFileName@@YAXPBDPAD@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	push dword ptr [ebp+12]
	mov ecx, dword ptr [ebp+8]
	call dword ptr [PVZ_5D84D0]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret
?FixFileName@@YAXPBDPAD@Z endp

; PFILE* PakInterface::FOpen(const char* theFileName, const char* theAccess)
?FOpen@PakInterface@@UAEPAVPFILE@@PBD0@Z proc public
	jmp dword ptr [0676AA8h]
?FOpen@PakInterface@@UAEPAVPFILE@@PBD0@Z endp

; int PakInterface::FClose(PFILE* theFile)
?FClose@PakInterface@@UAEHPAVPFILE@@@Z proc public
	jmp dword ptr [0676AACh]
?FClose@PakInterface@@UAEHPAVPFILE@@@Z endp

; int PakInterface::FSeek(PFILE* theFile, int theOffset, int theOrigin)
?FSeek@PakInterface@@UAEHPAVPFILE@@HH@Z proc public
	jmp dword ptr [0676AB0h]
?FSeek@PakInterface@@UAEHPAVPFILE@@HH@Z endp

; int PakInterface::FTell(PFILE* theFile)
?FTell@PakInterface@@UAEHPAVPFILE@@@Z proc public
	jmp dword ptr [0676AB4h]
?FTell@PakInterface@@UAEHPAVPFILE@@@Z endp

; unsigned int PakInterface::FRead(void* thePtr, int theElemSize, int theCount, PFILE* theFile)
?FRead@PakInterface@@UAEIPAXHHPAVPFILE@@@Z proc public
	jmp dword ptr [0676AB8h]
?FRead@PakInterface@@UAEIPAXHHPAVPFILE@@@Z endp

; int PakInterface::FGetC(PFILE* theFile)
?FGetC@PakInterface@@UAEHPAVPFILE@@@Z proc public
	jmp dword ptr [0676ABCh]
?FGetC@PakInterface@@UAEHPAVPFILE@@@Z endp

; int PakInterface::UnGetC(int theChar, PFILE* theFile)
?UnGetC@PakInterface@@UAEHHPAVPFILE@@@Z proc public
	jmp dword ptr [0676AC0h]
?UnGetC@PakInterface@@UAEHHPAVPFILE@@@Z endp

; char* PakInterface::FGetS(char* theArg1, int theArg2, PFILE* theArg3)
?FGetS@PakInterface@@UAEPADPADHPAVPFILE@@@Z proc public
	jmp dword ptr [0676AC8h]
?FGetS@PakInterface@@UAEPADPADHPAVPFILE@@@Z endp

; int PakInterface::FEof(PFILE* theFile)
?FEof@PakInterface@@UAEHPAVPFILE@@@Z proc public
	jmp dword ptr [0676ACCh]
?FEof@PakInterface@@UAEHPAVPFILE@@@Z endp

; void* PakInterface::FindFirstFileA(const char* theArg1, WIN32_FIND_DATAA* theArg2)
?FindFirstFileA@PakInterface@@UAEPAXPBDPAU_WIN32_FIND_DATAA@@@Z proc public
	jmp dword ptr [0676AD0h]
?FindFirstFileA@PakInterface@@UAEPAXPBDPAU_WIN32_FIND_DATAA@@@Z endp

; int PakInterface::FindNextFileA(void* theArg1, WIN32_FIND_DATAA* theArg2)
?FindNextFileA@PakInterface@@UAEHPAXPAU_WIN32_FIND_DATAA@@@Z proc public
	jmp dword ptr [0676AD4h]
?FindNextFileA@PakInterface@@UAEHPAXPAU_WIN32_FIND_DATAA@@@Z endp

; int PakInterface::FindClose(void* hFindFile)
?FindClose@PakInterface@@UAEHPAX@Z proc public
	jmp dword ptr [0676AD8h]
?FindClose@PakInterface@@UAEHPAX@Z endp

; bool PakInterface::PFindNext(PFindData* theFindData, WIN32_FIND_DATAA* lpFindFileData)
?PFindNext@PakInterface@@QAE_NPAVPFindData@@PAU_WIN32_FIND_DATAA@@@Z proc public
	push ebp
	mov ebp, esp
	push ebx
	push esi
	push edi
	push ecx
	push dword ptr [ebp+12]
	push dword ptr [ebp+8]
	mov eax, dword ptr [ebp-16]
	call dword ptr [PVZ_5D8A30]
	lea esp, [ebp-12]
	pop edi
	pop esi
	pop ebx
	pop ebp
	ret 8
?PFindNext@PakInterface@@QAE_NPAVPFindData@@PAU_WIN32_FIND_DATAA@@@Z endp

; PFILE* PakInterfaceBase::FOpen(const wchar_t* theFileName, const wchar_t* theAccess)
?FOpen@PakInterfaceBase@@UAEPAVPFILE@@PB_W0@Z proc public
	jmp dword ptr [0676AA4h]
?FOpen@PakInterfaceBase@@UAEPAVPFILE@@PB_W0@Z endp

; wchar_t* PakInterfaceBase::FGetS(wchar_t* theArg1, int theArg2, PFILE* theArg3)
?FGetS@PakInterfaceBase@@UAEPA_WPA_WHPAVPFILE@@@Z proc public
	jmp dword ptr [0676AC4h]
?FGetS@PakInterfaceBase@@UAEPA_WPA_WHPAVPFILE@@@Z endp

end
