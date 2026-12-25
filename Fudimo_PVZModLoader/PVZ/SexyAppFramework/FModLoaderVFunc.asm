.686p
.model flat
option casemap:none

.const
; Vtable 00676020 contains the scalar deleting destructor at 005C9D60.
DestroyFModInstance dd 005C9D80h

.code

??1FMOD_INSTANCE@Sexy@@UAE@XZ proc public
	jmp dword ptr [DestroyFModInstance]
??1FMOD_INSTANCE@Sexy@@UAE@XZ endp

end
