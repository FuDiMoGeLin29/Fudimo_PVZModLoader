.686p
.model flat
option casemap:none

.const
; 00538610 reads this in ECX and jumps to ~WidgetContainer at the end.
DestroyWidgetManager dd 00538610h

.code

??1WidgetManager@Sexy@@UAE@XZ proc public
	jmp dword ptr [DestroyWidgetManager]
??1WidgetManager@Sexy@@UAE@XZ endp

end
