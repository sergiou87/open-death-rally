.intel_syntax noprefix
.text

# AL selects the IRQ table slot; vector values use CX:(E)DX.
.macro function name
    .globl \name
    .type \name, @function
\name:
.endm
.macro finish name
    .size \name, .-\name
.endm
.macro dpmi_vector service
    movzx eax, al
    mov bl, byte ptr [_irq_interrupts + eax]
    mov ax, \service
    int 0x31
.endm

.ifndef VECTOR
    .set VECTOR, 0
.endif

.if VECTOR == 0
    function get_pm_irq_vector_
    push eax
    push ebx
    dpmi_vector 0x204
    movzx ecx, cx
    pop ebx
    pop eax
    ret
    finish get_pm_irq_vector_
.elseif VECTOR == 1
    function set_pm_irq_vector_
    pushad
    dpmi_vector 0x205
    popad
    ret
    finish set_pm_irq_vector_
.elseif VECTOR == 2
    function get_rm_irq_vector_
    push eax
    push ebx
    dpmi_vector 0x200
    pop ebx
    pop eax
    ret
    finish get_rm_irq_vector_
.elseif VECTOR == 3
    function set_rm_irq_vector_
    pushad
    dpmi_vector 0x201
    popad
    ret
    finish set_rm_irq_vector_
.elseif VECTOR == 4
    function get_dos_irq_vector_
    push eax
    push ebx
    push ds
    push es
    movzx eax, al
    mov al, byte ptr [_irq_interrupts + eax]
    xor ebx, ebx
    mov ds, ebx
    mov es, ebx
    mov ah, 0x35
    int 0x21
    mov edx, ebx
    mov cx, es
    movzx ecx, cx
    pop es
    pop ds
    pop ebx
    pop eax
    ret
    finish get_dos_irq_vector_
.elseif VECTOR == 5
    function set_dos_irq_vector_
    pushad
    push ds
    push es
    movzx eax, al
    mov al, byte ptr [_irq_interrupts + eax]
    xor ebx, ebx
    mov es, ebx
    mov ds, ecx
    mov ah, 0x25
    int 0x21
    pop es
    pop ds
    popad
    ret
    finish set_dos_irq_vector_
.endif

.section .note.GNU-stack,"",@progbits
