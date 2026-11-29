.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.if OPERATION == 0
    .globl write_opl_register_
    .type write_opl_register_, @function
write_opl_register_:
    push eax
    push ecx
    out dx, al
    mov ecx, 10
.Laddress_wait:
    in al, dx
    loop .Laddress_wait
    inc dl
    mov al, ah
    out dx, al
    mov ecx, 40
    dec dl
.Ldata_wait:
    in al, dx
    loop .Ldata_wait
    pop ecx
    pop eax
    ret
    .size write_opl_register_, .-write_opl_register_
.elseif OPERATION == 1
    .globl activate_sound_service_
    .type activate_sound_service_, @function
activate_sound_service_:
    pushad
    mov ax, word ptr [_opl_wait_patch_site]
    mov word ptr [_saved_opl_wait_patch], ax
    mov word ptr [_opl_wait_patch_site], 0x9090
    mov al, byte ptr [_opl_timer_patch_site]
    mov byte ptr [_saved_opl_timer_patch], al
    mov byte ptr [_opl_timer_patch_site], 0x90
    popad
    ret
    .size activate_sound_service_, .-activate_sound_service_
.elseif OPERATION == 2
    .globl deactivate_sound_service_
    .type deactivate_sound_service_, @function
deactivate_sound_service_:
    pushad
    mov ax, word ptr [_saved_opl_wait_patch]
    mov word ptr [_opl_wait_patch_site], ax
    mov al, byte ptr [_saved_opl_timer_patch]
    mov byte ptr [_opl_timer_patch_site], al
    popad
    ret
    .size deactivate_sound_service_, .-deactivate_sound_service_
.elseif OPERATION == 3
    .macro initialize_registers first, last
    mov ax, \first
.Linitialize\@:
    call write_opl_register_
    inc al
    cmp al, \last
    jbe .Linitialize\@
    .endm

    .globl reset_adlib_
    .type reset_adlib_, @function
reset_adlib_:
    pushad
    mov edx, 0x388
    initialize_registers 0x01b0, 0xb8
    initialize_registers 0x01c0, 0xc8
    initialize_registers 0xff80, 0x95
    initialize_registers 0xf060, 0x75
    initialize_registers 0x3f40, 0x55
    initialize_registers 0x2120, 0x35
    mov ax, 1
    call write_opl_register_
    mov ax, 0x00bd
    call write_opl_register_
    mov ax, 0x8fa0
    call write_opl_register_
    mov ax, 0x2eb0
    call write_opl_register_
    pushfd
    cli
.Ltimer_start:
    xor al, al
    out 0x43, al
    in al, 0x40
    mov bl, al
    in al, 0x40
    mov bh, al
    cmp bx, 0x1000
    jb .Ltimer_start
.Ltimer_delay:
    xor al, al
    out 0x43, al
    in al, 0x40
    mov cl, al
    in al, 0x40
    mov ch, al
    neg cx
    add cx, bx
    cmp cx, 0x0a00
    jbe .Ltimer_delay
    mov edx, 0x388
    mov ax, 0x3cb0
    call write_opl_register_
    mov ax, 0x00a0
    call write_opl_register_
    mov ax, 0x0040
    call write_opl_register_
    popfd
    popad
    ret
    .size reset_adlib_, .-reset_adlib_
.endif

.section .note.GNU-stack,"",@progbits
