.code
option prologue:none
option epilogue:none
;extern "C" NTSTATUS NtdllStub(ULONG SyscallID, ULONG ParamCount, ...);
NtdllStub proc public
;rcx	- номер системного виклику
;rdx	- кількість параметрів Native API
;r8		- 1-й параметр Native API
;r9		- 2-й параметр Native API
;[rsp+8*(1+4+0)] - 3-й параметр (RIP(1) + Shadow(4))
;[rsp+8*(1+4+1)] - 4-й параметр
;[rsp+8*(1+4+2)] - 5-й параметр
; ...........................
	mov rax,rcx		;номер системного виклику
	or rdx,rdx		;Чи є параметри?
	jz systemcall	;Параметрів немає – робимо системний виклик
	cmp rdx,2		;Чи є параметри в стеку? 
	ja @F			;Якщо кількість параметрів більше 2-х, то 3-й і далі в стеку
    mov r10,r8		;r8 - 1-й параметр (~ mov r10,rcx)
    mov rdx,r9		;r9 - 2-й параметр (можливо і зайвий)
    jmp systemcall	;Робимо системний виклик
@@:
	;Перекладаємо регістрові параметри у правильному порядку
    mov r10,r8		;~ mov r10,rcx (r8 - 1-й параметр Native API) і rcx надалі вільний
    mov rcx,rdx		;в rcx - кількість параметрів Native API
    mov rdx,r9		;r9 - 2-й параметр Native API
	mov r8,[rsp+40]	;забираємо зі стеку 3-й параметр Native API
	sub rcx,3		;оброблено три параметри - чи є ще параметри?
	jz systemcall	;робимо системний виклик
    mov r9,[rsp+48]	;забираємо зі стеку 4-й параметр Native API
	dec rcx			;чи є ще параметри в стеку?
	jz systemcall	;тільки регістрові параметри - робимо системний виклик
	;Зберігаємо використовувані далі регістри в shadow area
	mov [rsp+8],rsi
	mov [rsp+16],rdi
	mov [rsp+24],rbx
	;Перекладаємо стекові параметри у правильному порядку (зрушуємо на 2)
	;[rsp+40] := [rsp+40+16], [rsp+48] := [rsp+48+16], [rsp+56] := [rsp+56+16],...
	mov rsi,7
	mov rdi,5
@@:	mov rbx,[rsp+rsi*8]
	mov [rsp+rdi*8],rbx
	inc rsi
	inc rdi
	loop @B
	;Поновлюємо регістри з shadow area
	mov rsi,[rsp+8]
	mov rdi,[rsp+16]
	mov rbx,[rsp+24]
systemcall:
    syscall	;RCX := RIP; R11 := RFLAGS;
    ret
NtdllStub endp
option prologue:prologuedef
option epilogue:epiloguedef

end
