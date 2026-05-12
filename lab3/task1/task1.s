%define SYS_EXIT   1
%define SYS_READ   3
%define SYS_WRITE  4
%define SYS_OPEN   5
%define SYS_CLOSE  6

%define O_RDONLY   0
%define O_WRONLY   1
%define O_CREAT    64
%define O_TRUNC    512

%define STDIN_FD   0
%define STDOUT_FD  1
%define STDERR_FD  2

section .data
    nl        db 10
    nl_len    equ $ - nl
    err_open  db "Error: cannot open file", 10
    err_len   equ $ - err_open

section .bss
    buf    resb 256
    nread  resd 1
    InFD   resd 1
    OutFD  resd 1

section .text
global main
extern strlen

main:
    mov ebp, [esp + 4]
    mov esi, [esp + 8]
    mov dword [InFD],  STDIN_FD
    mov dword [OutFD], STDOUT_FD
    xor edi, edi

.arg_loop:
    cmp edi, ebp
    jge .after_args
    mov edx, [esi + edi*4]
    push edx
    call strlen
    pop ecx
    test eax, eax
    jle .print_nl
    mov edx, eax
    mov ebx, STDERR_FD
    mov eax, SYS_WRITE
    int 0x80
.print_nl:
    mov eax, SYS_WRITE
    mov ebx, STDERR_FD
    mov ecx, nl
    mov edx, nl_len
    int 0x80
    inc edi
    jmp .arg_loop

.after_args:
    mov edi, 1
.parse_loop:
    cmp edi, ebp
    jge .after_parse
    mov edx, [esi + edi*4]
    cmp byte [edx], '-'
    jne .next_arg
    cmp byte [edx+1], 'i'
    je  .open_in
    cmp byte [edx+1], 'o'
    je  .open_out
    jmp .next_arg

.open_in:
    mov eax, SYS_OPEN
    lea ebx, [edx+2]
    mov ecx, O_RDONLY
    xor edx, edx
    int 0x80
    test eax, eax
    js  .exit1
    mov [InFD], eax
    jmp .next_arg

.open_out:
    mov eax, SYS_OPEN
    lea ebx, [edx+2]
    mov ecx, O_WRONLY | O_CREAT | O_TRUNC
    mov edx, 0644
    int 0x80
    test eax, eax
    js  .exit1
    mov [OutFD], eax
    jmp .next_arg

.next_arg:
    inc edi
    jmp .parse_loop

.after_parse:
.read_loop:
    mov eax, SYS_READ
    mov ebx, [InFD]
    mov ecx, buf
    mov edx, 256
    int 0x80
    test eax, eax
    jz .cleanup
    js .exit1
    mov [nread], eax
    mov ecx, buf
    mov edi, [nread]
.conv_loop:
    test edi, edi
    jz .after_conv
    mov al, [ecx]
    cmp al, 'A'
    jb  .no_change
    cmp al, 'Z'
    ja  .no_change
    sub al, 'A'
    add al, 3
    cmp al, 26
    jb  .okwrap
    sub al, 26
.okwrap:
    add al, 'A'
    mov [ecx], al
.no_change:
    inc ecx
    dec edi
    jmp .conv_loop

.after_conv:
    mov eax, SYS_WRITE
    mov ebx, [OutFD]
    mov ecx, buf
    mov edx, [nread]
    int 0x80
    jmp .read_loop

.cleanup:
    mov eax, [InFD]
    cmp eax, STDIN_FD
    je  .skipc1
    mov ebx, eax
    mov eax, SYS_CLOSE
    int 0x80
.skipc1:
    mov eax, [OutFD]
    cmp eax, STDOUT_FD
    je  .exit0
    mov ebx, eax
    mov eax, SYS_CLOSE
    int 0x80

.exit0:
    mov eax, SYS_EXIT
    xor ebx, ebx
    int 0x80

.exit1:
    mov eax, SYS_WRITE
    mov ebx, STDERR_FD
    mov ecx, err_open
    mov edx, err_len
    int 0x80
    mov eax, SYS_EXIT
    mov ebx, 1
    int 0x80
