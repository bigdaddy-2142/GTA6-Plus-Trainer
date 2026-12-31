.text
.globl AcquireSRWLockExclusive
AcquireSRWLockExclusive:
jmp *iat_AcquireSRWLockExclusive(%rip)
.globl CloseHandle
CloseHandle:
jmp *iat_CloseHandle(%rip)
.globl CreateDirectoryW
CreateDirectoryW:
jmp *iat_CreateDirectoryW(%rip)
.globl CreateFileW
CreateFileW:
jmp *iat_CreateFileW(%rip)
.globl CreateThread
CreateThread:
jmp *iat_CreateThread(%rip)
.globl DeleteFileW
DeleteFileW:
jmp *iat_DeleteFileW(%rip)
.globl DisableThreadLibraryCalls
DisableThreadLibraryCalls:
jmp *iat_DisableThreadLibraryCalls(%rip)
.globl FlushFileBuffers
FlushFileBuffers:
jmp *iat_FlushFileBuffers(%rip)
.globl FlushInstructionCache
FlushInstructionCache:
jmp *iat_FlushInstructionCache(%rip)
.globl GetCurrentProcess
GetCurrentProcess:
jmp *iat_GetCurrentProcess(%rip)
.globl GetCurrentProcessId
GetCurrentProcessId:
jmp *iat_GetCurrentProcessId(%rip)
.globl GetFileAttributesW
GetFileAttributesW:
jmp *iat_GetFileAttributesW(%rip)
.globl GetFileSizeEx
GetFileSizeEx:
jmp *iat_GetFileSizeEx(%rip)
.globl GetLastError
GetLastError:
jmp *iat_GetLastError(%rip)
.globl GetLocalTime
GetLocalTime:
jmp *iat_GetLocalTime(%rip)
.globl GetModuleFileNameW
GetModuleFileNameW:
jmp *iat_GetModuleFileNameW(%rip)
.globl GetModuleHandleExW
GetModuleHandleExW:
jmp *iat_GetModuleHandleExW(%rip)
.globl GetModuleHandleW
GetModuleHandleW:
jmp *iat_GetModuleHandleW(%rip)
.globl GetProcAddress
GetProcAddress:
jmp *iat_GetProcAddress(%rip)
.globl GetTempPathW
GetTempPathW:
jmp *iat_GetTempPathW(%rip)
.globl LoadLibraryW
LoadLibraryW:
jmp *iat_LoadLibraryW(%rip)
.globl MoveFileExW
MoveFileExW:
jmp *iat_MoveFileExW(%rip)
.globl ReadFile
ReadFile:
jmp *iat_ReadFile(%rip)
.globl ReleaseSRWLockExclusive
ReleaseSRWLockExclusive:
jmp *iat_ReleaseSRWLockExclusive(%rip)
.globl RtlAddFunctionTable
RtlAddFunctionTable:
jmp *iat_RtlAddFunctionTable(%rip)
.globl RtlDeleteFunctionTable
RtlDeleteFunctionTable:
jmp *iat_RtlDeleteFunctionTable(%rip)
.globl Sleep
Sleep:
jmp *iat_Sleep(%rip)
.globl VirtualAlloc
VirtualAlloc:
jmp *iat_VirtualAlloc(%rip)
.globl VirtualFree
VirtualFree:
jmp *iat_VirtualFree(%rip)
.globl VirtualProtect
VirtualProtect:
jmp *iat_VirtualProtect(%rip)
.globl WaitForSingleObject
WaitForSingleObject:
jmp *iat_WaitForSingleObject(%rip)
.globl WriteFile
WriteFile:
jmp *iat_WriteFile(%rip)
.section .idata,"aw"
.balign 8
.globl import_descriptor, import_end, iat_start, iat_end
import_descriptor:
.long ilt,0,0,library_name,iat_start
.zero 20
import_end:
.balign 8
ilt:
.quad hint_AcquireSRWLockExclusive
.quad hint_CloseHandle
.quad hint_CreateDirectoryW
.quad hint_CreateFileW
.quad hint_CreateThread
.quad hint_DeleteFileW
.quad hint_DisableThreadLibraryCalls
.quad hint_FlushFileBuffers
.quad hint_FlushInstructionCache
.quad hint_GetCurrentProcess
.quad hint_GetCurrentProcessId
.quad hint_GetFileAttributesW
.quad hint_GetFileSizeEx
.quad hint_GetLastError
.quad hint_GetLocalTime
.quad hint_GetModuleFileNameW
.quad hint_GetModuleHandleExW
.quad hint_GetModuleHandleW
.quad hint_GetProcAddress
.quad hint_GetTempPathW
.quad hint_LoadLibraryW
.quad hint_MoveFileExW
.quad hint_ReadFile
.quad hint_ReleaseSRWLockExclusive
.quad hint_RtlAddFunctionTable
.quad hint_RtlDeleteFunctionTable
.quad hint_Sleep
.quad hint_VirtualAlloc
.quad hint_VirtualFree
.quad hint_VirtualProtect
.quad hint_WaitForSingleObject
.quad hint_WriteFile
.quad 0
iat_start:
iat_AcquireSRWLockExclusive:
.quad hint_AcquireSRWLockExclusive
iat_CloseHandle:
.quad hint_CloseHandle
iat_CreateDirectoryW:
.quad hint_CreateDirectoryW
iat_CreateFileW:
.quad hint_CreateFileW
iat_CreateThread:
.quad hint_CreateThread
iat_DeleteFileW:
.quad hint_DeleteFileW
iat_DisableThreadLibraryCalls:
.quad hint_DisableThreadLibraryCalls
iat_FlushFileBuffers:
.quad hint_FlushFileBuffers
iat_FlushInstructionCache:
.quad hint_FlushInstructionCache
iat_GetCurrentProcess:
.quad hint_GetCurrentProcess
iat_GetCurrentProcessId:
.quad hint_GetCurrentProcessId
iat_GetFileAttributesW:
.quad hint_GetFileAttributesW
iat_GetFileSizeEx:
.quad hint_GetFileSizeEx
iat_GetLastError:
.quad hint_GetLastError
iat_GetLocalTime:
.quad hint_GetLocalTime
iat_GetModuleFileNameW:
.quad hint_GetModuleFileNameW
iat_GetModuleHandleExW:
.quad hint_GetModuleHandleExW
iat_GetModuleHandleW:
.quad hint_GetModuleHandleW
iat_GetProcAddress:
.quad hint_GetProcAddress
iat_GetTempPathW:
.quad hint_GetTempPathW
iat_LoadLibraryW:
.quad hint_LoadLibraryW
iat_MoveFileExW:
.quad hint_MoveFileExW
iat_ReadFile:
.quad hint_ReadFile
iat_ReleaseSRWLockExclusive:
.quad hint_ReleaseSRWLockExclusive
iat_RtlAddFunctionTable:
.quad hint_RtlAddFunctionTable
iat_RtlDeleteFunctionTable:
.quad hint_RtlDeleteFunctionTable
iat_Sleep:
.quad hint_Sleep
iat_VirtualAlloc:
.quad hint_VirtualAlloc
iat_VirtualFree:
.quad hint_VirtualFree
iat_VirtualProtect:
.quad hint_VirtualProtect
iat_WaitForSingleObject:
.quad hint_WaitForSingleObject
iat_WriteFile:
.quad hint_WriteFile
.quad 0
iat_end:
library_name:
.asciz "KERNEL32.dll"
.balign 2
hint_AcquireSRWLockExclusive:
.short 0
.asciz "AcquireSRWLockExclusive"
.balign 2
hint_CloseHandle:
.short 0
.asciz "CloseHandle"
.balign 2
hint_CreateDirectoryW:
.short 0
.asciz "CreateDirectoryW"
.balign 2
hint_CreateFileW:
.short 0
.asciz "CreateFileW"
.balign 2
hint_CreateThread:
.short 0
.asciz "CreateThread"
.balign 2
hint_DeleteFileW:
.short 0
.asciz "DeleteFileW"
.balign 2
hint_DisableThreadLibraryCalls:
.short 0
.asciz "DisableThreadLibraryCalls"
.balign 2
hint_FlushFileBuffers:
.short 0
.asciz "FlushFileBuffers"
.balign 2
hint_FlushInstructionCache:
.short 0
.asciz "FlushInstructionCache"
.balign 2
hint_GetCurrentProcess:
.short 0
.asciz "GetCurrentProcess"
.balign 2
hint_GetCurrentProcessId:
.short 0
.asciz "GetCurrentProcessId"
.balign 2
hint_GetFileAttributesW:
.short 0
.asciz "GetFileAttributesW"
.balign 2
hint_GetFileSizeEx:
.short 0
.asciz "GetFileSizeEx"
.balign 2
hint_GetLastError:
.short 0
.asciz "GetLastError"
.balign 2
hint_GetLocalTime:
.short 0
.asciz "GetLocalTime"
.balign 2
hint_GetModuleFileNameW:
.short 0
.asciz "GetModuleFileNameW"
.balign 2
hint_GetModuleHandleExW:
.short 0
.asciz "GetModuleHandleExW"
.balign 2
hint_GetModuleHandleW:
.short 0
.asciz "GetModuleHandleW"
.balign 2
hint_GetProcAddress:
.short 0
.asciz "GetProcAddress"
.balign 2
hint_GetTempPathW:
.short 0
.asciz "GetTempPathW"
.balign 2
hint_LoadLibraryW:
.short 0
.asciz "LoadLibraryW"
.balign 2
hint_MoveFileExW:
.short 0
.asciz "MoveFileExW"
.balign 2
hint_ReadFile:
.short 0
.asciz "ReadFile"
.balign 2
hint_ReleaseSRWLockExclusive:
.short 0
.asciz "ReleaseSRWLockExclusive"
.balign 2
hint_RtlAddFunctionTable:
.short 0
.asciz "RtlAddFunctionTable"
.balign 2
hint_RtlDeleteFunctionTable:
.short 0
.asciz "RtlDeleteFunctionTable"
.balign 2
hint_Sleep:
.short 0
.asciz "Sleep"
.balign 2
hint_VirtualAlloc:
.short 0
.asciz "VirtualAlloc"
.balign 2
hint_VirtualFree:
.short 0
.asciz "VirtualFree"
.balign 2
hint_VirtualProtect:
.short 0
.asciz "VirtualProtect"
.balign 2
hint_WaitForSingleObject:
.short 0
.asciz "WaitForSingleObject"
.balign 2
hint_WriteFile:
.short 0
.asciz "WriteFile"
.section .rodata.payload,"a"
.balign 16
.globl payload_begin,payload_end
payload_begin:
.incbin "payload.bin"
payload_end:
.balign 16
.globl backend_begin,backend_end
backend_begin:
.incbin "backend/MapBlips.asi"
backend_end:
