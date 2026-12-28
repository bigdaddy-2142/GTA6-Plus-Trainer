.intel_syntax noprefix
.text
# MS x64 API wrappers, same signatures as verified original callsites.
.global safe_update,safe_update_end,safe_create,safe_create_end,safe_scan,safe_scan_end,safe_remove,safe_remove_end,scan_interval
safe_update:
 sub rsp,0x48
 mov [rsp+0x30],rcx
 mov rax,[rcx]
 or rax,[rcx+8]
 jz .update_done
 cmp dword ptr [rcx+0x10],0
 je .update_done
 cmp dword ptr [rcx+0x10],-1
 je .update_done
 call entity_exists
 test al,al
 jz .update_done
 mov rdx,[rsp+0x30]
 lea rcx,[rsp+0x20]
 call entity_coords
 lea rcx,[rsp+0x20]
 call finite_coords
 test eax,eax
 jz .update_done
 mov rax,[rsp+0x30]
 mov ecx,[rax+0x10]
 lea rdx,[rsp+0x20]
 call blip_coords
.update_done:
 add rsp,0x48
 ret
safe_update_end:

# The original creation caller already verified the entity this scan.
# Reject invalid floating-point positions before creating the marker.
safe_create:
 mov eax,[rcx]
 and eax,0x7f800000
 cmp eax,0x7f800000
 je .reject
 mov eax,[rcx+4]
 and eax,0x7f800000
 cmp eax,0x7f800000
 je .reject
 mov eax,[rcx+8]
 and eax,0x7f800000
 cmp eax,0x7f800000
 je .reject
 jmp create_coord
.reject:
 xor eax,eax
 ret
safe_create_end:

finite_coords:
 mov eax,[rcx]
 and eax,0x7f800000
 cmp eax,0x7f800000
 je .invalid
 mov eax,[rcx+4]
 and eax,0x7f800000
 cmp eax,0x7f800000
 je .invalid
 mov eax,[rcx+8]
 and eax,0x7f800000
 cmp eax,0x7f800000
 je .invalid
 mov eax,1
 ret
.invalid:
 xor eax,eax
 ret

# Gate the scan on the existing native suppression condition first.
# Preserve scanner use by other original functions when the blip master is off.
safe_scan:
 sub rsp,0x38
 movsd [rsp+0x20],xmm0
 cmp byte ptr [rip+map_enabled],0
 je .run_scan
 call native_suppression
 test al,al
 jz .run_scan
 cmp byte ptr [rip+allow_suppressed],0
 jne .run_scan
 mov rax,[rip+active_begin]
 cmp rax,[rip+active_end]
 je .scan_done
 call clear_blips
 jmp .scan_done
.run_scan:
 call scan_entities
 cmp byte ptr [rip+map_enabled],0
 je .scan_done
 movsd xmm0,[rsp+0x20]
 call update_active
.scan_done:
 add rsp,0x38
 ret
safe_scan_end:

# Do not keep retrying retired numeric handles after a transition.
# Only the currently owned handle is checked/removed synchronously.
safe_remove:
 sub rsp,0x38
 mov [rsp+0x20],rcx
 mov ecx,[rcx]
 test ecx,ecx
 jz .remove_done
 cmp ecx,-1
 je .remove_done
 call blip_exists
 test al,al
 jz .remove_done
 mov rcx,[rsp+0x20]
 call remove_blip
.remove_done:
 add rsp,0x38
 ret
safe_remove_end:
.balign 8
scan_interval: .double 0.75

# Pool entries can also become stale during a scan. Return an out-of-range
# finite position on failure so the native distance checks skip the candidate.
.global safe_candidate_coords,safe_candidate_coords_end
safe_candidate_coords:
 sub rsp,0x38
 mov [rsp+0x20],rcx
 mov [rsp+0x28],rdx
 mov rax,[rdx]
 or rax,[rdx+8]
 jz .candidate_invalid
 mov rcx,rdx
 call entity_exists
 test al,al
 jz .candidate_invalid
 mov rcx,[rsp+0x20]
 mov rdx,[rsp+0x28]
 call entity_coords
 mov rcx,[rsp+0x20]
 call finite_coords
 test eax,eax
 jnz .candidate_return
.candidate_invalid:
 mov rcx,[rsp+0x20]
 mov dword ptr [rcx],0x4e6e6b28
 mov dword ptr [rcx+4],0x4e6e6b28
 mov dword ptr [rcx+8],0x4e6e6b28
.candidate_return:
 mov rax,[rsp+0x20]
 add rsp,0x38
 ret
safe_candidate_coords_end:
