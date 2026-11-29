.intel_syntax noprefix
.text

.macro retrace
    push eax
    push edx
    mov dx, 0x3da
.Lretrace_end\@:
    in al, dx
    and al, 8
    jnz .Lretrace_end\@
.Lretrace_start\@:
    in al, dx
    and al, 8
    jz .Lretrace_start\@
    pop edx
    pop eax
.endm

.globl program_pit_
.type program_pit_, @function
program_pit_:
    pushad
    mov byte ptr [_pit_sync_pending], 0
    cmp eax, -1
    jz .Lprevious
    mov dword ptr [_timer_rate], eax
    mov dword ptr [_timer_vsync], ebx
    jmp .Lconfigure
.Lprevious:
    mov eax, dword ptr [_timer_rate]
    mov ebx, dword ptr [_timer_vsync]
.Lconfigure:
    cmp byte ptr [_driver_windows_mode], 0
    jnz .Lfixed
    test ebx, ebx
    jnz .Lsynchronized
.Lfixed:
    mov ebx, eax
    xor edx, edx
    mov eax, 0x123333
    div ebx
    mov word ptr [_pit_period], ax
    mov ecx, eax
    mov al, 0x36
    out 0x43, al
    mov al, cl
    out 0x40, al
    mov al, ch
    out 0x40, al
    jmp .Lreturn
.Lsynchronized:
    pushfd
    cli
    retrace
    mov al, 0x30
    out 0x43, al
    xor al, al
    out 0x40, al
    out 0x40, al
    retrace
    xor al, al
    out 0x43, al
    in al, 0x40
    mov bl, al
    in al, 0x40
    mov bh, al
    retrace
    xor al, al
    out 0x43, al
    in al, 0x40
    mov cl, al
    in al, 0x40
    mov ch, al
    neg cx
    add cx, bx
    mov word ptr [_pit_period], cx
    popfd
    retrace
    mov cx, word ptr [_pit_period]
    sub cx, word ptr [_tick_timer_step]
    mov al, 0x30
    out 0x43, al
    mov al, cl
    out 0x40, al
    mov al, ch
    out 0x40, al
.Lreturn:
    popad
    ret
.size program_pit_, .-program_pit_
.section .note.GNU-stack,"",@progbits
