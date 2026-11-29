.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.macro address_writer name, high, low
    .globl \name
    .type \name, @function
\name:
    pushad
    push eax
    mov dx, word ptr [_gus_register_port]
    mov al, \high
    out dx, al
    inc dl
    pop eax
    push eax
    shr eax, 7
    out dx, ax
    dec dl
    mov al, \low
    out dx, al
    inc dl
    pop eax
    shl eax, 9
    out dx, ax
    popad
    ret
    .size \name, .-\name
.endm

.macro value_writer name, register, word_value
    .globl \name
    .type \name, @function
\name:
    pushad
    push eax
    mov dx, word ptr [_gus_register_port]
    mov al, \register
    out dx, al
    .if \word_value
        inc dl
    .else
        add dl, 2
    .endif
    pop eax
    .if \word_value
        out dx, ax
    .else
        out dx, al
    .endif
    popad
    ret
    .size \name, .-\name
.endm

.if OPERATION == 0
    address_writer gus_set_current_address_, 0x0a, 0x0b
.elseif OPERATION == 1
    address_writer gus_set_start_address_, 2, 3
.elseif OPERATION == 2
    address_writer gus_set_end_address_, 4, 5
.elseif OPERATION == 3
    value_writer gus_set_pan_, 0x0c, 0
.elseif OPERATION == 4
    value_writer gus_set_frequency_, 1, 1
.elseif OPERATION == 5
    .globl gus_ramp_volume_
    .type gus_ramp_volume_, @function
gus_ramp_volume_:
    push eax
    push ebx
    push edx
    push eax
    mov dx, word ptr [_gus_register_port]
    mov al, 0x0d
    out dx, al
    add dl, 2
    mov al, 3
    out dx, al
    sub dl, 2
    mov al, 0x89
    out dx, al
    inc dl
    in ax, dx
    pop ebx
    mov dx, bx
    sub dx, ax
    jns .Lmagnitude
    neg dx
.Lmagnitude:
    cmp dh, 0x20
    ja .Lramp
    mov dx, word ptr [_gus_register_port]
    mov al, 9
    out dx, al
    inc dl
    mov eax, ebx
    out dx, ax
    jmp .Lvolume_done
.Lramp:
    xor bl, bl
    cmp ah, bh
    jb .Lendpoints
    xchg ah, bh
    or bl, 0x40
.Lendpoints:
    mov dx, word ptr [_gus_register_port]
    mov al, 7
    out dx, al
    add dl, 2
    mov al, ah
    out dx, al
    sub dl, 2
    mov al, 8
    out dx, al
    add dl, 2
    mov al, bh
    out dx, al
    sub dl, 2
    mov al, 0x0d
    out dx, al
    add dl, 2
    mov al, bl
    out dx, al
.Lvolume_done:
    pop edx
    pop ebx
    pop eax
    ret
    .size gus_ramp_volume_, .-gus_ramp_volume_
.endif

.section .note.GNU-stack,"",@progbits
