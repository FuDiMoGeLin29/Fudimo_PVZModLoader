.686p
.model flat

.data
DestroyBoard dd 408690h
BoardHasPool dd 41C0D0h

.code

?StageHasPool@Board@@QAE_NXZ proc public
		mov eax, ecx
		jmp dword ptr [BoardHasPool]
?StageHasPool@Board@@QAE_NXZ endp

??1Board@@UAE@XZ proc public
		jmp dword ptr [DestroyBoard]
??1Board@@UAE@XZ endp

?KeyChar@Board@@UAEXD@Z proc public
		jmp dword ptr [00656D64h]
?KeyChar@Board@@UAEXD@Z endp

?KeyDown@Board@@UAEXW4KeyCode@Sexy@@@Z proc public
		jmp dword ptr [00656D68h]
?KeyDown@Board@@UAEXW4KeyCode@Sexy@@@Z endp

?MouseMove@Board@@UAEXHH@Z proc public
		jmp dword ptr [00656D78h]
?MouseMove@Board@@UAEXHH@Z endp

?MouseDown@Board@@UAEXHHH@Z proc public
		jmp dword ptr [00656D80h]
?MouseDown@Board@@UAEXHHH@Z endp

?MouseUp@Board@@UAEXHHH@Z proc public
		jmp dword ptr [00656D88h]
?MouseUp@Board@@UAEXHHH@Z endp

?MouseDrag@Board@@UAEXHH@Z proc public
		jmp dword ptr [00656D90h]
?MouseDrag@Board@@UAEXHH@Z endp

?Draw@Board@@UAEXPAVGraphics@Sexy@@@Z proc public
		jmp dword ptr [00656D10h]
?Draw@Board@@UAEXPAVGraphics@Sexy@@@Z endp

?Update@Board@@UAEXXZ proc public
		jmp dword ptr [00656D00h]
?Update@Board@@UAEXXZ endp

end
