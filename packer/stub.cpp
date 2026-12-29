// stub.cpp - der Entpacker, der in der fertigen EXE steckt.
// Ablauf: Modell anlegen -> Abbild dekodieren -> Sprungfilter umkehren -> Importe aufloesen -> Spiel starten.
#include "cm.h"
#include "filter.h"
extern "C" int _fltused = 0;
extern "C" Params params = { 0x4B434150, 0x34364B21 };
extern "C" void *__cdecl memset(void *, int, size_t);
#pragma function(memset)
extern "C" void *memset(void *d, int c, size_t n) { u8 *p = (u8 *)d; while (n--) *p++ = (u8)c; return d; }

typedef void *(__stdcall *FLoad)(const char *);
typedef void *(__stdcall *FProc)(void *, const char *);
typedef void *(__stdcall *FAlloc)(void *, size_t, u32, u32);
typedef int (__stdcall *FProt)(void *, size_t, u32, u32 *);
typedef int (__stdcall *FFree)(void *, size_t, u32);

extern "C" void start() {
    void **iat = (void **)params.iat;
    u8 *dst = (u8 *)params.dst;
    const u8 *src = (const u8 *)params.src;
    CM *cm = (CM *)((FAlloc)iat[2])(0, sizeof(CM), 0x3000, 4);
    cm->init(&params, dst);
    u32 x1 = 0, x2 = ~0u, x = 0;
    for (int i = 0; i < 4; i++) x = x << 8 | *src++;
    while (cm->pos < params.segEnd[1]) {
        u32 p = (u32)(cm->predict() * 65536.f);
        if (p < 1) p = 1;
        if (p > 65535) p = 65535;
        u32 xm = x1 + (u32)(((u64)(x2 - x1) * p) >> 16);
        u32 y = x <= xm;
        if (y) x2 = xm; else x1 = xm + 1;
        while (!((x1 ^ x2) >> 24)) { x1 <<= 8; x2 = x2 << 8 | 255; x = x << 8 | *src++; }
        cm->update(y);
    }
    ((FFree)iat[4])(cm, 0, 0x8000);
    filterCode(dst, params.codeEnd, 1);
    // Importliste: { u32 iatOfs, "dll\0", "func\0"..., "\0" } ... { 0 }
    u8 *s = dst + params.importOfs;
    while (u32 ofs = *(u32 *)s) {
        void **t = (void **)(dst + ofs);
        s += 4;
        void *h = ((FLoad)iat[0])((char *)s);
        while (*s++);
        while (*s) { *t++ = ((FProc)iat[1])(h, (char *)s); while (*s++); }
        s++;
    }
    u32 old;
    ((FProt)iat[3])(dst, params.textSize, 0x20, &old);
    ((void (*)())(dst + params.entryOfs))();
}
