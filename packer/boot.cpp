// boot.cpp - Einsprung der fertigen EXE: entpackt stub.cpp in den Speicher und springt hinein.
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long long u64;
#include "boot.h"
extern "C" int _fltused = 0;
struct BootPar { u32 entry, len; u64 iat, src; };   // entry traegt bis zum Packen die Magie
extern "C" volatile BootPar bp = { 0x544F4F42, 1, 1, 1 };
typedef u8 *(__stdcall *FAlloc)(void *, u64, u32, u32); typedef int (__stdcall *FProt)(void *, u64, u32, u32 *);
extern "C" void start() {
    void **iat = (void **)bp.iat; const u8 *src = (const u8 *)bp.src;
    u8 *m = ((FAlloc)iat[2])(0, 9 << 20, 0x3000, 4), *d = m + 16; float *s[4];
    u32 x1 = 0, x2 = ~0u, x = 0, n = bp.len, c = 1;
    for (int i = 0; i < 4; i++) x = x << 8 | *src++;
    do {
        u32 xm = x1 + (u32)(((u64)(x2 - x1) * bootPredict((float *)(m + 65536), d, c, s)) >> 16), y = x <= xm;
        if (y) x2 = xm; else x1 = xm + 1;
        while (!((x1 ^ x2) >> 24)) { x1 <<= 8; x2 = x2 << 8 | 255; x = x << 8 | *src++; }
        bootUpdate(s, y); c = c * 2 + y;
        if (c > 255) *d++ = (u8)c, c = 1, n--;
    } while (n);
    ((FProt)iat[3])(m, 65536, 0x20, (u32 *)(m + 65536));
    ((void (*)())(m + 16 + bp.entry))();
}
