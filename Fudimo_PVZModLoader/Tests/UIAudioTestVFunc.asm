; Test doubles for the 1051 Win32 virtual slots used by UIAudioTests.
; No game address is executed. All offsets are from the primary vftable.
.386
.model flat
option casemap:none

extern @TestAddWidget@12:proc
extern @TestRemoveWidget@12:proc
extern @TestSafeDeleteWidget@12:proc
extern @TestPlaySample@12:proc
extern @TestReleaseFoleyInstance@8:proc
extern @TestInitialized@8:proc
extern @TestLoadSound@16:proc
extern @TestFreeSoundId@8:proc
extern @TestReleaseSound@12:proc
extern @TestFindChannel@8:proc
extern @TestDeleteInstance@12:proc
extern _TestReleaseBuffer@4:proc
extern @TestPlayMusic@20:proc
extern @TestUnloadMusic@12:proc
extern @TestIsPlaying@12:proc

extern @TestDeleteFont@12:proc
.const
public _TestFontVTable
_TestFontVTable dword @TestDeleteFont@12
public _TestHostVTable
_TestHostVTable dword 3 dup(0), @TestAddWidget@12, @TestRemoveWidget@12
public _TestAppVTable
_TestAppVTable dword 34 dup(0), @TestSafeDeleteWidget@12    ; LawnApp +88h
               dword 19 dup(0), @TestPlaySample@12         ; +D8h
public _TestFoleyVTable
_TestFoleyVTable dword 0, @TestReleaseFoleyInstance@8   ; SoundInstance::Release
public _TestSoundVTable
_TestSoundVTable dword 0, @TestInitialized@8, 0, @TestLoadSound@16
                 dword @TestReleaseSound@12, 11 dup(0), @TestFreeSoundId@8
public _TestSourceVTable
_TestSourceVTable dword 0, 0, _TestReleaseBuffer@4
TestInstanceVTable dword @TestDeleteInstance@12, 0, ?SetBaseVolume@DSoundInstance@Sexy@@UAEXN@Z
                   dword ?SetBasePan@DSoundInstance@Sexy@@UAEXH@Z
public _TestMusicVTable
_TestMusicVTable dword 0, 0, @TestPlayMusic@20
                 dword 4 dup(0), @TestUnloadMusic@12
                 dword 8 dup(0), @TestIsPlaying@12
.code
?FindFreeChannel@DSoundManager@Sexy@@QAEHXZ proc public
	jmp @TestFindChannel@8
?FindFreeChannel@DSoundManager@Sexy@@QAEHXZ endp

??0DSoundInstance@Sexy@@QAE@PAVDSoundManager@1@PAUIDirectSoundBuffer@@@Z proc public
	mov dword ptr [ecx], offset TestInstanceVTable
	mov eax, [esp+4]
	mov [ecx+4], eax
	mov eax, [esp+8]
	mov [ecx+8], eax
	mov eax, [eax+4]
	mov [ecx+0Ch], eax
	mov eax, ecx
	ret 8
??0DSoundInstance@Sexy@@QAE@PAVDSoundManager@1@PAUIDirectSoundBuffer@@@Z endp

?SetBaseVolume@DSoundInstance@Sexy@@UAEXN@Z proc public
	fld qword ptr [esp+4]
	fstp qword ptr [ecx+18h]
	ret 8
?SetBaseVolume@DSoundInstance@Sexy@@UAEXN@Z endp

?SetBasePan@DSoundInstance@Sexy@@UAEXH@Z proc public
	mov eax, [esp+4]
	mov [ecx+14h], eax
	ret 4
?SetBasePan@DSoundInstance@Sexy@@UAEXH@Z endp
end
