.686p
.model flat

.data
DestroyChallengeScreen dd 42E2A0h

.code

??1ChallengeScreen@@UAE@XZ proc public
		jmp dword ptr [DestroyChallengeScreen]
??1ChallengeScreen@@UAE@XZ endp

?AddedToManager@ChallengeScreen@@UAEXPAVWidgetManager@Sexy@@@Z proc public
		jmp dword ptr [00657A68h]
?AddedToManager@ChallengeScreen@@UAEXPAVWidgetManager@Sexy@@@Z endp

?RemovedFromManager@ChallengeScreen@@UAEXPAVWidgetManager@Sexy@@@Z proc public
		jmp dword ptr [00657A6Ch]
?RemovedFromManager@ChallengeScreen@@UAEXPAVWidgetManager@Sexy@@@Z endp

?Update@ChallengeScreen@@UAEXXZ proc public
		jmp dword ptr [00657A70h]
?Update@ChallengeScreen@@UAEXXZ endp

?Draw@ChallengeScreen@@UAEXPAVGraphics@Sexy@@@Z proc public
		jmp dword ptr [00657A80h]
?Draw@ChallengeScreen@@UAEXPAVGraphics@Sexy@@@Z endp

?KeyChar@ChallengeScreen@@UAEXD@Z proc public
		jmp dword ptr [00657AD4h]
?KeyChar@ChallengeScreen@@UAEXD@Z endp

?ButtonPress@ChallengeScreen@@UAEXH@Z proc public
		jmp dword ptr [00657B34h]
?ButtonPress@ChallengeScreen@@UAEXH@Z endp

?ButtonDepress@ChallengeScreen@@UAEXH@Z proc public
		jmp dword ptr [00657B38h]
?ButtonDepress@ChallengeScreen@@UAEXH@Z endp

end
