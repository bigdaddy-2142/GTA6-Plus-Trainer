.intel_syntax noprefix
.text
.global combined_entry,combined_end
combined_entry:
 sub rsp,0x48
 mov [rsp+0x20],rcx
 mov [rsp+0x28],edx
 mov [rsp+0x30],r8
 # Keep the complete original CRT entry point, including TLS/CRT startup,
 # security cookie initialization, process/thread attach and detach.
 call backend_entry
 cmp dword ptr [rsp+0x28],1
 jne .done
 test eax,eax
 je .done
 mov rcx,[rsp+0x20]
 mov edx,[rsp+0x28]
 mov r8,[rsp+0x30]
 call plus_entry
.done:
 add rsp,0x48
 ret
combined_end:
