#include "size.h"
# Code caves for the BO2 ZM expanded plugin (Plutonium T6 r5369 build addresses).
# The new tables live in the plugin's .bss (see maxactors.c).
        .intel_syntax noprefix
        .set CG_PTR,      0x1113f9c         # cg_t* of local client 0
        .set LEVEL_BGS,   0x231d370         # server bgs_t
        .set CG_BGS,      0x699c8           # cg_t.bgs
        .text

# cave1: CL_GetSnapshot actor copy. Replaces "add dword [esp+0x10],0x64" at 0x4c3726.
# eax = i (before inc). When the 32-slot array is full, continue in the ext buffer
# of whichever of the two cg snapshot buffers this is.
        .globl _zm_cave1
_zm_cave1:
        add     dword ptr [esp+0x14], 0x64
        cmp     eax, 31
        jne     1f
        push    ecx
        mov     ecx, [esp+0x28]                 # snapshot (caller's [esp+0x20])
        sub     ecx, dword ptr ds:[CG_PTR]
        cmp     ecx, 0x24000
        mov     ecx, OFFSET _g_ext0
        jb      2f
        mov     ecx, OFFSET _g_ext1
2:      mov     [esp+0x18], ecx                 # caller's [esp+0x10] = dest
        pop     ecx
1:      ret

# cave2: cgame actor loop A. Replaces "add dword [esp+0x18],0x64" at 0x54210d.
# eax = i, ecx = snapshot. The pointer runs at actor+0x3c.
        .globl _zm_cave2
_zm_cave2:
        add     dword ptr [esp+0x1c], 0x64
        cmp     eax, 31
        jne     1f
        push    ecx
        sub     ecx, dword ptr ds:[CG_PTR]
        cmp     ecx, 0x24000
        mov     ecx, OFFSET _g_ext0+0x3c
        jb      2f
        mov     ecx, OFFSET _g_ext1+0x3c
2:      mov     [esp+0x20], ecx                 # caller's [esp+0x18]
        pop     ecx
1:      ret

# cave3: cgame actor loop B. Replaces "add dword [esp+0x10],0x64" at 0x542c30.
# edi = i, ebx = snapshot. The pointer runs at actor+4.
        .globl _zm_cave3
_zm_cave3:
        add     dword ptr [esp+0x14], 0x64
        cmp     edi, 31
        jne     1f
        push    ecx
        mov     ecx, ebx
        sub     ecx, dword ptr ds:[CG_PTR]
        cmp     ecx, 0x24000
        mov     ecx, OFFSET _g_ext0+4
        jb      2f
        mov     ecx, OFFSET _g_ext1+4
2:      mov     [esp+0x18], ecx                 # caller's [esp+0x10]
        pop     ecx
1:      ret

# cave4: tail of the BG actorInfo accessor (jumped to from 0x5c4219).
# eax = index*0x4f4, ecx = bgs (non-zero).
        .globl _zm_cave4
_zm_cave4:
        cmp     ecx, LEVEL_BGS
        jne     1f
        lea     eax, [eax+_g_sv_ainfo]
        ret
1:      push    edx
        mov     edx, dword ptr ds:[CG_PTR]
        add     edx, CG_BGS
        cmp     ecx, edx
        pop     edx
        jne     2f
        lea     eax, [eax+_g_cg_ainfo]
        ret
2:      lea     eax, [eax+ecx+0x9128]
        ret

# cave5: cg init, just before the per-actor anim trees are allocated
# (replaces "add esi,0x72fe0" at 0x7aa526). Clear the moved client table and the
# snapshot ext buffers, mark every actor's sound handle unused, esi = &table[0].tree
        .globl _zm_cave5
_zm_cave5:
        push    eax
        push    ecx
        push    edi
        xor     eax, eax
        mov     edi, OFFSET _g_cg_ainfo
        mov     ecx, (N*0x4f4)/4
        rep stosd
        mov     edi, OFFSET _g_ext0
        mov     ecx, ((N-32)*100)/4
        rep stosd
        mov     edi, OFFSET _g_ext1
        mov     ecx, ((N-32)*100)/4
        rep stosd
        mov     edi, OFFSET _g_cg_ainfo+0x3ac
        mov     ecx, N
3:      mov     dword ptr [edi], -1
        add     edi, 0x4f4
        dec     ecx
        jnz     3b
        pop     edi
        pop     ecx
        pop     eax
        mov     esi, OFFSET _g_cg_ainfo+0x4f0
        ret

# cave6: actor entity allocation (replaces the body of the wrapper at 0x4d83c0,
# which asks G_SpawnStaticEntity for one of the 32 reserved entities 22..53 and
# errors out when they are all used). Use the reserved range while it has room,
# otherwise take a normal entity from G_Spawn.
        .set GENTITIES,   0x2338784         # level.gentities
        .set GENT_SIZE,   0x31c
        .set GENT_INUSE,  0xfb
        .set SPAWN_STATIC, 0x85d490
        .set G_SPAWN,     0x54fcc0
        .set STR_ACTOR,   0xc2e750
        .globl _zm_cave6
_zm_cave6:
        mov     ecx, dword ptr ds:[GENTITIES]
        add     ecx, 22*GENT_SIZE+GENT_INUSE
        mov     edx, 32
1:      cmp     byte ptr [ecx], 0
        je      2f
        add     ecx, GENT_SIZE
        dec     edx
        jnz     1b
        mov     eax, G_SPAWN
        jmp     eax                             # tail call, returns the entity
2:      push    STR_ACTOR
        mov     edx, 32
        mov     ecx, 22
        mov     eax, SPAWN_STATIC
        call    eax
        add     esp, 4
        ret

# Local steering only has space for 72 nearby entity numbers. The AI
# still considers other threats, but only stores this many neighbors.
#ifndef COMPACT
        .globl _horde_neighbor
_horde_neighbor:
        cmp edx,72
        jae 1f
        mov [ebp+edx*4+0x3c],eax
        inc dword ptr [ebp+0x15c]
1:      push 0x90aec4
        ret
#endif
