.intel_syntax noprefix
.text

.ifndef OPERATION
    .set OPERATION, 0
.endif

.if OPERATION == 0
    .globl program_dma_transfer_
    .type program_dma_transfer_, @function
program_dma_transfer_:
    pushad
    cmp al, 3
    jbe .Lbyte_channel
    shr ecx, 1
    mov ebx, esi
    shr ebx, 1
    mov si, bx
.Lbyte_channel:
    dec ecx
    push edx
    movzx ebx, al
    mov edx, dword ptr [_dma_mask_ports + ebx * 4]
    mov al, bl
    and al, 3
    or al, 4
    out dx, al
    mov edx, dword ptr [_dma_clear_flipflop_ports + ebx * 4]
    xor al, al
    out dx, al
    pop edx
    mov al, bl
    and al, 3
    or al, dl
    mov edx, dword ptr [_dma_mode_ports + ebx * 4]
    out dx, al
    mov edx, dword ptr [_dma_page_ports + ebx * 4]
    shld eax, esi, 16
    out dx, al
    shr eax, 16
    mov edx, dword ptr [_dma_address_ports + ebx * 4]
    xchg eax, esi
    out dx, al
    mov al, ah
    out dx, al
    mov eax, esi
    mov edx, dword ptr [_dma_count_ports + ebx * 4]
    mov al, cl
    out dx, al
    mov al, ch
    out dx, al
    mov edx, dword ptr [_dma_mask_ports + ebx * 4]
    mov al, bl
    and al, 3
    out dx, al
    popad
    ret
    .size program_dma_transfer_, .-program_dma_transfer_
.elseif OPERATION == 1
    .globl read_dma_remaining_
    .type read_dma_remaining_, @function
read_dma_remaining_:
    push ebx
    push edx
    movzx ebx, al
    mov edx, dword ptr [_dma_clear_flipflop_ports + ebx * 4]
    xor al, al
    out dx, al
    mov edx, dword ptr [_dma_count_ports + ebx * 4]
    in al, dx
    mov ah, al
    in al, dx
    xchg ah, al
    mov bx, ax
    in al, dx
    mov ah, al
    in al, dx
    xchg ah, al
    sub bx, ax
    cmp bx, 0x7f
    jbe .Lstable
    in al, dx
    mov ah, al
    in al, dx
    xchg ah, al
.Lstable:
    movzx eax, ax
    inc eax
    pop edx
    pop ebx
    ret
    .size read_dma_remaining_, .-read_dma_remaining_
.endif

.section .note.GNU-stack,"",@progbits
