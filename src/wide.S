#include "size.h"
.intel_syntax noprefix
.text
#define BOUND(site, old, reg, size, cond, taken, next) \
    .globl _check_##site ; _check_##site: ; \
    cmp reg, size ; cond 1f ; push next ; ret ; 1: push taken ; ret
#define INDEX(site, old, reg, src, next) \
    .globl _check_##site ; _check_##site: ; \
    lea reg,[src-SENTIENTS] ; imul reg,reg,52 ; push next ; ret
#include "branches.inc"

# Cross one stack guard page at a time when growing the large target lists.
.macro reserve bytes,next,unit=20
    sub esp,4096
    test byte ptr [esp],0
    sub esp,(\bytes+(SENTIENTS-72)*\unit-4096)
    push \next
    ret
.endm
#ifdef XXL
.globl _target_a
_target_a:
    reserve 0x3a0,0x40a096,12
.globl _target_b
_target_b:
    reserve 0x3a4,0x6566e6,12
#endif
.globl _target_c
_target_c:
    reserve 0x5c4,0x67cb4b
.globl _target_d
_target_d:
    reserve 0x5d0,0x6e0a66
