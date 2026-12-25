.686p
.model flat
option casemap:none

.code

?CheckboxChecked@CheckboxListener@Sexy@@UAEXH_N@Z proc public
	ret 8
?CheckboxChecked@CheckboxListener@Sexy@@UAEXH_N@Z endp

?ButtonPress@ButtonListener@Sexy@@UAEXH@Z proc public
	ret 4
?ButtonPress@ButtonListener@Sexy@@UAEXH@Z endp

?ButtonPress@ButtonListener@Sexy@@UAEXHH@Z proc public
	; MSVC places ButtonPress(id, count) first, then ButtonPress(id).
	mov eax, dword ptr [ecx]
	push dword ptr [esp+4]
	call dword ptr [eax+4]
	ret 8
?ButtonPress@ButtonListener@Sexy@@UAEXHH@Z endp

?ButtonDepress@ButtonListener@Sexy@@UAEXH@Z proc public
	ret 4
?ButtonDepress@ButtonListener@Sexy@@UAEXH@Z endp

?ButtonDownTick@ButtonListener@Sexy@@UAEXH@Z proc public
	ret 4
?ButtonDownTick@ButtonListener@Sexy@@UAEXH@Z endp

?ButtonMouseEnter@ButtonListener@Sexy@@UAEXH@Z proc public
	ret 4
?ButtonMouseEnter@ButtonListener@Sexy@@UAEXH@Z endp

?ButtonMouseLeave@ButtonListener@Sexy@@UAEXH@Z proc public
	ret 4
?ButtonMouseLeave@ButtonListener@Sexy@@UAEXH@Z endp

?ButtonMouseMove@ButtonListener@Sexy@@UAEXHHH@Z proc public
	ret 12
?ButtonMouseMove@ButtonListener@Sexy@@UAEXHHH@Z endp

?DialogButtonPress@DialogListener@Sexy@@UAEXHH@Z proc public
	ret 8
?DialogButtonPress@DialogListener@Sexy@@UAEXHH@Z endp

?DialogButtonDepress@DialogListener@Sexy@@UAEXHH@Z proc public
	ret 8
?DialogButtonDepress@DialogListener@Sexy@@UAEXHH@Z endp

?FlashAnimEnded@FlashListener@Sexy@@UAEXH@Z proc public
	ret 4
?FlashAnimEnded@FlashListener@Sexy@@UAEXH@Z endp

?FlashCommand@FlashListener@Sexy@@UAEXHABVstd_string_PVZ@@0@Z proc public
	ret 12
?FlashCommand@FlashListener@Sexy@@UAEXHABVstd_string_PVZ@@0@Z endp

?ListClicked@ListListener@Sexy@@UAEXHHH@Z proc public
	ret 12
?ListClicked@ListListener@Sexy@@UAEXHHH@Z endp

?ListClosed@ListListener@Sexy@@UAEXH@Z proc public
	ret 4
?ListClosed@ListListener@Sexy@@UAEXH@Z endp

?ListHiliteChanged@ListListener@Sexy@@UAEXHHH@Z proc public
	ret 12
?ListHiliteChanged@ListListener@Sexy@@UAEXHHH@Z endp

?ScrollPosition@ScrollListener@Sexy@@UAEXHN@Z proc public
	ret 12
?ScrollPosition@ScrollListener@Sexy@@UAEXHN@Z endp

?SliderVal@SliderListener@Sexy@@UAEXHN@Z proc public
	ret 12
?SliderVal@SliderListener@Sexy@@UAEXHN@Z endp

??1RefCount@Sexy@@MAE@XZ proc public
	ret
??1RefCount@Sexy@@MAE@XZ endp

end
