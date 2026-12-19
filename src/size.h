#ifdef COMPACT
#define N 64
#define BITS 6
#define STRIDE 0x2720
#define PREFIX_BYTES 0
#elif defined(XL)
#ifdef XXL
#define N 384
#define BITS 9
#define SENTIENTS 400
#else
#define N 224
#define BITS 8
#define SENTIENTS 240
#endif
#define STRIDE 0x8000
#define PREFIX_BYTES 0x58e0
#else
#define N 112
#define BITS 7
#define STRIDE 0x4000
#define PREFIX_BYTES 0x18e0
#define SENTIENTS 120
#endif
