global main
global print_multi
global getmulti
global add_multi
global rand_num
global PRmulti

extern printf
extern puts
extern fgets
extern malloc
extern stdin


section .bss
buf resb 600

section .data
fmt_argc db "argc = %d", 10, 0
fmt_hex  db "%02hhx", 0
empty    db 0
STATE dw 0xACE1     
MASK  dw 0xB400
fmt_r16 db "%04hx", 10, 0

x_struct:
    dd 5
x_num:
    db 0xaa, 1, 2, 0x44, 0x4f
y_struct:
    dd 3
y_num:
    db 0x01, 0x02, 0x03

section .text

;-----------------------------------------
; hex_to_val: AL = '0'..'9'/'A'..'F'/'a'..'f'
; returns AL = 0..15, invalid -> 0
;-----------------------------------------
hex_to_val:
    cmp al, '0'
    jb  .bad
    cmp al, '9'
    jbe .dig

    cmp al, 'A'
    jb  .maybe_lower
    cmp al, 'F'
    jbe .upper

.maybe_lower:
    cmp al, 'a'
    jb  .bad
    cmp al, 'f'
    jbe .lower
    jmp .bad

.dig:
    sub al, '0'
    ret
.upper:
    sub al, 'A'
    add al, 10
    ret
.lower:
    sub al, 'a'
    add al, 10
    ret
.bad:
    xor al, al
    ret

;-----------------------------------------
; void print_multi(struct multi* p)
; struct multi:
;   [p+0] = size (dword)
;   [p+4] = num[0] (little endian bytes)
; prints hex from MSB..LSB (reverse over bytes)
;-----------------------------------------
print_multi:

    push ebp
    mov  ebp, esp
    push ebx
    push esi
    push edi

    mov esi, [ebp+8]      ; p
    mov edi, [esi]        ; size
    lea ebx, [esi+4]      ; num base
    dec edi               ; last index = size-1
    ; skip leading zero (most significant byte)
.skip_zero:
    cmp edi, 0
    jle .print_loop        ; אם נשאר רק בייט אחד – מדפיסים
    mov al, [ebx + edi]
    cmp al, 0
    jne .print_loop
    dec edi
    jmp .skip_zero

.print_loop:
    cmp edi, 0
    jl  .done

    movzx eax, byte [ebx + edi]
    push eax
    push fmt_hex
    call printf
    add  esp, 8

    dec edi
    jmp .print_loop

.done:
    push empty
    call puts
    add  esp, 4

    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret

;-----------------------------------------
; struct multi* getmulti()
; reads a hex string line from stdin into dynamically allocated struct multi.
; Handles odd number of hex digits by treating it as if there is a leading '0'.
; Returns x_struct if fgets failed (EOF).
;-----------------------------------------
getmulti:
    push ebp
    mov  ebp, esp
    push ebx
    push esi
    push edi
    sub  esp, 4           ; [ebp-4] = original hex length

    ; fgets(buf, 600, stdin)
    push dword [stdin]
    push 600
    push buf
    call fgets
    add  esp, 12

    test eax, eax
    jz   .return_x

    mov esi, buf
    xor ecx, ecx          ; ecx = length (hex chars)

.len_loop:
    mov al, [esi+ecx]
    cmp al, 10            ; '\n' ?
    je  .len_done
    cmp al, 13            ; '\r' ?
    je  .len_done
    cmp al, 0             ; '\0' ?
    je  .len_done
    inc ecx
    jmp .len_loop

.len_done:
    mov [ebp-4], ecx      ; save original length

    ; bytes = (len + 1) / 2
    mov eax, ecx
    add eax, 1
    shr eax, 1
    mov edi, eax          ; edi = number of bytes in num[]

    ; malloc(4 + bytes)
    lea eax, [edi + 4]
    push eax
    call malloc
    add  esp, 4
    test eax, eax
    jz   .return_x        ; if malloc failed, fallback (simple)

    mov ebx, eax          ; ebx = new struct*
    mov [ebx], edi        ; struct->size = bytes
    lea esi, [ebx + 4]    ; esi = struct->num base

    ; edx = &buf[len-2] (high nibble char of last pair)
    mov ecx, [ebp-4]
    lea edx, [buf + ecx - 2]

    xor ecx, ecx          ; ecx = byte index in num[]

.conv_loop:
    cmp ecx, edi
    jge .done_conv

    ; high nibble: if edx < buf (odd length), use '0'
    cmp edx, buf
    jb  .use_zero_high
    mov al, [edx]
    jmp .have_high
.use_zero_high:
    mov al, '0'
.have_high:
    call hex_to_val
    shl al, 4
    mov ah, al

    ; low nibble always exists
    mov al, [edx+1]
    call hex_to_val
    or  al, ah

    mov [esi + ecx], al   ; little-endian: least significant byte first

    inc ecx
    sub edx, 2
    jmp .conv_loop

.done_conv:
    mov eax, ebx          ; return struct*

    add esp, 4
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret

.return_x:
    mov eax, x_struct

    add esp, 4
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret

;-----------------------------------------
; struct multi* add_multi(struct multi* p, struct multi* q)
; result size = max(p->size, q->size) + 1
; little-endian byte addition with carry
;-----------------------------------------
add_multi:
    push ebp
    mov  ebp, esp
    push ebx
    push esi
    push edi
    sub  esp, 20              ; locals:
                              ; [ebp-4]  sizeP
                              ; [ebp-8]  sizeQ    
                              ; [ebp-12] maxSize    
                              ; [ebp-16] res*
                              ; [ebp-20] carry (byte)

    mov esi, [ebp+8]          ; p*
    mov edi, [ebp+12]         ; q*

    mov eax, [esi]            ; sizeP
    mov [ebp-4], eax
    mov eax, [edi]            ; sizeQ
    mov [ebp-8], eax

    ; maxSize
    mov eax, [ebp-4]
    mov ebx, [ebp-8]
    mov ecx, eax
    cmp ecx, ebx
    jae .max_ok
    mov ecx, ebx
.max_ok:
    mov [ebp-12], ecx

    ; malloc(4 + (maxSize+1))
    mov eax, [ebp-12]
    add eax, 5
    push eax
    call malloc
    add  esp, 4
    test eax, eax
    jz   .fail

    mov [ebp-16], eax         ; res*
    mov edx, eax              ; edx = res*

    ; res->size = maxSize + 1
    mov eax, [ebp-12]
    inc eax
    mov [edx], eax

    lea esi, [esi+4]          ; pBytes
    lea edi, [edi+4]          ; qBytes
    lea ebx, [edx+4]          ; resBytes

    mov byte [ebp-20], 0      ; carry=0
    xor ecx, ecx              ; i=0

.loop:
    mov eax, [ebp-12]         ; maxSize
    cmp ecx, eax
    jae .write_last

    ; a = (i < sizeP) ? pBytes[i] : 0
    mov eax, [ebp-4]
    cmp ecx, eax
    jae .a0
    movzx eax, byte [esi+ecx]
    jmp .a_ok
.a0:
    xor eax, eax
.a_ok:

    ; b = (i < sizeQ) ? qBytes[i] : 0
    mov edx, [ebp-8]
    cmp ecx, edx
    jae .b0
    movzx edx, byte [edi+ecx]
    jmp .b_ok
.b0:
    xor edx, edx
.b_ok:

    add eax, edx
    movzx edx, byte [ebp-20]
    add eax, edx

    mov [ebx+ecx], al

    cmp eax, 255
    setg dl
    mov [ebp-20], dl          ; carry = 0/1

    inc ecx
    jmp .loop

.write_last:
    mov dl, [ebp-20]
    mov [ebx+ecx], dl

    mov eax, [ebp-16]         ; return res*
    jmp .done

.fail:
    xor eax, eax

.done:
    add esp, 20
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret

rand_num:
    push ebp
    mov  ebp, esp
    push ebx
    push edx

    mov ax, [STATE]        ; AX = state (16-bit)
    mov bx, ax
    and bx, [MASK]         ; BX = masked taps

    ; parity(masked 16 bits) using PF on XOR of bytes
    mov dl, bl
    xor dl, bh
    test dl, dl            ; sets PF based on dl
    setpo dl               ; DL=1 if odd parity else 0  (DO NOT touch flags before this)

    ; shift right, insert newbit into MSB
    mov ax, [STATE]
    shr ax, 1

    movzx edx, dl          ; EDX = 0/1 (doesn't change flags, but flags don't matter now)
    shl dx, 15             ; DX = newbit << 15
    or  ax, dx

    mov [STATE], ax        ; update state, return AX as the random value

    pop edx
    pop ebx
    mov esp, ebp
    pop ebp
    ret


; struct multi* PRmulti()
; returns pointer to newly allocated multi:
;   [p+0]=size (dword = n)
;   [p+4..]=n random bytes (little-endian)
PRmulti:
    push ebp
    mov  ebp, esp
    push ebx
    push esi
    push edi

.get_n:
    call rand_num
    movzx edi, al          ; n in EDI (0..255)
    test edi, edi
    jz   .get_n            ; if 0, generate again

    ; malloc(4 + n)
    mov eax, edi
    add eax, 4
    push eax
    call malloc
    add  esp, 4
    test eax, eax
    jz   .fail

    mov ebx, eax           ; EBX = struct*
    mov [ebx], edi         ; size = n
    lea esi, [ebx+4]       ; num base

    xor ecx, ecx           ; i=0
.fill:
    cmp ecx, edi
    jae .done

    call rand_num
    mov [esi+ecx], al      ; store random byte
    inc ecx
    jmp .fill

.done:
    mov eax, ebx           ; return struct*
    jmp .exit

.fail:
    xor eax, eax

.exit:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret

;-----------------------------------------
; int main(int argc, char** argv)
; prints argc & argv, then:
;   - if "-I": reads 2 multis, prints sum
;   - else: reads 1 multi and prints it
;-----------------------------------------
main:
    push ebp
    mov  ebp, esp
    push ebx
    push esi
    push edi

    ; printf("argc = %d\n", argc)
    mov eax, [ebp+8]
    push eax
    push fmt_argc
    call printf
    add  esp, 8

    ; puts(argv[i]) for i=0..argc-1
    xor edi, edi
    mov esi, [ebp+8]      ; argc
    mov ebx, [ebp+12]     ; argv

.argv_loop:
    cmp edi, esi
    jge .after_argv

    mov eax, [ebx + edi*4]
    push eax
    call puts
    add  esp, 4

    inc edi
    jmp .argv_loop

.after_argv:
    mov eax, [ebp+8]          ; argc
    cmp eax, 2
    jne .default_one

    mov ebx, [ebp+12]         ; argv
    mov eax, [ebx+4]          ; argv[1]

    cmp byte [eax], '-'
    jne .default_one
    cmp byte [eax+1], 'I'
    jne .check_R
    cmp byte [eax+2], 0
    jne .check_R

    ; mode -I:
    call getmulti              ; p
    mov esi, eax
    push esi
    call print_multi
    add  esp, 4

    call getmulti              ; q
    mov edi, eax
    push edi
    call print_multi
    add  esp, 4

    push edi
    push esi
    call add_multi
    add  esp, 8

    push eax
    call print_multi
    add  esp, 4
    jmp .exit_ok

.check_R:
    cmp byte [eax], '-'
    jne .default_one
    cmp byte [eax+1], 'R'
    jne .default_one
    cmp byte [eax+2], 0
    jne .default_one

    ; -R mode
    call PRmulti
    mov esi, eax
    push esi
    call print_multi
    add  esp, 4

    call PRmulti
    mov edi, eax
    push edi
    call print_multi
    add  esp, 4

    push edi
    push esi
    call add_multi
    add  esp, 8

    push eax
    call print_multi
    add  esp, 4
    jmp .exit_ok


.default_one:
    mov esi, x_struct
    push esi
    call print_multi
    add  esp, 4

    mov edi, y_struct
    push edi
    call print_multi
    add  esp, 4

    push edi
    push esi
    call add_multi
    add  esp, 8

    push eax
    call print_multi
    add  esp, 4
    jmp .exit_ok

.exit_ok:
    mov eax, 0
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret

