.686p
.model flat

.data
DestroyButtonWidget dd 53F340h

.code

??1ButtonWidget@Sexy@@UAE@XZ proc public
		; 0x53F340 reads this from ECX and returns with a plain ret.
		jmp dword ptr [DestroyButtonWidget]
??1ButtonWidget@Sexy@@UAE@XZ endp

?Update@ButtonWidget@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066FB84h]
?Update@ButtonWidget@Sexy@@UAEXXZ endp

?Draw@ButtonWidget@Sexy@@UAEXPAVGraphics@2@@Z proc public
		jmp dword ptr [0066FB94h]
?Draw@ButtonWidget@Sexy@@UAEXPAVGraphics@2@@Z endp

?SetDisabled@ButtonWidget@Sexy@@UAEX_N@Z proc public
		jmp dword ptr [0066FBC0h]
?SetDisabled@ButtonWidget@Sexy@@UAEX_N@Z endp

?MouseEnter@ButtonWidget@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066FBF4h]
?MouseEnter@ButtonWidget@Sexy@@UAEXXZ endp

?MouseLeave@ButtonWidget@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066FBF8h]
?MouseLeave@ButtonWidget@Sexy@@UAEXXZ endp

?MouseMove@ButtonWidget@Sexy@@UAEXHH@Z proc public
		jmp dword ptr [0066FBFCh]
?MouseMove@ButtonWidget@Sexy@@UAEXHH@Z endp

?MouseDown@ButtonWidget@Sexy@@UAEXHHHH@Z proc public
		jmp dword ptr [0066FC00h]
?MouseDown@ButtonWidget@Sexy@@UAEXHHHH@Z endp

?MouseDown@ButtonWidget@Sexy@@UAEXHHH@Z proc public
		jmp dword ptr [0066FC04h]
?MouseDown@ButtonWidget@Sexy@@UAEXHHH@Z endp

?MouseUp@ButtonWidget@Sexy@@UAEXHHHH@Z proc public
		jmp dword ptr [0066FC08h]
?MouseUp@ButtonWidget@Sexy@@UAEXHHHH@Z endp

?MouseUp@ButtonWidget@Sexy@@UAEXHHH@Z proc public
		jmp dword ptr [0066FC0Ch]
?MouseUp@ButtonWidget@Sexy@@UAEXHHH@Z endp

?MouseUp@ButtonWidget@Sexy@@UAEXHH@Z proc public
		jmp dword ptr [0066FC10h]
?MouseUp@ButtonWidget@Sexy@@UAEXHH@Z endp

?DrawButtonImage@ButtonWidget@Sexy@@UAEXPAVGraphics@2@PAVImage@2@PBV?$TRect@H@2@HH@Z proc public
		jmp dword ptr [0066FC44h]
?DrawButtonImage@ButtonWidget@Sexy@@UAEXPAVGraphics@2@PAVImage@2@PBV?$TRect@H@2@HH@Z endp

?SetFont@ButtonWidget@Sexy@@UAEXPAVFont@2@@Z proc public
		jmp dword ptr [0066FC48h]
?SetFont@ButtonWidget@Sexy@@UAEXPAVFont@2@@Z endp

?IsButtonDown@ButtonWidget@Sexy@@UAE_NXZ proc public
		jmp dword ptr [0066FC4Ch]
?IsButtonDown@ButtonWidget@Sexy@@UAE_NXZ endp

end