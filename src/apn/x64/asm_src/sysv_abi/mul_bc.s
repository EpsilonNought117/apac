
#   O---------------------------------------------------------------------------O
#   |                                                                           |
#   |                      BASECASE MULTIPLICATION FUNCTIONS                    |
#   |                                                                           |
#   O---------------------------------------------------------------------------O

    #   Function Arguments
    #
    #   rdi -> result           (apn_dig_t*)
    #   rsi -> op1              (const apn_dig_t*)
    #   rdx -> op2              (const apn_dig_t*)
    #   rcx -> size1            (apn_size_t)
    #   r8  -> size2            (apn_size_t)

    #   ASSUMPTION
    #   (size1 >= size2)

.intel_syntax noprefix
.text
.globl mul_bc_x64, mul_bc_adx_bmi2_x64
.type  mul_bc_x64, @function
.type  mul_bc_adx_bmi2_x64, @function

#   -------------------------
#
#        MULX/ADOX/ADCX
#
#   -------------------------

# The fastest procedures utilizing ADX and BMI2 x64 ISA extensions
# 8x unroll adcx/adox/mulx variant with jump table

mul_bc_adx_bmi2_x64:
.cfi_startproc

    push    rbx
.cfi_adjust_cfa_offset 8
.cfi_rel_offset rbx, 0

    push    r12
.cfi_adjust_cfa_offset 8
.cfi_rel_offset r12, 0

    push    r13
.cfi_adjust_cfa_offset 8
.cfi_rel_offset r13, 0

    push    r14
.cfi_adjust_cfa_offset 8
.cfi_rel_offset r14, 0

    push    r15
.cfi_adjust_cfa_offset 8
.cfi_rel_offset r15, 0

.Ladx_bmi2_x64_start_of_func:

    mov     rbx, rdx        # op2 in rbx
    
    mov     r15, rcx        # r15 = size1
    mov     r9,  rcx        # r9  = size1
    mov     r13, rcx        # r13 = size1
    mov     r14, rcx        # r14 = size1
    
    shr     r9,  3          # size1 /= 8
    and     r13, 7          # size1 %= 8
    shl     r14, 3          # size1 *= sizeof(apn_dig_t)

.Ladx_bmi2_x64_pass_1_outer:

    mov     rcx, r9
    mov     rdx, QWORD PTR [rbx]
    xor     rax, rax

    test    rcx, rcx
    jz      .Ladx_bmi2_x64_pass1_bef_rmdr

.p2align 4
.Ladx_bmi2_x64_pass1_unroll_loop:

.set i, 0
.rept 8

    # Even iteration
    .if (i & 1) == 0
    
        mulx    r11, r10, QWORD PTR [rsi + i * 8]
        adc     r10, rax

    # Odd iteration
    .else

        mulx    rax, r10, QWORD PTR [rsi + i * 8]
        adc     r10, r11
    
    .endif

    mov     QWORD PTR [rdi + i * 8], r10

.set i, i + 1
.endr

    lea     rsi, [rsi + 64]
    lea     rdi, [rdi + 64]
    dec     rcx
    jnz     .Ladx_bmi2_x64_pass1_unroll_loop

.Ladx_bmi2_x64_pass1_bef_rmdr:

    mov     rcx, r13
    jrcxz   .Ladx_bmi2_x64_pass1_end

.p2align 4
.Ladx_bmi2_x64_pass1_rmdr_loop:

    mulx    r11, r10, QWORD PTR [rsi]
    adc     r10, rax
    mov     QWORD PTR [rdi], r10
    mov     rax, r11

    lea     rsi, [rsi + 8]
    lea     rdi, [rdi + 8]
    dec     rcx
    jnz     .Ladx_bmi2_x64_pass1_rmdr_loop

.Ladx_bmi2_x64_pass1_end:

    adc     rax, 0
    mov     QWORD PTR [rdi], rax

    sub     rdi, r14
    sub     rsi, r14
    add     rdi, 8
    add     rbx, 8

    dec     r8
    jz      .Ladx_bmi2_x64_end_of_func

.Ladx_bmi2_x64_bef_pass2:

    dec     r15
    
    mov     r9,  r15
    mov     r13, r15
    mov     r14, r15

    shr     r9,  3
    and     r13, 7
    shl     r14, 3

    lea     r12, [rip + .Ladx_bmi2_x64_jump_table]
    movsxd  rax, DWORD PTR [r12 + r13 * 4]
    add     r12, rax                      

.Ladx_bmi2_x64_pass2_outer_loop_start:

    mov     rcx, r9
    mov     rdx, QWORD PTR [rbx]
    mov     rax, QWORD PTR [rdi]

    test    rcx, rcx
    jz      .Ladx_bmi2_x64_pass2_bef_inner_rmdr

.p2align 4
.Ladx_bmi2_x64_pass2_inner_loop_unroll:

.set i, 0
.rept 8

    # Even iteration
    .if (i & 1) == 0

        mulx    r11, r10, QWORD PTR [rsi + i * 8]
        adcx    r10, rax
        adox    r11, QWORD PTR [rdi + i * 8 + 8]

    # Odd iteration
    .else
    
        mulx    rax, r10, QWORD PTR [rsi + i * 8]
        adcx    r10, r11
        adox    rax, QWORD PTR [rdi + i * 8 + 8]
    
    .endif

    mov     QWORD PTR [rdi + i * 8], r10

.set i, i + 1
.endr

    lea     rsi, [rsi + 64]
    lea     rdi, [rdi + 64]
    lea     rcx, [rcx - 1]
    jrcxz   .Ladx_bmi2_x64_pass2_bef_inner_rmdr
    jmp     .Ladx_bmi2_x64_pass2_inner_loop_unroll

.p2align 4
.Ladx_bmi2_x64_pass2_bef_inner_rmdr:

    jmp     r12

.p2align 4
.Ladx_bmi2_x64_jump_table:

    .long .Ladx_bmi2_x64_pass2_outer_loop_end - .Ladx_bmi2_x64_jump_table
    .long .Ladx_bmi2_x64_rem1 - .Ladx_bmi2_x64_jump_table
    .long .Ladx_bmi2_x64_rem2 - .Ladx_bmi2_x64_jump_table
    .long .Ladx_bmi2_x64_rem3 - .Ladx_bmi2_x64_jump_table
    .long .Ladx_bmi2_x64_rem4 - .Ladx_bmi2_x64_jump_table
    .long .Ladx_bmi2_x64_rem5 - .Ladx_bmi2_x64_jump_table
    .long .Ladx_bmi2_x64_rem6 - .Ladx_bmi2_x64_jump_table
    .long .Ladx_bmi2_x64_rem7 - .Ladx_bmi2_x64_jump_table

# Generate remainder cases using a macro
.macro REM_CASE outer

.p2align 4
.Ladx_bmi2_x64_rem\outer\():

.set i, 0
.rept \outer

    # Even iteration
    .if (i & 1) == 0
    
        mulx    r11, r10, QWORD PTR [rsi + i * 8]
        adcx    r10, rax
        adox    r11, QWORD PTR [rdi + i * 8 + 8]

    # Odd iteration
    .else

        mulx    rax, r10, QWORD PTR [rsi + i * 8]
        adcx    r10, r11
        adox    rax, QWORD PTR [rdi + i * 8 + 8]
    
    .endif

    mov     QWORD PTR [rdi + i * 8], r10

.set i, i + 1
.endr

    # Odd-sized loop: final iteration is even
    .if (\outer & 1) == 1
        mov     rax, r11
    .endif

    lea     rsi, [rsi + \outer * 8]
    lea     rdi, [rdi + \outer * 8]
    jmp     .Ladx_bmi2_x64_pass2_outer_loop_end

.endm

# Generate all remainder cases from 7 down to 1
REM_CASE 7
REM_CASE 6
REM_CASE 5
REM_CASE 4
REM_CASE 3
REM_CASE 2
REM_CASE 1

.Ladx_bmi2_x64_pass2_outer_loop_end:

    mulx    r11, r10, QWORD PTR [rsi]
    adcx    r10, rax
    adox    r11, rcx    # rcx is zero now

    mov     QWORD PTR [rdi], r10
    adc     r11, 0
    mov     QWORD PTR [rdi + 8], r11

    sub     rdi, r14
    sub     rsi, r14
    add     rdi, 8
    add     rbx, 8

    dec     r8
    jnz     .Ladx_bmi2_x64_pass2_outer_loop_start    

.Ladx_bmi2_x64_end_of_func:

    pop     r15
.cfi_adjust_cfa_offset -8
    
    pop     r14
.cfi_adjust_cfa_offset -8
    
    pop     r13
.cfi_adjust_cfa_offset -8
    
    pop     r12
.cfi_adjust_cfa_offset -8
    
    pop     rbx
.cfi_adjust_cfa_offset -8
    
    ret

.cfi_endproc
.size mul_bc_adx_bmi2_x64, .-mul_bc_adx_bmi2_x64

#   -------------------------
#
#            MUL/ADC
#
#   -------------------------

# Lowest common denominator x64 multiplication routine

mul_bc_x64:
.cfi_startproc

    push    rbx
.cfi_adjust_cfa_offset 8
.cfi_rel_offset rbx, 0

    push    r12
.cfi_adjust_cfa_offset 8
.cfi_rel_offset r12, 0

    push    r13
.cfi_adjust_cfa_offset 8
.cfi_rel_offset r13, 0

.Lx64_start_of_func:

    mov     rbx, rdx        # op2 in rbx
    mov     r9,  rcx
    mov     r11, rcx
    mov     r12, rcx

    shl     r9,  3      # size1 *= 8
    shr     r11, 2      # size1 /= 4
    and     r12, 3      # size1 %= 4
    
.Lx64_pass1_outer_start:

    xor     r13d, r13d              # temp = 0
    mov     r10, QWORD PTR [rbx]    # r10 = op2[0]
    mov     rax, r10                # rax = r10
    mov     rcx, r11
    test    rcx, rcx
    jz      .Lx64_pass1_bef_rmdr

.p2align 4
.Lx64_pass1_inner_unroll_loop:

.set i, 0
.rept 4

    mul     QWORD PTR [rsi + i * 8]         # rdx : rax = op1[i] * op2[0]
    
    add     rax, r13
    adc     rdx, 0

    mov     QWORD PTR [rdi + i * 8], rax
    mov     r13, rdx
    mov     rax, r10 

.set i, i + 1
.endr

    add     rsi, 32
    add     rdi, 32
    dec     rcx
    jnz     .Lx64_pass1_inner_unroll_loop

.p2align 4
.Lx64_pass1_bef_rmdr:

    mov     rcx, r12
    test    rcx, rcx
    jz      .Lx64_pass1_outer_end

.p2align 4
.Lx64_pass1_inner_rmdr_loop:

    mul     QWORD PTR [rsi]         # rdx : rax = op1[i] * op2[0]
    
    add     rax, r13
    adc     rdx, 0

    mov     QWORD PTR [rdi], rax
    mov     r13, rdx
    mov     rax, r10

    add     rsi, 8
    add     rdi, 8
    dec     rcx
    jnz     .Lx64_pass1_inner_rmdr_loop

.Lx64_pass1_outer_end:

    mov     QWORD PTR [rdi], r13

    sub     rsi, r9
    sub     rdi, r9
    add     rdi, 8
    add     rbx, 8

    dec     r8
    jz      .Lx64_end_of_func

.Lx64_pass2_outer_loop_start:

    xor     r13d, r13d
    mov     r10, QWORD PTR [rbx]
    mov     rax, r10

    mov     rcx, r11
    test    rcx, rcx
    jz      .Lx64_pass2_bef_rmdr

.p2align 4
.Lx64_pass2_inner_loop_unroll:

.set i, 0
.rept 4

    mul     QWORD PTR [rsi + i * 8]         # rdx : rax = op1[i] * op2[0]
    
    add     rax, QWORD PTR [rdi + i * 8]
    adc     rdx, 0
    add     rax, r13
    adc     rdx, 0

    mov     QWORD PTR [rdi + i * 8], rax
    mov     r13, rdx
    mov     rax, r10 

.set i, i + 1
.endr

    add     rsi, 32
    add     rdi, 32
    dec     rcx
    jnz     .Lx64_pass2_inner_loop_unroll

.p2align 4
.Lx64_pass2_bef_rmdr:

    mov     rcx, r12
    test    rcx, rcx
    jz      .Lx64_pass2_outer_loop_end

.p2align 4
.Lx64_pass2_inner_loop_rmdr:

    mul     QWORD PTR [rsi]

    add     rax, QWORD PTR [rdi]
    adc     rdx, 0
    add     rax, r13
    adc     rdx, 0

    mov     QWORD PTR [rdi], rax
    mov     r13, rdx
    mov     rax, r10

    add     rsi, 8
    add     rdi, 8
    dec     rcx
    jnz     .Lx64_pass2_inner_loop_rmdr

.p2align 4
.Lx64_pass2_outer_loop_end:

    mov     QWORD PTR [rdi], r13
    
    sub     rdi, r9
    sub     rsi, r9
    add     rdi, 8
    add     rbx, 8

    dec     r8
    jnz     .Lx64_pass2_outer_loop_start

.Lx64_end_of_func:

    pop     r13
.cfi_adjust_cfa_offset -8

    pop     r12
.cfi_adjust_cfa_offset -8

    pop     rbx
.cfi_adjust_cfa_offset -8
    ret

.cfi_endproc
.size mul_bc_x64, .-mul_bc_x64

.section .note.GNU-stack,"",@progbits
