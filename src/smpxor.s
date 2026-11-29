.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.if OPERATION == 0
.globl xor_sample_bytes_
.type xor_sample_bytes_, @function
xor_sample_bytes_:
    pushad
    mov ah, al
    push ax
    shl eax, 16
    pop ax
.Lalign:
    test edi, 3
    jz .Laligned
    xor byte ptr [edi], al
    inc edi
    dec ecx
    jecxz .Ldone
    jmp .Lalign
.Laligned:
    push ecx
    shr ecx, 3
    jecxz .Ltail
    mov ebx, 8
.Lblocks:
    xor dword ptr [edi], eax
    xor dword ptr [edi + 4], eax
    add edi, ebx
    loop .Lblocks
.Ltail:
    pop ecx
    and ecx, 7
    jecxz .Ldone
.Lbytes:
    xor byte ptr [edi], al
    inc edi
    loop .Lbytes
.Ldone:
    popad
    ret
.size xor_sample_bytes_, .-xor_sample_bytes_
.elseif OPERATION == 1
.globl flush_smartdrv_
.type flush_smartdrv_, @function
flush_smartdrv_:
    pushad
    mov ax, 0x4a10
    xor ebx, ebx
    int 0x2f
    cmp ax, 0xbabe
    jne .Lno_smartdrv
    mov ax, 0x4a10
    xor ebx, ebx
    mov bl, 2
    int 0x2f
.Lno_smartdrv:
    popad
    ret
.size flush_smartdrv_, .-flush_smartdrv_
.elseif OPERATION == 2
.globl decode_delta_sample_8_
.type decode_delta_sample_8_, @function
decode_delta_sample_8_:
    pushad
    mov al, byte ptr [edi]
    inc edi
    dec ecx
    jz .Ldelta_done
.Ldelta_loop:
    add al, byte ptr [edi]
    mov byte ptr [edi], al
    inc edi
    loop .Ldelta_loop
.Ldelta_done:
    popad
    ret
.size decode_delta_sample_8_, .-decode_delta_sample_8_
.endif
.section .note.GNU-stack,"",@progbits
