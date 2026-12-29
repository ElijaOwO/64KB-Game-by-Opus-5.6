// boot.h - erste Stufe: winziges Modell (Ordnung 0, 1, 2 und "vorletztes Byte"), entpackt nur den Entpacker selbst.
// Gemeinsam genutzt von pack.cpp (Kodierer) und boot.cpp (Dekodierer); nur IEEE-Grundrechenarten und Wurzeln.
#pragma once
#include <emmintrin.h>
static __forceinline float bootSqrt(float x) { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }
static __forceinline u32 bootPredict(float *t, const u8 *b, u32 c, float **s) {     // liefert P(1) * 65536
    float a = 1; u32 w = *(const u32 *)(b - 4);
    for (int i = 0; i < 4; i++) {
        static const u32 m[4] = { 0, 0xFF000000, 0xFFFF0000, 0x00FF0000 };
        float *q = s[i] = t + (((w & m[i]) + c + i * 512) * 0x9E3779B1u >> 12) * 2;
        a *= (q[1] + .6f) / (q[0] + .6f);
    }
    a = bootSqrt(bootSqrt(a)); a *= bootSqrt(a);                                    // Chancen hoch 0,375
    return (u32)(int)(a / (a + 1) * 65535.f) | 1;
}
static __forceinline void bootUpdate(float **s, u32 y) { for (int i = 0; i < 4; i++) { s[i][y] += 1; s[i][y ^ 1] *= .6f; } }
