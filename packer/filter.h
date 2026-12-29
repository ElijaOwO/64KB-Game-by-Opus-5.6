// filter.h - macht relative x64-Adressen (call/jmp/jcc/RIP-relativ) absolut, damit gleiche Ziele gleich aussehen.
#pragma once
__forceinline static void filterCode(u8 *b, u32 n, int dec) {
    u32 prev = 0;
    for (u32 i = 0; i + 5 < n;) {
        u32 c = b[i];
        int hit = (c & 0xFE) == 0xE8 || (prev == 0x0F && (c & 0xF0) == 0x80);
        if ((c & 0xC7) == 5) hit |= (prev >= 0x80 && prev <= 0x8D) || (prev & 0xFE) == 0xC6 || (prev & 0xF7) == 0xF7 ||
            (prev & 0xF6) == 0x10 || (prev & 0xF0) == 0x50 || (prev & 0xF8) == 0x28 || (prev & 0xC6) == 2 || (prev & 0xEF) == 0x6F || (prev&0xEF)==0x6E;
        prev = c; i++;
        if (hit) {
            u32 v;
            if (dec) {
                v = b[i] << 24 | b[i + 1] << 16 | b[i + 2] << 8 | b[i + 3];
                v -= i + 4;
                b[i] = (u8)v; b[i + 1] = (u8)(v >> 8); b[i + 2] = (u8)(v >> 16); b[i + 3] = (u8)(v >> 24);
            } else {
                v = b[i] | b[i + 1] << 8 | b[i + 2] << 16 | b[i + 3] << 24;
                v += i + 4;
                b[i] = (u8)(v >> 24); b[i + 1] = (u8)(v >> 16); b[i + 2] = (u8)(v >> 8); b[i + 3] = (u8)v;
            }
            i += 4; prev = 0;
        }
    }
}
