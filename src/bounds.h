#define BOUND(site, old, reg, size, cond, taken, next) \
    extern void check_##site(void); \
    add_rel(0x##site, old, 0xe9, check_##site, "wide count comparison");
#define INDEX(site, old, reg, src, next) BOUND(site, old, reg, 0, 0, 0, next)
#include "branches.inc"
#undef INDEX
#undef BOUND
