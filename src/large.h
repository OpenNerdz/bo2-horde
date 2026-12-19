/* r5369 x86. A sentient is the record used for targeting. Each actor
 * has a separate 52-byte memory of each potential target. The original
 * inline array ends before other live actor fields, so move that array to
 * the space BEFORE each actor. Keep all other field offsets unchanged. */
static uint8_t sentients[SENTIENTS * 140] __attribute__((aligned(64)));
static uint16_t handles[SENTIENTS];
enum { LINK_COUNT=8192 };
static uint8_t links[LINK_COUNT*8] __attribute__((aligned(64)));
#define MEMORY_BASE (-SENTIENTS*52-16)
_Static_assert(PREFIX_BYTES + MEMORY_BASE >= 0, "actor prefix too small");
_Static_assert(MEMORY_BASE + SENTIENTS*52 <= 0, "memory overlaps actor");
_Static_assert(PREFIX_BYTES+0x2720 == STRIDE, "stride");
_Static_assert(N%4==0 && N<=(1<<BITS) && N/4<=127, "loop immediates");

static void remap(uint32_t addr, uint32_t old, uint32_t replacement, const char *name)
{
    char hex[9];
    snprintf(hex, sizeof hex,"%08x",__builtin_bswap32(old));
    add_imm32(addr,hex,0,replacement,name);
}
#define EACH(list) for (unsigned i=0; i<sizeof(list)/sizeof((list)[0]); i++)
static void expand_ai(void)
{
    extern void horde_neighbor(void);
    add_rel(0x90aeba,"8944953cff855c010000",0xe9,horde_neighbor,"local steering capacity");
#ifdef XXL
    // A single clear on Buried can queue more than 256 client callbacks.
    // One local client, 24 bytes per event, then a 32-bit pending count.
    enum { QUEUE_BITS=11, EVENTS=1<<QUEUE_BITS, EVENT_BYTES=24*EVENTS };
    static uint8_t queue[EVENT_BYTES+4] __attribute__((aligned(64)));
    remap(0x5cc6a7,0x1115888,(uintptr_t)queue,"clientfield binding");
    remap(0x5ccb8c,0x1115888,(uintptr_t)queue,"clientfield initialization");
    remap(0x5ccb85,0x1804,sizeof queue,"clientfield initial size");
    remap(0x41af3b,0x1804,sizeof queue,"clientfield reset size");
    static const uint32_t queues[]={
        0x4d0b6d,0x4d0b85,0x4d0da4,0x4d0dc5,0x5df729,
        0x5df758,0x5df765,0x6e1ee9,0x6e1f12,0x6e1f1f};
    EACH(queues) remap(queues[i],0x1800,EVENT_BYTES,"clientfield queue");
    remap(0x5df72d,256,EVENTS,"clientfield limit A");
    remap(0x6e1eed,256,EVENTS,"clientfield limit B");
    add_imm8(0x5df75c,"c1e008",2,QUEUE_BITS,"clientfield stride A");
    add_imm8(0x6e1f16,"c1e008",2,QUEUE_BITS,"clientfield stride B");
    // Parent IDs are unsigned 16-bit. Grow both parallel record arrays,
    // the two auxiliary allocations and the initialization loop together.
    const uint32_t parents=0xe000;
    remap(0x49e86a,0x40000,8*parents,"parent variables");
    remap(0x49e889,0x40000,8*parents,"parent links");
    remap(0x49e909,0x10000,2*parents,"parent auxiliary table A");
    remap(0x49e92a,0x10000,2*parents,"parent auxiliary table B");
    remap(0x8f18a1,0x8000,parents,"parent initialization");
    // Array keys encode object IDs above the string range. Keep the VM's
    // thread wait key, the key decoders and valid integer interval disjoint.
    static const uint32_t key_end[]={
        0x4270c7,0x43ab73,0x43abd3,0x4d6deb,0x50eb45,0x5dec78,
        0x8f13c2,0x8f1b03,0x8f1cc9,0x8f2258,0x8f22ca,
        0x4c8be1,0x5c988a,0x5c9976,0x6159ad,0x615a23,0x8f3513,0x8f3590,
        0x8f3698,0x8f396d,0x8f3ac2,0x8f5da3,0x8f6224};
    EACH(key_end) remap(key_end[i],0x18000,0x10000+parents,"object key boundary");
    static const uint32_t bias[]={0x549cf5,0x6ca9d2,0x8f20a7,0x8f21ac};
    static const uint32_t bound[]={0x549cfa,0x6ca9d8,0x8f20ac,0x8f21b2};
    EACH(bias) remap(bias[i],0x7e8000,0x7f0000-parents,"integer key bias");
    EACH(bound) remap(bound[i],0xfe7fff,0xfeffff-parents,"integer key range");
#endif
    // Two target selection passes sort 12-byte candidates. Another two
    // keep 20-byte entries. Grow each local buffer and its argument offsets.
    const uint32_t small = (SENTIENTS-72)*12;
    const uint32_t big = (SENTIENTS-72)*20;
#ifdef XXL
    extern void target_a(void), target_b(void);
    add_rel(0x40a090,"81eca0030000",0xe9,target_a,"AI target list A");
    add_rel(0x6566e0,"81eca4030000",0xe9,target_b,"AI target list B");
#else
    remap(0x40a092,0x3a0,0x3a0+small,"AI target list A");
    remap(0x6566e2,0x3a4,0x3a4+small,"AI target list B");
#endif
    remap(0x40a378,0x3a0,0x3a0+small,"AI target list A release");
    remap(0x6566ec,0x3b4,0x3b4+small,"AI target list B argument");
    remap(0x6569f1,0x3a4,0x3a4+small,"AI target list B release");
#ifdef XL
    extern void target_c(void), target_d(void);
    add_rel(0x67cb45,"81ecc4050000",0xe9,target_c,"AI target list C");
    add_rel(0x6e0a60,"81ecd0050000",0xe9,target_d,"AI target list D");
#else
    remap(0x67cb47,0x5c4,0x5c4+big,"AI target list C");
    remap(0x6e0a62,0x5d0,0x5d0+big,"AI target list D");
#endif
    remap(0x67cb56,0x5d4,0x5d4+big,"AI target list C argument");
    static const uint32_t args[]={0x67cf33,0x67cf66,0x67cf8c,0x67cfc9};
    EACH(args) remap(args[i],0x5d8,0x5d8+big,"AI target list C argument");
    static const uint32_t clear_c[]={0x67cc54,0x67cc83,0x67d035};
    static const uint32_t clear_d[]={0x6e0b42,0x6e0b6d,0x6e0f92};
    EACH(clear_c) remap(clear_c[i],0x5c4,0x5c4+big,"AI target list C release");
    EACH(clear_d) remap(clear_d[i],0x5d0,0x5d0+big,"AI target list D release");

    // Change pointer arithmetic, preserving object size for the allocator's memset.
    static const uint32_t step[] = {
        0x40a6ee,0x40b7b0,0x41d73a,0x42b60e,0x444413,0x44cd60,0x46eb78,0x46eb88,
        0x4a8cd1,0x4a8ce1,0x4a8d97,0x4a8db9,0x4a8dc6,0x4a8dfb,0x4a8e0b,
        0x4a8ee3,0x4a8f09,0x4a8f16,0x4a8f5f,0x4a8fd7,0x4a9075,0x4a9099,
        0x4a90a6,0x4ade4c,0x4aee25,0x530741,0x53fd8d,0x54fd13,0x5701a6,
        0x584403,0x60f8cd,0x61595b,0x61597a,0x61598b,0x644dc8,0x662523,
        0x662538,0x66257e,0x662897,0x67ee8f,0x6ab45a,0x6ce789,0x6ce79a,
        0x6d5edb,0x83a512,0x83b262,0x86945b,0x8fa96e,0x92dffd
    };
    EACH(step) remap(step[i],0x2720,STRIDE,"actor stride");
    remap(0x42b615,-0x2720,-STRIDE,"one-based actor handle");
    remap(0x4443eb,0x4e40,2*STRIDE,"free scan base");
    remap(0x4443f9,-0x4e40,-2*STRIDE,"free scan A");
    remap(0x444403,-0x2720,-STRIDE,"free scan B");
    remap(0x44441d,0x9c80,4*STRIDE,"free scan step");
    // Lag history has room for the first 32 only. Preserve its count.
    static const uint32_t history[]={0x40a6f7,0x5701af,0x869462};
    EACH(history) remap(history[i],32*0x2720,32*STRIDE,"history bound");
    for(int j=1;j<=7;j++) {
        uint32_t a=0x52d97c+(j-1)*0x66;
        remap(a,j*0x2720,j*STRIDE,"history flag");
        remap(a+15,j*0x2720,j*STRIDE,"history test");
        remap(a+23,j*0x2720+4,j*STRIDE+4,"history entity");
    }
    remap(0x52dc4c,8*0x2720,8*STRIDE,"history step");

    // Signed high multiply + dividend, then SAR 13. With -2^31 this
    // divides a nonnegative pointer difference by the new 2^14 stride.
    static const uint32_t divide[]={0x43c3d6,0x45549b,0x4a8d7a,0x4a8ec6,
        0x4a9058,0x4d4d31,0x50094b,0x5a4f16,0x5fa83a,0x61593e,0x6d621a,
        0x6db14f,0x83814b,0x8f91ea};
    EACH(divide) remap(divide[i],0xd161543f,0x80000000,"actor index");
#ifdef XL
    // The 32 KiB stride needs one more shift after the high multiply.
    EACH(divide) {
        uint32_t a = divide[i];
        int extra = (a==0x43c3d6 || a==0x4d4d31 || a==0x5fa83a || a==0x6d621a) ? 3 : 0;
        add_imm8(a+8+extra,"c1fa0d",2,14,"actor index shift");
    }
#endif

    static const uint32_t refs[]={0x4ddc9e,0x4ddce2,0x4ff626,0x4ff661,0x5d22d8,
        0x5f4596,0x671f68,0x671f9d,0x671fe9,0x67cf81,0x67cfa7,0x67ee34,
        0x6e0ecc,0x6e0eed,0x90a4cf};
    EACH(refs) remap(refs[i],0x2330358,(uintptr_t)sentients,"sentient base");
    // Handle 0 is null. The other handles use indices starting at 1.
    static const uint32_t one[]={0x4ff619,0x53e4ba,0x53e585,0x59d9dc,0x5caff5,
        0x5d22f3,0x671fb2,0x671ffe,0x6fa295,0x8381e4,0x8fb7f2};
    EACH(one) remap(one[i],0x23302cc,(uintptr_t)sentients-140,"indexed sentient");
    remap(0x59d9c7,0x23302d0,(uintptr_t)sentients-136,"team check");
    remap(0x59da61,0x23302d0,(uintptr_t)sentients-136,"team check");
    remap(0x59d9d3,0x2330330,(uintptr_t)sentients-40,"target field");
    static const uint32_t heads[]={0x4ff642,0x4ff67c,0x5f45b0,0x61ad58};
    EACH(heads) remap(heads[i],0x21861f0,(uintptr_t)handles,"sentient handle list heads");
    remap(0x61ad51,144,sizeof handles,"clear handles");
    // Entities and sentients share this list of references, including
    // transient links created during simultaneous deaths.
    static const uint32_t link_addr[]={0x81c213,0x81c28c,0x81c2ee};
    static const uint32_t link_next[]={0x6e4e77,0x81c221,0x81c23c,0x81c260,0x81c27d,
        0x81c294,0x81c2a7,0x81c2de,0x81c2fd,0x81c304,0x81c314,0x81c32e};
    static const uint32_t link_prev[]={0x81c22d,0x81c275,0x81c285,0x81c30c,0x81c31f,0x81c336};
    EACH(link_addr) remap(link_addr[i],0x2186280,(uintptr_t)links,"entity reference");
    EACH(link_next) remap(link_next[i],0x2186284,(uintptr_t)links+4,"next reference");
    EACH(link_prev) remap(link_prev[i],0x2186286,(uintptr_t)links+6,"previous reference");
    remap(0x6e4e7d,1024,LINK_COUNT,"entity link count");
    remap(0x6e4e93,0x218827c,(uintptr_t)links+sizeof links-4,"last link");
#ifndef XL
    static const uint32_t counts[]={0x40aaa2,0x42b623,0x42b65f,0x53fe8f,
        0x53fece,0x53ff00,0x58c4e0,0x6bf294,0x6bf2c3,0x8381aa,0x83a596,0x83a291};
    EACH(counts) add_imm8(counts[i],"48",0,SENTIENTS,"sentient slots");
#else
    add_imm32(0x83a290,"bf48000000",1,SENTIENTS,"sentient memory slots");
#endif
    static const uint32_t spans[]={0x58dc43,0x67ef1f,0x4e0b33,0x90b981,0x90ba01};
    EACH(spans) remap(spans[i],72*140,sizeof sentients,"sentient bound");

    static const struct { uint32_t a,offset; } memory[]={
        {0x40a2cb,0},{0x463f96,0},{0x4b63dd,0},{0x4f2e5d,0},{0x5a1cb0,0},
        {0x5a7ab7,0},{0x5cead1,0},{0x60c057,0},{0x615512,0},{0x6a6357,0},
        {0x6a7c95,0},{0x6a7c9d,0},{0x83a28c,0},{0x8fe557,0},{0x90c0d7,0},
        {0x90c34a,0},{0x40a1dc,4},{0x466464,12},{0x5e5e58,12},{0x8fe2c8,12},
        {0x8fe3f5,12},{0x466472,16},{0x466479,16},{0x46646b,20},{0x4a5c24,20},
        {0x466480,28},{0x466487,28},{0x4e0a39,28},{0x4fb5d4,28},{0x4fb606,28},
        {0x46648e,32},{0x466495,32},{0x4fb5e1,32},{0x46649c,36},{0x4664a3,36},
        {0x4fb5ee,36},{0x4664aa,40},{0x4664b1,40}
    };
    EACH(memory) remap(memory[i].a,0xc88+memory[i].offset,MEMORY_BASE+memory[i].offset,"target memory");
#ifndef XL
    static const uint32_t biased[]={0x46644e,0x65994d,0x908230};
    EACH(biased) add_imm8(biased[i],"3e",0,(uint8_t)((MEMORY_BASE+16)/52),"target memory index");
#endif
}
#undef EACH
