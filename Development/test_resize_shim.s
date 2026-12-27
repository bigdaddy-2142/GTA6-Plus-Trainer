.intel_syntax noprefix
.text
.global run_hitbox
# fn, window, right_edge, thickness
run_hitbox:
 sub rsp,0x38
 movaps [rsp+0x20],xmm10
 movaps xmm10,xmm3
 movaps xmm3,xmm2
 mov rax,rdx
 call rcx
 movaps xmm10,[rsp+0x20]
 add rsp,0x38
 ret
.global run_mode
# fn,ctx,window,mouse_x,right,thickness,windowID
run_mode:
 push rsi
 push r15
 sub rsp,0x38
 movaps [rsp+0x20],xmm10
 mov rsi,rdx
 mov rax,r8
 movaps xmm2,xmm3
 movss xmm3,[rsp+0x70]
 movss xmm10,[rsp+0x78]
 mov r15d,[rsp+0x80]
 call rcx
 movaps xmm10,[rsp+0x20]
 add rsp,0x38
 pop r15
 pop rsi
 ret
.global run_drag
# fn,ctx,window
run_drag:
 push rsi
 sub rsp,0x20
 mov rsi,rdx
 mov rax,r8
 call rcx
 add rsp,0x20
 pop rsi
 ret
.section .note.GNU-stack,"",@progbits
.text
.global run_auto_mark
run_auto_mark:
 push rbx
 push r15
 sub rsp,8
 mov rax,rdi
 mov rdi,rsi
 xor ebx,ebx
 mov r15d,r8d
 mov r8,rcx
 call rax
 add rsp,8
 pop r15
 pop rbx
 ret
