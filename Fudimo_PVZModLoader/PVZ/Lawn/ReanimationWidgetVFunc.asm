.686p
.model flat

.data
DestroyReanimationWidget dd 457A10h

.code

??1ReanimationWidget@@UAE@XZ proc public
		; 0x457A10 takes this on the stack and pops it with ret 4.
		push ecx
		call dword ptr [DestroyReanimationWidget]
		ret
??1ReanimationWidget@@UAE@XZ endp

?Update@ReanimationWidget@@UAEXXZ proc public
		jmp dword ptr [00668080h]
?Update@ReanimationWidget@@UAEXXZ endp

?Draw@ReanimationWidget@@UAEXPAVGraphics@Sexy@@@Z proc public
		jmp dword ptr [00668090h]
?Draw@ReanimationWidget@@UAEXPAVGraphics@Sexy@@@Z endp

end