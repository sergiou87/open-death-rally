.intel_syntax noprefix
.text

.macro update_mask name
    .globl \name
    .type \name, @function
\name:
    pushad
    pushfd
    cli
    mov cl, al
    in al, 0xa1
    mov ah, al
    in al, 0x21
    mov bx, 1
    shl bx, cl
.ifdef RESTORE
    mov dx, bx
    not dx
    and ax, dx
    and bx, word ptr [_saved_pic_mask]
    or ax, bx
.else
.ifdef MASK
    or ax, bx
.else
    not bx
    and ax, bx
.endif
.endif
    out 0x21, al
    mov al, ah
    out 0xa1, al
    popfd
    popad
    ret
    .size \name, .-\name
.endm

.ifdef RESTORE
    update_mask restore_irq_mask_
.else
.ifdef MASK
    update_mask mask_irq_
.else
    update_mask unmask_irq_
.endif
.endif

.section .note.GNU-stack,"",@progbits
