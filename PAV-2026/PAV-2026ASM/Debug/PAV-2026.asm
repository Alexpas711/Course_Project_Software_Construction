.686
.model flat, stdcall
OPTION CASEMAP:NONE
OPTION PROLOGUE:NONE
OPTION EPILOGUE:NONE

PavOutInt PROTO :DWORD
PavOutStr PROTO :DWORD
PavOutChar PROTO :DWORD
PavOutBool PROTO :DWORD
PavInInt PROTO
PavInStr PROTO :DWORD
PavInChar PROTO
PavCopyString PROTO :DWORD, :DWORD
PavDivisionByZero PROTO
Pav_lib_sum PROTO :DWORD, :DWORD
Pav_lib_strcmp PROTO :DWORD, :DWORD
Pav_lib_len PROTO :DWORD
Pav_lib_abs PROTO :DWORD
Pav_lib_max PROTO :DWORD, :DWORD
Pav_lib_min PROTO :DWORD, :DWORD
Pav_lib_ord PROTO :DWORD
Pav_lib_chr PROTO :DWORD
Pav_lib_even PROTO :DWORD
pav_fn_fact PROTO :DWORD
pav_fn_inrange PROTO :DWORD, :DWORD, :DWORD
pav_fn_nextch PROTO :DWORD
pav_fn_greet PROTO :DWORD
pav_fn_describe PROTO :DWORD
PavMain PROTO
PUBLIC PavMain

.const
pav_string_11 BYTE 110, 111, 98, 111, 100, 121, 0
pav_string_12 BYTE 104, 101, 108, 108, 111, 0
pav_string_14 BYTE 116, 101, 110, 0
pav_string_17 BYTE 102, 105, 118, 101, 32, 111, 114, 32, 116, 104, 105, 114, 116, 121, 45, 111, 110, 101, 0
pav_string_18 BYTE 117, 110, 107, 110, 111, 119, 110, 0
pav_string_21 BYTE 97, 112, 112, 108, 101, 0
pav_string_29 BYTE 98, 97, 110, 97, 110, 97, 0
pav_string_31 BYTE 0
pav_string_32 BYTE 115, 116, 97, 114, 116, 0
pav_string_33 BYTE 101, 110, 116, 101, 114, 32, 110, 117, 109, 98, 101, 114, 0
pav_string_34 BYTE 101, 110, 116, 101, 114, 32, 99, 104, 97, 114, 0

.code

pav_fn_fact PROC p0:DWORD
    push ebp
    mov ebp, esp
    movsx eax, WORD PTR p0
    push eax
    push 1
    pop ecx
    pop eax
    cmp eax, ecx
    setle al
    movzx eax, al
    push eax
    pop eax
    test eax, eax
    jz pav_L2
    push 1
    pop eax
    jmp pav_L0
    jmp pav_L1
pav_L2:
pav_L1:
    movsx eax, WORD PTR p0
    push eax
    movsx eax, WORD PTR p0
    push eax
    push 1
    pop ecx
    pop eax
    sub eax, ecx
    movsx eax, ax
    push eax
    call pav_fn_fact
    movsx eax, ax
    push eax
    pop ecx
    pop eax
    imul eax, ecx
    movsx eax, ax
    push eax
    pop eax
    jmp pav_L0
pav_L0:
    mov esp, ebp
    pop ebp
    ret 4
pav_fn_fact ENDP

pav_fn_inrange PROC p0:DWORD, p1:DWORD, p2:DWORD
    push ebp
    mov ebp, esp
    movsx eax, WORD PTR p0
    push eax
    movsx eax, WORD PTR p1
    push eax
    pop ecx
    pop eax
    cmp eax, ecx
    setge al
    movzx eax, al
    push eax
    movsx eax, WORD PTR p0
    push eax
    movsx eax, WORD PTR p2
    push eax
    pop ecx
    pop eax
    cmp eax, ecx
    setle al
    movzx eax, al
    push eax
    pop ecx
    pop eax
    and eax, ecx
    push eax
    pop eax
    jmp pav_L3
pav_L3:
    mov esp, ebp
    pop ebp
    ret 12
pav_fn_inrange ENDP

pav_fn_nextch PROC p0:DWORD
    push ebp
    mov ebp, esp
    movzx eax, BYTE PTR p0
    push eax
    call Pav_lib_ord
    movsx eax, ax
    push eax
    push 1
    pop ecx
    pop eax
    add eax, ecx
    movsx eax, ax
    push eax
    call Pav_lib_chr
    movzx eax, al
    push eax
    pop eax
    jmp pav_L4
pav_L4:
    mov esp, ebp
    pop ebp
    ret 4
pav_fn_nextch ENDP

pav_fn_greet PROC p0:DWORD
    push ebp
    mov ebp, esp
    sub esp, 256
    test BYTE PTR [esp], 0
    push DWORD PTR p0
    lea eax, [ebp - 256]
    push eax
    call PavCopyString
    lea eax, [ebp - 256]
    push eax
    call Pav_lib_len
    movsx eax, ax
    push eax
    push 0
    pop ecx
    pop eax
    cmp eax, ecx
    sete al
    movzx eax, al
    push eax
    pop eax
    test eax, eax
    jz pav_L7
    push OFFSET pav_string_11
    call PavOutStr
    jmp pav_L5
    jmp pav_L6
pav_L7:
pav_L6:
    push OFFSET pav_string_12
    call PavOutStr
    lea eax, [ebp - 256]
    push eax
    call PavOutStr
pav_L5:
    mov esp, ebp
    pop ebp
    ret 4
pav_fn_greet ENDP

pav_fn_describe PROC p0:DWORD
    push ebp
    mov ebp, esp
    movsx eax, WORD PTR p0
    push eax
    pop eax
    cmp eax, 10
    je pav_L10
    jmp pav_L11
pav_L10:
    push OFFSET pav_string_14
    call PavOutStr
    jmp pav_L9
pav_L11:
    cmp eax, 5
    je pav_L12
    cmp eax, 31
    je pav_L12
    jmp pav_L13
pav_L12:
    push OFFSET pav_string_17
    call PavOutStr
    jmp pav_L9
pav_L13:
    push OFFSET pav_string_18
    call PavOutStr
    movsx eax, WORD PTR p0
    push eax
    call PavOutInt
pav_L9:
pav_L8:
    mov esp, ebp
    pop ebp
    ret 4
pav_fn_describe ENDP

PavMain PROC
    push ebp
    mov ebp, esp
    sub esp, 272
    test BYTE PTR [esp], 0
    push 42
    pop eax
    mov WORD PTR [ebp - 2], ax
    push 10
    pop eax
    mov WORD PTR [ebp - 4], ax
    push 97
    pop eax
    mov BYTE PTR [ebp - 5], al
    push OFFSET pav_string_21
    lea eax, [ebp - 261]
    push eax
    call PavCopyString
    push 1
    pop eax
    mov BYTE PTR [ebp - 262], al
    push 0
    pop eax
    mov WORD PTR [ebp - 264], ax
    push 0
    pop eax
    mov WORD PTR [ebp - 266], ax
    xor eax, eax
    mov WORD PTR [ebp - 268], ax
    xor eax, eax
    mov BYTE PTR [ebp - 269], al
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    push 2
    pop ecx
    pop eax
    imul eax, ecx
    movsx eax, ax
    push eax
    pop ecx
    pop eax
    add eax, ecx
    movsx eax, ax
    push eax
    call PavOutInt
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    pop ecx
    pop eax
    add eax, ecx
    movsx eax, ax
    push eax
    push 2
    pop ecx
    pop eax
    imul eax, ecx
    movsx eax, ax
    push eax
    call PavOutInt
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    pop ecx
    pop eax
    sub eax, ecx
    movsx eax, ax
    push eax
    push 2
    pop ecx
    pop eax
    test ecx, ecx
    jnz pav_L15
    call PavDivisionByZero
pav_L15:
    cdq
    idiv ecx
    movsx eax, ax
    push eax
    call PavOutInt
    push 32767
    push 1
    pop ecx
    pop eax
    add eax, ecx
    movsx eax, ax
    push eax
    call PavOutInt
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    pop ecx
    pop eax
    cmp eax, ecx
    sete al
    movzx eax, al
    push eax
    call PavOutBool
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    pop ecx
    pop eax
    cmp eax, ecx
    setne al
    movzx eax, al
    push eax
    call PavOutBool
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    pop ecx
    pop eax
    cmp eax, ecx
    setl al
    movzx eax, al
    push eax
    call PavOutBool
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    pop ecx
    pop eax
    cmp eax, ecx
    setg al
    movzx eax, al
    push eax
    call PavOutBool
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    pop ecx
    pop eax
    cmp eax, ecx
    setle al
    movzx eax, al
    push eax
    call PavOutBool
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    pop ecx
    pop eax
    cmp eax, ecx
    setge al
    movzx eax, al
    push eax
    call PavOutBool
    movzx eax, BYTE PTR [ebp - 5]
    push eax
    push 122
    pop ecx
    pop eax
    cmp eax, ecx
    setl al
    movzx eax, al
    push eax
    call PavOutBool
    movzx eax, BYTE PTR [ebp - 262]
    push eax
    movsx eax, WORD PTR [ebp - 2]
    push eax
    push 0
    push 255
    mov eax, DWORD PTR [esp + 0]
    mov edx, DWORD PTR [esp + 8]
    mov DWORD PTR [esp + 0], edx
    mov DWORD PTR [esp + 8], eax
    call pav_fn_inrange
    movzx eax, al
    push eax
    pop ecx
    pop eax
    and eax, ecx
    push eax
    call PavOutBool
    push 0
    movzx eax, BYTE PTR [ebp - 262]
    push eax
    pop ecx
    pop eax
    or eax, ecx
    push eax
    call PavOutBool
    movzx eax, BYTE PTR [ebp - 262]
    push eax
    pop eax
    xor eax, 1
    push eax
    call PavOutBool
    push 5
    call pav_fn_fact
    movsx eax, ax
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    mov eax, DWORD PTR [esp + 0]
    mov edx, DWORD PTR [esp + 4]
    mov DWORD PTR [esp + 0], edx
    mov DWORD PTR [esp + 4], eax
    call Pav_lib_sum
    movsx eax, ax
    push eax
    call PavOutInt
    movsx eax, WORD PTR [ebp - 4]
    push eax
    movsx eax, WORD PTR [ebp - 2]
    push eax
    pop ecx
    pop eax
    sub eax, ecx
    movsx eax, ax
    push eax
    call Pav_lib_abs
    movsx eax, ax
    push eax
    call PavOutInt
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    mov eax, DWORD PTR [esp + 0]
    mov edx, DWORD PTR [esp + 4]
    mov DWORD PTR [esp + 0], edx
    mov DWORD PTR [esp + 4], eax
    call Pav_lib_min
    movsx eax, ax
    push eax
    call PavOutInt
    movsx eax, WORD PTR [ebp - 2]
    push eax
    movsx eax, WORD PTR [ebp - 4]
    push eax
    mov eax, DWORD PTR [esp + 0]
    mov edx, DWORD PTR [esp + 4]
    mov DWORD PTR [esp + 0], edx
    mov DWORD PTR [esp + 4], eax
    call Pav_lib_max
    movsx eax, ax
    push eax
    call PavOutInt
    movsx eax, WORD PTR [ebp - 2]
    push eax
    call Pav_lib_even
    movzx eax, al
    push eax
    call PavOutBool
    lea eax, [ebp - 261]
    push eax
    push OFFSET pav_string_29
    mov eax, DWORD PTR [esp + 0]
    mov edx, DWORD PTR [esp + 4]
    mov DWORD PTR [esp + 0], edx
    mov DWORD PTR [esp + 4], eax
    call Pav_lib_strcmp
    movsx eax, ax
    push eax
    call PavOutInt
    lea eax, [ebp - 261]
    push eax
    call Pav_lib_len
    movsx eax, ax
    push eax
    call PavOutInt
    movzx eax, BYTE PTR [ebp - 5]
    push eax
    call Pav_lib_ord
    movsx eax, ax
    push eax
    call PavOutInt
    push 66
    call Pav_lib_chr
    movzx eax, al
    push eax
    call PavOutChar
    movzx eax, BYTE PTR [ebp - 5]
    push eax
    call pav_fn_nextch
    movzx eax, al
    push eax
    call PavOutChar
    lea eax, [ebp - 261]
    push eax
    call pav_fn_greet
    push OFFSET pav_string_31
    call pav_fn_greet
    push 10
    call pav_fn_describe
    push 5
    call pav_fn_describe
    push 31
    call pav_fn_describe
    movsx eax, WORD PTR [ebp - 2]
    push eax
    call pav_fn_describe
pav_L16:
    movsx eax, WORD PTR [ebp - 264]
    push eax
    push 5
    pop ecx
    pop eax
    cmp eax, ecx
    setl al
    movzx eax, al
    push eax
    pop eax
    test eax, eax
    jz pav_L17
    movsx eax, WORD PTR [ebp - 264]
    push eax
    push 0
    pop ecx
    pop eax
    cmp eax, ecx
    sete al
    movzx eax, al
    push eax
    pop eax
    test eax, eax
    jz pav_L19
    push OFFSET pav_string_32
    call PavOutStr
    jmp pav_L18
pav_L19:
    movsx eax, WORD PTR [ebp - 264]
    push eax
    call Pav_lib_even
    movzx eax, al
    push eax
    pop eax
    test eax, eax
    jz pav_L20
    movsx eax, WORD PTR [ebp - 266]
    push eax
    movsx eax, WORD PTR [ebp - 264]
    push eax
    pop ecx
    pop eax
    add eax, ecx
    movsx eax, ax
    push eax
    pop eax
    mov WORD PTR [ebp - 266], ax
    jmp pav_L18
pav_L20:
    movsx eax, WORD PTR [ebp - 264]
    push eax
    call PavOutInt
pav_L18:
    movsx eax, WORD PTR [ebp - 264]
    push eax
    push 1
    pop ecx
    pop eax
    add eax, ecx
    movsx eax, ax
    push eax
    pop eax
    mov WORD PTR [ebp - 264], ax
    jmp pav_L16
pav_L17:
    movsx eax, WORD PTR [ebp - 266]
    push eax
    call PavOutInt
    push OFFSET pav_string_33
    call PavOutStr
    call PavInInt
    mov WORD PTR [ebp - 268], ax
    movsx eax, WORD PTR [ebp - 268]
    push eax
    call pav_fn_describe
    push OFFSET pav_string_34
    call PavOutStr
    call PavInChar
    mov BYTE PTR [ebp - 269], al
    movzx eax, BYTE PTR [ebp - 269]
    push eax
    call PavOutChar
    movzx eax, BYTE PTR [ebp - 269]
    push eax
    call Pav_lib_ord
    movsx eax, ax
    push eax
    call PavOutInt
pav_L14:
    mov esp, ebp
    pop ebp
    ret
PavMain ENDP
END
