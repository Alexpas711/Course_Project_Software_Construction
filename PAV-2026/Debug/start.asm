.586
.model flat, C
includelib PAV-2026LIB.lib
includelib msvcrtd.lib
includelib ucrtd.lib
includelib vcruntimed.lib
includelib kernel32.lib
PavMain PROTO STDCALL
PUBLIC main

.code
main PROC
    call PavMain
    xor eax, eax
    ret
main ENDP
END