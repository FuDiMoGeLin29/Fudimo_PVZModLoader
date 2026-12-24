.686p
.model flat

.data
DestroyAlmanacDialog dd 4018A0h

.code

??1AlmanacDialog@@UAE@XZ proc public
		jmp dword ptr [DestroyAlmanacDialog]
??1AlmanacDialog@@UAE@XZ endp

?RemovedFromManager@AlmanacDialog@@UAEXPAVWidgetManager@Sexy@@@Z proc public
		jmp dword ptr [00655614h]
?RemovedFromManager@AlmanacDialog@@UAEXPAVWidgetManager@Sexy@@@Z endp

?Update@AlmanacDialog@@UAEXXZ proc public
		jmp dword ptr [00655618h]
?Update@AlmanacDialog@@UAEXXZ endp

?Draw@AlmanacDialog@@UAEXPAVGraphics@Sexy@@@Z proc public
		jmp dword ptr [00655628h]
?Draw@AlmanacDialog@@UAEXPAVGraphics@Sexy@@@Z endp

?MouseUp@AlmanacDialog@@UAEXHHH@Z proc public
		jmp dword ptr [006556A0h]
?MouseUp@AlmanacDialog@@UAEXHHH@Z endp

?MouseDown@AlmanacDialog@@UAEXHHH@Z proc public
		jmp dword ptr [00655698h]
?MouseDown@AlmanacDialog@@UAEXHHH@Z endp

end
