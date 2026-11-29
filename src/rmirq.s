.intel_syntax noprefix
.code16

.equ UART_PORT, 0
.equ RECEIVE_SEGMENT, 2
.equ RECEIVE_OFFSET, 4
.equ TRANSMIT_SEGMENT, 6
.equ TRANSMIT_OFFSET, 8
.equ TRANSMIT_FIFO_SIZE, 10

.text
.globl serial_real_mode_interrupt_
.type serial_real_mode_interrupt_, @function
serial_real_mode_interrupt_:
    push ds
    push es
    pusha
    mov al, 0x20
    out 0x20, al

    # CS-relative fields belong to the parameter block preceding the copied handler.
.Linterrupt:
    mov dx, word ptr cs:[UART_PORT]
    add dx, 2
    in al, dx
    test al, 1
    jz .Ldispatch
    jmp .Ldone

.Ldispatch:
    mov bl, al
    and bl, 7
    cmp bl, 2
    jne .Lreceive
    mov cx, word ptr cs:[TRANSMIT_FIFO_SIZE]
.Ltransmit:
    mov es, word ptr cs:[TRANSMIT_SEGMENT]
    mov di, word ptr cs:[TRANSMIT_OFFSET]
    push bx
    mov bx, word ptr es:[di]
    add di, 2
    mov dx, word ptr es:[di]
    cmp bx, dx
    pop bx
    je .Lreceive
    add di, 2
    and dx, 0xfff
    add di, dx
    mov al, byte ptr es:[di]
    mov di, word ptr cs:[TRANSMIT_OFFSET]
    inc word ptr es:[di+2]
    mov dx, word ptr cs:[UART_PORT]
    out dx, al
    loop .Ltransmit

.Lreceive:
    cmp bl, 4
    jne .Lline_status
.Lreceive_byte:
    mov dx, word ptr cs:[UART_PORT]
    in al, dx
    mov es, word ptr cs:[RECEIVE_SEGMENT]
    mov di, word ptr cs:[RECEIVE_OFFSET]
    mov cx, word ptr es:[di]
    add di, 4
    and cx, 0xfff
    add di, cx
    mov byte ptr es:[di], al
    mov di, word ptr cs:[RECEIVE_OFFSET]
    inc word ptr es:[di]
    mov dx, word ptr cs:[UART_PORT]
    add dx, 5
    in al, dx
    test al, 1
    jne .Lreceive_byte

.Lline_status:
    cmp bl, 6
    jne .Lmodem_status
    mov dx, word ptr cs:[UART_PORT]
    add dx, 5
    in al, dx
.Lmodem_status:
    cmp bl, 0
    je .Lread_modem_status
    jmp .Linterrupt
.Lread_modem_status:
    mov dx, word ptr cs:[UART_PORT]
    add dx, 6
    in al, dx
    jmp .Linterrupt
.Ldone:
    popa
    pop es
    pop ds
    iret
.size serial_real_mode_interrupt_, .-serial_real_mode_interrupt_

.data
.globl _real_mode_acknowledgements
.type _real_mode_acknowledgements, @object
_real_mode_acknowledgements:
.rept 2
    push ax
    mov al, 0x20
    out 0x20, al
    pop ax
    iret
.endr
.size _real_mode_acknowledgements, .-_real_mode_acknowledgements

.section .note.GNU-stack,"",@progbits
