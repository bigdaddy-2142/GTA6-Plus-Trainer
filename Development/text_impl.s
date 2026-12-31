.text
.globl text_impl
.type text_impl,@function
text_impl:
 cmp $0x01000000,%r9d
 jb 1f
 jmp native_text_body
1: ret
.size text_impl, .-text_impl
.globl text_dispatch
.type text_dispatch,@function
text_dispatch:
 cmpb $0,row_label_active(%rip)
 jne text_hook
 cmpb $0,shadow_active(%rip)
 je text_impl
 jmp text_hook
.size text_dispatch, .-text_dispatch

# Leaf detours execute inside the native Begin frame. All original registers
# and jump destinations are taken from the exact 1.0.6 instruction sequence.
.globl resize_hitbox
.type resize_hitbox,@function
resize_hitbox:
 movaps %xmm3,%xmm0
 subss %xmm10,%xmm0
 cmpb $1,root_resize_scope(%rip)
 jne 1f
 movss 0x44(%rax),%xmm0
1: jmp resize_hitbox_resume
.size resize_hitbox,.-resize_hitbox
.globl resize_mode
.type resize_mode,@function
resize_mode:
 mov %r15d,0x1fc3c(%rsi)
 cmpb $1,root_resize_scope(%rip)
 jne 1f
 movaps %xmm3,%xmm0
 subss %xmm10,%xmm0
 comiss %xmm0,%xmm2
 setb vertical_drag(%rip)
1: jmp resize_mode_resume
.size resize_mode,.-resize_mode
.globl resize_width
.type resize_width,@function
resize_width:
 cmpb $1,root_resize_scope(%rip)
 jne 1f
 cmpb $1,vertical_drag(%rip)
 je resize_width_skip
1: movss (%rsi),%xmm0
 subss 0x1fca8(%rsi),%xmm0
 jmp resize_width_resume
.size resize_width,.-resize_width
.globl resize_height
.type resize_height,@function
resize_height:
 movss 4(%rsi),%xmm0
 subss 0x1fcac(%rsi),%xmm0
 cmpb $1,root_resize_scope(%rip)
 jne 1f
 movss nav_height(%rip),%xmm1
 addss resize_content_minimum(%rip),%xmm1
 maxss resize_minimum(%rip),%xmm1
 maxss %xmm1,%xmm0
 movss 0xa0(%rsi),%xmm2
 xorps %xmm3,%xmm3
 maxss 0x48(%rax),%xmm3
 subss %xmm3,%xmm2
 subss resize_margin(%rip),%xmm2
 maxss %xmm1,%xmm2
 minss %xmm2,%xmm0
1: jmp resize_height_resume
.size resize_height,.-resize_height

.text
.globl world_type_cached
world_type_cached:
 movl %edi,world_pending_type(%rip)
 jmp world_label_dynamic
.globl world_type_live
world_type_live:
 movl %r12d,world_pending_type(%rip)
 jmp world_label_dynamic
.text
.globl auto_mark
auto_mark:
 leaq (%rdi,%rbx),%r9
 movl %edx,0xa0(%r9)
 movl (%r8,%rdx,4),%ecx
 cmpl %ecx,0x38(%r9)
 je 1f
 movl %ecx,0x38(%r9)
 cmpl $5,%r15d
 ja 1f
 movl catalog_generation(%rip),%eax
 cmpl catalog_snapshot(%rip),%eax
 jne 1f
 cmpl $5,catalog_state(%rip)
 jne 1f
 cmpl $0,has_vehicle(%rip)
 je 1f
 cmpl auto_generation(%rip),%eax
 je 2f
 movl %eax,auto_generation(%rip)
 movl $0,auto_mask(%rip)
2:
 lock btsl %r15d,auto_mask(%rip)
1:
 ret
.globl auto_consume_entry
auto_consume_entry:
 movl %ebx,auto_consume_cat(%rip)
 movb %bpl,auto_consume_busy(%rip)
 jmp auto_consume

.section .bodytext,"ax",@progbits
.globl body_desired_read
body_desired_read:
    xorl %edx,%edx
    cmpl $0,body_profiles_ready(%rip)
    je .Lbody_done
    cmpl $1,native_body_status(%rip)
    jne .Lbody_done
    cmpl $0,native_body_character(%rip)
    jl .Lbody_done
    cmpl $0,native_body_tracked(%rip)
    jne .Lbody_lucia
    leaq body_profiles+8(%rip),%rdx
    movl (%rdx,%rcx),%edx
    jmp .Lbody_done
.Lbody_lucia:
    cmpl $1,native_body_tracked(%rip)
    jne .Lbody_done
    leaq body_profiles+184(%rip),%rdx
    movl (%rdx,%rcx),%edx
.Lbody_done:
    jmp body_desired_resume


# Internal native raw-input handlers expect the capture byte in ECX, and
# retain raw-data/count registers in RDX/R8. This leaf preserves them.
.globl raw_capture_gate
.type raw_capture_gate,@function
raw_capture_gate:
 movzbl native_raw_capture(%rip),%ecx
 test %cl,%cl
 jne 1f
 cmpb $0,native_menu_open(%rip)
 je 1f
 movzbl capture_setting(%rip),%ecx
1: ret
.size raw_capture_gate, .-raw_capture_gate
