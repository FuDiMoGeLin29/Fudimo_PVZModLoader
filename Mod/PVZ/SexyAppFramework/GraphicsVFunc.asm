.686p
.model flat
option casemap:none

.const
; 0067254C points at the scalar deleting destructor. The compiler handles deletion.
DestroyGraphics dd 00586B10h

.code

??1Graphics@Sexy@@UAE@XZ proc public
	jmp dword ptr [DestroyGraphics]
??1Graphics@Sexy@@UAE@XZ endp

end
