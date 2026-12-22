; Doom Sports PC loader for QEMU, legacy BIOS, std VGA, primary IDE hard disk.
; Read-only disk binding. LBA 0..15 contain this program. LBA 16 starts ELF payload minus headers.
bits 16
org 0x7c00
start:
    jmp 0:canonical
canonical:
    cli
    xor ax,ax
    mov ss,ax
    mov sp,0x7c00
    mov ds,ax
    mov es,ax
    cld
    sti
    mov si,dap
    mov ah,0x42
    int 0x13
    jc disk_fail
    jmp setup
disk_fail:
    mov al,'D'
    out 0xe9,al
    cli
    hlt
    jmp disk_fail
align 4
dap: db 16,0
    dw 15,0x7e00,0
    dq 1
times 510-($-$$) db 0
dw 0xaa55
setup:
    mov al,'V'
    out 0xe9,al
    xor ax,ax
    mov ds,ax
    mov es,ax
    mov di,0x5000
    mov dword [di],'VBE2'
    mov ax,0x4f00
    int 0x10
    cmp ax,0x004f
    jne video_fail
    mov si,[0x500e]
    mov ax,[0x5010]
    mov fs,ax
.search:
    mov cx,[fs:si]
    cmp cx,0xffff
    je video_fail
    add si,2
    push fs
    push si
    push cx
    mov di,0x5200
    mov ax,0x4f01
    int 0x10
    pop cx
    pop si
    pop fs
    cmp ax,0x004f
    jne .search
    mov ax,[0x5200]
    and ax,0x91
    cmp ax,0x91
    jne .search
    cmp word [0x5210],4096
    jne .search
    cmp word [0x5212],1024
    jne .search
    cmp word [0x5214],768
    jne .search
    cmp byte [0x5219],32
    jne .search
    cmp dword [0x521f],0x08081008  ; R8@16, G8@8
    jne .search
    cmp word [0x5223],8           ; B8@0
    jne .search
    mov eax,[0x5228]
    test eax,eax
    jz .search
    mov [0x5300],eax
    mov bx,cx
    or bx,0x4000
    mov ax,0x4f02
    int 0x10
    cmp ax,0x004f
    jne video_fail
start_cpu:
    cli
    xor ax,ax
    mov ds,ax
    in al,0x92
    and al,0xfe
    or al,2
    out 0x92,al
    lgdt [gdtr]
    mov eax,cr0
    or eax,1
    mov cr0,eax
    jmp 8:protected
video_fail:
    xor ax,ax
    mov ds,ax
    mov dword [0x5300],0
    jmp start_cpu
align 8
gdt: dq 0,0x00cf9a000000ffff,0x00cf92000000ffff,0x00af9a000000ffff
gdtr: dw 31
    dd gdt
bits 32
protected:
    mov ax,16
    mov ds,ax
    mov es,ax
    mov ss,ax
    mov fs,ax
    mov gs,ax
    cld
    mov esp,0x70000
    cmp dword [0x5300],0
    je short skip_splash
    call splash
skip_splash:
    mov al,'D'
    out 0xe9,al
    mov dx,0x3f6
    mov al,2
    out dx,al
    mov edi,0x200000
    mov ebx,16
    mov ebp,KERNEL_SECTORS
.chunk:
    mov esi,128
    cmp ebp,esi
    cmovb esi,ebp
    mov dx,0x1f6
    mov al,0xe0
    out dx,al
    call delay
    mov dx,0x1f2
    mov eax,esi
    out dx,al
    inc dx
    mov eax,ebx
    out dx,al
    inc dx
    shr eax,8
    out dx,al
    inc dx
    shr eax,8
    out dx,al
    mov dx,0x1f7
    mov al,0x20
    out dx,al
.sector:
    call delay
    mov dx,0x1f7
    mov ecx,0x2000000
.wait:
    in al,dx
    test al,0x80
    jnz .more
    test al,0x21
    jnz .ata_fail
    test al,8
    jnz .read
.more:
    loop .wait
.ata_fail:
    mov al,'!'
    out 0xe9,al
    cli
    hlt
    jmp .ata_fail
.read:
    mov dx,0x1f0
    mov ecx,128
    rep insd                    ; QEMU IDE supports 32-bit PIO

    inc ebx
    dec ebp
    dec esi
    jnz .sector
    cmp dword [0x5300],0
    je short .skip_progress
    call progress
.skip_progress:
    test ebp,ebp
    jnz .chunk

    ; Supervisor identity map 0..4GiB, including the PCI framebuffer BAR.
    mov edi,0x10000
    xor eax,eax
    mov ecx,6*1024
    rep stosd
    mov dword [0x10000],0x11003
    mov edi,0x11000
    mov eax,0x12003
    mov ecx,4
.pdpt:
    stosd
    add edi,4
    add eax,4096
    loop .pdpt
    mov edi,0x12000
    mov eax,0x83
    mov ecx,2048
.pde:
    stosd
    add edi,4
    add eax,0x200000
    loop .pde
    mov eax,0x620               ; PAE, OSFXSR, OSXMMEXCPT
    mov cr4,eax
    mov eax,0x10000
    mov cr3,eax
    mov ecx,0xc0000080
    rdmsr
    or eax,0x100
    wrmsr
    mov eax,cr0
    and eax,0xfffffff3          ; clear EM, TS
    or eax,0x80010022
    mov cr0,eax
    jmp 24:long_mode
; Display a tiny stellar mark while the disk is read.
splash:
    mov edi,[0x5300]
    mov ecx,1024*768
    mov eax,0x000e1322
    rep stosd
    mov edx,[0x5300]
    add edx,318*4096+512*4
    mov esi,star
    mov eax,0x00fff0d9
.loop:
    movzx ecx,byte [esi]
    inc esi
    test ecx,ecx
    jz .bar
    mov edi,edx
    shl ecx,1
    sub edi,ecx
    sub edi,ecx
    rep stosd
    add edx,4096
    jmp .loop
.bar:
    mov edx,256
    mov eax,0x00242e41
    jmp strip
star:
    db 1,1,1,1,1,2,2,2,2,2,3,3,3,3,4,4,4,5,5,6,6,7,8,9,10,12,14,17,21,26,32,36
    db 36,32,26,21,17,14,12,10,9,8,7,6,6,5,5,4,4,4,3,3,3,3,2,2,2,2,2,1,1,1,1,1,0
progress:
    pushad
    mov eax,KERNEL_SECTORS
    sub eax,ebp
    shl eax,8
    xor edx,edx
    mov ecx,KERNEL_SECTORS
    div ecx
    mov edx,eax
    mov eax,0x00ff8959
    call strip
    popad
    ret
strip:
    mov ebx,[0x5300]
    add ebx,432*4096+384*4
    mov esi,5
.row:
    mov edi,ebx
    mov ecx,edx
    rep stosd
    add ebx,4096
    dec esi
    jnz .row
    ret
delay:
    mov dx,0x3f6
    times 4 in al,dx
    ret
bits 64
long_mode:
    mov eax,0x200000
    jmp rax
times 8192-($-$$) db 0
