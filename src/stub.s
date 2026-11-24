BITS 64
%define SYS_write    1
%define SYS_mprotect 10
%define PROT_RX   5          ; R-X
%define PROT_RWX  7          ; R W X
%define PAGE      4096

_start:
        sub     rsp, 16                 ; 16 o de scratch (buffer keystream)

;  0) banniere : write(1, "....WOODY....\n", woody_len)
        lea     rsi, [rel woody_msg]
        mov     rdx, woody_len
        mov     rdi, 1                  ; fd = stdout
        mov     rax, SYS_write
        syscall                         ; clobber rcx, r11 (rien d'utile encore)
        jmp     .base

;  1) base : recupere le slide de chargement dans r15 
.base:
        lea     rax, [rel _start]
        mov     rbx, [rel stub_vaddr]   ; [PATCH] vaddr-link de _start
        sub     rax, rbx
        mov     r15, rax                ; r15 = base (préservée partout)
        jmp     .zone_runtime

;  zone runtime : adresse et taille exactes de la zone chiffree 
.zone_runtime:
        mov     r12, [rel vaddr_zone]   ; [PATCH]
        add     r12, r15                ; r12 = début zone (runtime, exact)
        mov     r13, [rel taille_zone]  ; [PATCH] r13 = taille (exacte)
        jmp     .mprotect_rwx

;  2) mprotect : alignement page, R-X -> RWX 
.mprotect_rwx:
        mov     r14, r12
        and     r14, ~(PAGE-1)          ; astart = start & ~0xFFF
        mov     rsi, r12
        add     rsi, r13                ; end = start + taille
        sub     rsi, r14                ; end - astart
        add     rsi, PAGE-1
        and     rsi, ~(PAGE-1)          ; alen = arrondi haut
        push    r14                     ; sauve astart  (pour le 2e mprotect)
        push    rsi                     ; sauve alen
        mov     rdi, r14
        mov     rdx, PROT_RWX
        mov     rax, SYS_mprotect
        syscall                         ; R-X -> RWX   (clobber rcx, r11)
        jmp     .decrypt

;  3) dechiffrement CTR (boucle chaude : pas de jmp superflu dedans) 
.decrypt:
        xor     r14, r14                ; compteur CTR
        xor     rbx, rbx                ; i = index octet
.blk:
        cmp     rbx, r13
        jae     .restore
        mov     rax, r14
        shr     rax, 32
        mov     r8d, eax                ; v0 = compteur (bits hauts) = (pos >> 32)
        mov     r9d, r14d               ; v1 = compteur (bits bas)  = (uint32_t)pos
        call    xtea_block              ; -> r8d=ks0, r9d=ks1
        mov     [rsp+16], r8d           ; buffer keystream (scratch initial)
        mov     [rsp+20], r9d
        mov     rcx, r13
        sub     rcx, rbx                ; restant
        cmp     rcx, 8
        jbe     .n
        mov     rcx, 8                  ; min(8, restant)
.n:
        xor     rdx, rdx                ; j = 0
.byte:
        mov     al, [rsp+16+rdx]
        xor     [r12+rbx], al           ; zone[i] ^= ks[j]
        inc     rdx
        inc     rbx
        dec     rcx
        jnz     .byte
        inc     r14                     ; compteur++
        jmp     .blk

;  4) restaurer les permissions : RWX -> R-X 
.restore:
        pop     rsi                     ; alen
        pop     rdi                     ; astart
        mov     rdx, PROT_RX
        mov     rax, SYS_mprotect
        syscall                         ; RWX -> R-X
        jmp     .jump_entry

;  5) saut vers l'entry original du programme 
.jump_entry:
        mov     rax, [rel binary_entry] ; [PATCH]
        add     rax, r15
        add     rsp, 16
        xor     edx, edx                ; rdx = NULL : aucun finaliseur à enregistrer (évite le clobber)
        jmp     rax

; ================================================================
;  XTEA encipher - génère 1 bloc de keystream (CTR)
;  in : r8d=v0, r9d=v1   out : r8d, r9d   (feuille, n'écrase que du caller-saved)
; ================================================================
xtea_block:
        lea     rsi, [rel xtea_key]     ; clé k[0..3]  (RIP-rel interdit avec index -> lea d'abord)
        xor     edx, edx                ; sum = 0
        mov     ecx, 32                 ; 32 itérations
.round:
        mov     eax, r9d
        shl     eax, 4
        mov     r10d, r9d
        shr     r10d, 5
        xor     eax, r10d
        add     eax, r9d                ; ((v1<<4)^(v1>>5)) + v1
        mov     r10d, edx
        and     r10d, 3
        mov     r11d, [rsi + r10*4]     ; k[sum & 3]
        add     r11d, edx
        xor     eax, r11d
        add     r8d, eax                ; v0 +=

        add     edx, 0x9E3779B9         ; sum += delta

        mov     eax, r8d
        shl     eax, 4
        mov     r10d, r8d
        shr     r10d, 5
        xor     eax, r10d
        add     eax, r8d                ; ((v0<<4)^(v0>>5)) + v0
        mov     r10d, edx
        shr     r10d, 11
        and     r10d, 3
        mov     r11d, [rsi + r10*4]     ; k[(sum>>11) & 3]
        add     r11d, edx
        xor     eax, r11d
        add     r9d, eax                ; v1 +=

        dec     ecx
        jnz     .round
        ret

; message affiche au lancement (pas de patch : lu en RIP-relatif)
woody_msg:  db "....WOODY....", 10
woody_len   equ $ - woody_msg

; ================================================================
;  CARTE DES TROUS - fin du stub, patchée par le packer
;  Patchée SUR LE FICHIER (avant exécution) -> lecture seule au runtime
; ================================================================

align 8
    stub_vaddr:    dq 0xAAAAAAAAAAAAAAAA   ; [PATCH] vaddr-link de _start (= new_entry)
    vaddr_zone:    dq 0xBBBBBBBBBBBBBBBB   ; [PATCH] vaddr-link début zone
    taille_zone:   dq 0xCCCCCCCCCCCCCCCC   ; [PATCH] taille zone (octets)
    binary_entry:  dq 0xDDDDDDDDDDDDDDDD   ; [PATCH] e_entry original, verbatim
align 4
    xtea_key:      dd 0x11111111, 0x22222222, 0x33333333, 0x44444444  ; [PATCH] clé 128 bits