.686p
.model flat

.data
; WidgetContainer::WidgetContainer (00536F00) installs the table at 0066F934.
; The base destructor must not call the scalar deleting destructor at slot 0.
DestroyWidgetContainer dd 536F80h

.code

??1WidgetContainer@Sexy@@UAE@XZ proc public
		jmp dword ptr [DestroyWidgetContainer]
??1WidgetContainer@Sexy@@UAE@XZ endp

?GetRect@WidgetContainer@Sexy@@UAE?AV?$TRect@H@2@XZ proc public
		jmp dword ptr [0066F938h]
?GetRect@WidgetContainer@Sexy@@UAE?AV?$TRect@H@2@XZ endp

?Intersects@WidgetContainer@Sexy@@UAE_NPAV12@@Z proc public
		jmp dword ptr [0066F93Ch]
?Intersects@WidgetContainer@Sexy@@UAE_NPAV12@@Z endp

?AddWidget@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z proc public
		jmp dword ptr [0066F940h]
?AddWidget@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z endp

?RemoveWidget@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z proc public
		jmp dword ptr [0066F944h]
?RemoveWidget@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z endp

?HasWidget@WidgetContainer@Sexy@@UAE_NPAVWidget@2@@Z proc public
		jmp dword ptr [0066F948h]
?HasWidget@WidgetContainer@Sexy@@UAE_NPAVWidget@2@@Z endp

?DisableWidget@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z proc public
		jmp dword ptr [0066F94Ch]
?DisableWidget@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z endp

?RemoveAllWidgets@WidgetContainer@Sexy@@UAEX_N0@Z proc public
		jmp dword ptr [0066F950h]
?RemoveAllWidgets@WidgetContainer@Sexy@@UAEX_N0@Z endp

?SetFocus@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z proc public
		jmp dword ptr [0066F954h]
?SetFocus@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z endp

?IsBelow@WidgetContainer@Sexy@@UAE_NPAVWidget@2@0@Z proc public
		jmp dword ptr [0066F958h]
?IsBelow@WidgetContainer@Sexy@@UAE_NPAVWidget@2@0@Z endp

?MarkAllDirty@WidgetContainer@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066F95Ch]
?MarkAllDirty@WidgetContainer@Sexy@@UAEXXZ endp

?BringToFront@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z proc public
		jmp dword ptr [0066F960h]
?BringToFront@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z endp

?BringToBack@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z proc public
		jmp dword ptr [0066F964h]
?BringToBack@WidgetContainer@Sexy@@UAEXPAVWidget@2@@Z endp

?PutBehind@WidgetContainer@Sexy@@UAEXPAVWidget@2@0@Z proc public
		jmp dword ptr [0066F968h]
?PutBehind@WidgetContainer@Sexy@@UAEXPAVWidget@2@0@Z endp

?PutInfront@WidgetContainer@Sexy@@UAEXPAVWidget@2@0@Z proc public
		jmp dword ptr [0066F96Ch]
?PutInfront@WidgetContainer@Sexy@@UAEXPAVWidget@2@0@Z endp

?GetAbsPos@WidgetContainer@Sexy@@UAE?AV?$TPoint@H@2@XZ proc public
		jmp dword ptr [0066F970h]
?GetAbsPos@WidgetContainer@Sexy@@UAE?AV?$TPoint@H@2@XZ endp

?MarkDirty@WidgetContainer@Sexy@@UAEXPAV12@@Z proc public
		jmp dword ptr [0066F974h]
?MarkDirty@WidgetContainer@Sexy@@UAEXPAV12@@Z endp

?MarkDirty@WidgetContainer@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066F978h]
?MarkDirty@WidgetContainer@Sexy@@UAEXXZ endp

?MarkDirtyFull@WidgetContainer@Sexy@@UAEXPAV12@@Z proc public
		jmp dword ptr [0066F97Ch]
?MarkDirtyFull@WidgetContainer@Sexy@@UAEXPAV12@@Z endp

?MarkDirtyFull@WidgetContainer@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066F980h]
?MarkDirtyFull@WidgetContainer@Sexy@@UAEXXZ endp

?AddedToManager@WidgetContainer@Sexy@@UAEXPAVWidgetManager@2@@Z proc public
		jmp dword ptr [0066F984h]
?AddedToManager@WidgetContainer@Sexy@@UAEXPAVWidgetManager@2@@Z endp

?RemovedFromManager@WidgetContainer@Sexy@@UAEXPAVWidgetManager@2@@Z proc public
		jmp dword ptr [0066F988h]
?RemovedFromManager@WidgetContainer@Sexy@@UAEXPAVWidgetManager@2@@Z endp

?Update@WidgetContainer@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066F98Ch]
?Update@WidgetContainer@Sexy@@UAEXXZ endp

?UpdateAll@WidgetContainer@Sexy@@UAEXPAVModalFlags@2@@Z proc public
		jmp dword ptr [0066F990h]
?UpdateAll@WidgetContainer@Sexy@@UAEXPAVModalFlags@2@@Z endp

?UpdateF@WidgetContainer@Sexy@@UAEXM@Z proc public
		jmp dword ptr [0066F994h]
?UpdateF@WidgetContainer@Sexy@@UAEXM@Z endp

?UpdateFAll@WidgetContainer@Sexy@@UAEXPAVModalFlags@2@M@Z proc public
		jmp dword ptr [0066F998h]
?UpdateFAll@WidgetContainer@Sexy@@UAEXPAVModalFlags@2@M@Z endp

?Draw@WidgetContainer@Sexy@@UAEXPAVGraphics@2@@Z proc public
		jmp dword ptr [0066F99Ch]
?Draw@WidgetContainer@Sexy@@UAEXPAVGraphics@2@@Z endp

?DrawAll@WidgetContainer@Sexy@@UAEXPAVModalFlags@2@PAVGraphics@2@@Z proc public
		jmp dword ptr [0066F9A0h]
?DrawAll@WidgetContainer@Sexy@@UAEXPAVModalFlags@2@PAVGraphics@2@@Z endp

?SysColorChangedAll@WidgetContainer@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066F9A4h]
?SysColorChangedAll@WidgetContainer@Sexy@@UAEXXZ endp

?SysColorChanged@WidgetContainer@Sexy@@UAEXXZ proc public
		jmp dword ptr [0066F9A8h]
?SysColorChanged@WidgetContainer@Sexy@@UAEXXZ endp

end