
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
    global _start
    global main
    global system_call
    extern strlen

    _start:
        pop    dword ecx    ; ecx = argc
        mov    esi,esp      ; esi = argv
        ;; lea eax, [esi+4*ecx+4] ; eax = envp = (4*ecx)+esi+4
        mov     eax,ecx     ; put the number of arguments into eax
        shl     eax,2       ; compute the size of argv in bytes
        add     eax,esi     ; add the size to the address of argv 
        add     eax,4       ; skip NULL at the end of argv
        push    dword eax   ; char *envp[]
        push    dword esi   ; char* argv[]
        push    dword ecx   ; int argc

        call    main        ; int main( int argc, char *argv[], char *envp[] )

        mov     ebx,eax
        mov     eax,1
        int     0x80
        nop
            
    system_call:
        push    ebp             ; Save caller state
        mov     ebp, esp
        sub     esp, 4          ; Leave space for local var on stack
        pushad                  ; Save some more caller state

        mov     eax, [ebp+8]    ; Copy function args to registers: leftmost...        
        mov     ebx, [ebp+12]   ; Next argument...
        mov     ecx, [ebp+16]   ; Next argument...
        mov     edx, [ebp+20]   ; Next argument...
        int     0x80            ; Transfer control to operating system
        mov     [ebp-4], eax    ; Save returned value...
        popad                   ; Restore caller state (registers)
        mov     eax, [ebp-4]    ; place returned value where caller can see it
        add     esp, 4          ; Restore caller state
        pop     ebp             ; Restore caller state
        ret                     ; Back to caller


    main:
        mov ebp, [esp + 4]              ; ebp = argc
        mov esi, [esp + 8]              ; esi = argv (char**)
        mov dword [InFD],  STDIN_FD     ; default input  = stdin
        mov dword [OutFD], STDOUT_FD    ; default output = stdout
        xor edi, edi                    ; edi = i = 0

    .arg_loop:
        cmp edi, ebp                    ; i < argc ?
        jge .after_args
        mov edx, [esi + edi*4]          ; edx = argv[i] (char*)
        push edx                        ; strlen(argv[i]) -> eax
        call strlen
        pop ecx
        test eax, eax
        jle .print_nl                   ; if len <= 0 print newline
        mov edx, eax                    ; edx = len
        mov ebx, STDERR_FD              ; fd = stderr
        mov eax, SYS_WRITE              ; syscall write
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
        mov edx, [esi + edi*4]        ; edx = argv[i]
        cmp byte [edx], '-'           ; starts with '-' ?
        jne .next_arg
        cmp byte [edx+1], 'i'
        je  .open_in
        cmp byte [edx+1], 'o'
        je  .open_out
        jmp .next_arg

    .open_in:
        mov eax, SYS_OPEN
        lea ebx, [edx+2]             ; ebx = pointer to filename (skip "-i")
        mov ecx, O_RDONLY
        xor edx, edx                 ; mode unused for read-only
        int 0x80
        
        test eax, eax
        js  .exit1                   ; if eax < 0 -> error
        mov [InFD], eax              ; save new input fd
        jmp .next_arg

    .open_out:
        mov eax, SYS_OPEN
        lea ebx, [edx+2]             ; filename
        mov ecx, O_WRONLY | O_CREAT | O_TRUNC
        mov edx, 644o                ; permissions
        int 0x80
        
        test eax, eax
        js  .exit1
        mov [OutFD], eax             ; save new output fd
        jmp .next_arg

    .next_arg:
        inc edi
        jmp .parse_loop

    .after_parse:
                                     ; eax = read(InFD, buf, 256)
    .read_loop:
        mov eax, SYS_READ
        mov ebx, [InFD]
        mov ecx, buf
        mov edx, 256
        int 0x80
        test eax, eax
        jz .cleanup                 ; eax==0 -> EOF
        js .exit1                   ; eax<0  -> error
        mov [nread], eax            ; nread = bytes read
        mov ecx, buf                ; ecx = pointer into buffer
        mov edi, [nread]            ; edi = remaining bytes count
    .conv_loop:
        test edi, edi
        jz .after_conv              ; if count==0 done encoding
       
        mov al, [ecx]               ; al = current byte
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
                                    ; write(OutFD, buf, nread)
        mov eax, SYS_WRITE
        mov ebx, [OutFD]
        mov ecx, buf
        mov edx, [nread]
        int 0x80
        jmp .read_loop

    .cleanup:
        mov eax, [InFD]
        cmp eax, STDIN_FD
        je  .skipc1              ; if stdin, skip close
        mov ebx, eax
        mov eax, SYS_CLOSE
        int 0x80
    .skipc1:
        mov eax, [OutFD]
        cmp eax, STDOUT_FD
        je  .exit0             ; if stdout, finish
        mov ebx, eax
        mov eax, SYS_CLOSE
        int 0x80

    .exit0:
        mov eax, SYS_EXIT
        xor ebx, ebx           ; status 0
        int 0x80

    .exit1:
        mov eax, SYS_WRITE
        mov ebx, STDERR_FD
        mov ecx, err_open
        mov edx, err_len
        int 0x80
        mov eax, SYS_EXIT
        mov ebx, 1           ; status 1
        int 0x80
