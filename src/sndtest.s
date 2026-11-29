.intel_syntax noprefix
.text
.globl cycle_sound_debug_palette_
.type cycle_sound_debug_palette_, @function
cycle_sound_debug_palette_:
    pushad
    xor ecx, ecx
    inc cl
    shl ecx, 20
.Lcolor:
    mov dh, 2
    mov dl, 0xc8
    inc dh
    xor al, al
    out dx, al
    inc dl
    xchg cl, al
    out dx, al
    xchg cl, al
    out dx, al
    out dx, al
    loop .Lcolor
    popad
    ret
.size cycle_sound_debug_palette_, .-cycle_sound_debug_palette_
.section .note.GNU-stack,"",@progbits
