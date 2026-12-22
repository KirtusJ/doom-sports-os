bits 64
section .startup progbits alloc exec nowrite
global pc_entry
extern kmain,__bss_lo,__bss_hi
pc_entry:
    mov ax,16
    mov ds,ax
    mov es,ax
    mov ss,ax
    mov esp,0x10000000
    cld
    fninit
    ldmxcsr [rel normal]
    mov edi,__bss_lo
    mov ecx,__bss_hi
    sub ecx,edi
    shr ecx,3
    xor eax,eax
    rep stosq
    mov al,'K'
    out 0xe9,al
    call kmain
.stop:
    cli
    hlt
    jmp .stop
align 4
normal: dd 0x1f80

section .text
global pc_irq0,pc_faults
extern pc_irq_body
pc_irq0:
    ; No SIMD may be touched in IRQ context. pc_irq_body is built with -mgeneral-regs-only.
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    mov rbx,rsp
    and rsp,-16
    cld
    call pc_irq_body
    mov al,0x20
    out 0x20,al
    mov rsp,rbx
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    iretq

align 16
pc_faults:
%assign i 0
%rep 256
    ; one 16-byte stub per vector. Normalize the hardware error-code slot.
    %if i != 8 && i != 10 && i != 11 && i != 12 && i != 13 && i != 14 && i != 17 && i != 21 && i != 29 && i != 30
        push byte 0
    %endif
    push dword strict i
    jmp near fault
    align 16,db 0x90
%assign i i+1
%endrep
fault:
    cli
    mov al,'!'
    out 0xe9,al
    mov rdx,[rsp]
    call hex
    mov rdx,[rsp+8]
    call hex
    mov rdx,[rsp+16]
    call hex
    mov rdx,cr2
    call hex
    mov al,10
    out 0xe9,al
.stop:
    hlt
    jmp .stop
hex:
    mov al,' '
    out 0xe9,al
    mov ecx,16
.n:
    rol rdx,4
    mov al,dl
    and al,15
    add al,'0'
    cmp al,'9'
    jbe .emit
    add al,7
.emit:
    out 0xe9,al
    loop .n
    ret
section .note.GNU-stack noalloc noexec nowrite progbits
