.intel_syntax noprefix
.text
.globl wait_display_blank_intervals_
.type wait_display_blank_intervals_, @function
wait_display_blank_intervals_:
    .byte 0x68              /* push 16 (imm32 encoding for __CHK) */
    .long 16
    call __CHK
    push ebx
    push ecx
    push edx
    mov ecx, eax
    xor ebx, ebx
    test eax, eax
    jle .Lreturn
.Linterval:
    inc ebx
    mov dx, 0x3da
.Lactive:
    in al, dx
    test al, 1
    jnz .Lactive
.Lblank:
    in al, dx
    test al, 1
    jz .Lblank
    cmp ebx, ecx
    jl .Linterval
.Lreturn:
    pop edx
    pop ecx
    pop ebx
    ret
.size wait_display_blank_intervals_, .-wait_display_blank_intervals_
.section .note.GNU-stack,"",@progbits
