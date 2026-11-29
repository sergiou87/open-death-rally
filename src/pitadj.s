.intel_syntax noprefix
.text
.globl adjust_pit_period_
.type adjust_pit_period_, @function
adjust_pit_period_:
    pushad
    movzx eax, word ptr [_pit_period]
    mov word ptr [_saved_pit_period], ax
    imul eax, eax, 0xaaaa
    shr eax, 16
    mov word ptr [_pit_period], ax
    mov byte ptr [_pit_sync_pending], 1
    popad
    ret
.size adjust_pit_period_, .-adjust_pit_period_
.section .note.GNU-stack,"",@progbits
