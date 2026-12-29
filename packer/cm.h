// cm.h - Context-Mixing-Modell, identisch in Packer (pack.cpp) und Entpacker (stub.cpp).
// Bitweise Vorhersage: viele Kontexte -> adaptive Zaehler -> logistischer Mixer -> APM.
// Rechnet nur mit + - * / auf SSE-Floats, daher auf jeder x64-CPU bitgenau reproduzierbar.
#pragma once
#include <emmintrin.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;

enum { MAXC = 20, NIN = 48, HBITS = 21, MBITS = 18, NSET = 5 };

#ifdef STUB
#define SMALL __declspec(noinline)
#else
#define SMALL __forceinline
#endif

struct Params {            // wird vom Packer in den Stub geschrieben
    u32 magic0, magic1;
    u32 segEnd[2];         // Ende Segment 0 (Code) und 1 (Daten/Text)
    u32 nctx;
    u32 limit;             // Zaehler-Obergrenze
    float lr;              // Lernrate
    u32 codeEnd;           // Bereich fuer den x64-Sprungfilter
    u32 importOfs;         // Importliste im entpackten Abbild
    u32 entryOfs;
    u16 mask[2][MAXC];     // Kontextmasken: Bit k = Byte an Abstand k+1, 0x100 = Wort, 0x200 = Position&3, 0x400 = Opcode-artig
    u64 dst, iat, src;
    u32 textSize, imgSize;
};

struct CM {
    // kleine Felder zuerst: kurze Offsets halten den Entpacker klein
    u8 *buf; const Params *P;
    u32 c0, bit, seg, pos, mptr, mlen, mexp, word, pword, nc, ai[2], set[NSET];
    u32 xs, xr, xop, xm, xp;                   // x64-Zerleger: Zustand, Restbytes, Opcode, ModRM, Vorgaenger
    float pf, pm, dot[8];
    u32 ch[MAXC]; u32 *slot[MAXC];
    __m128 in[NIN / 4];
    u32 mmap[2][64];
    float st[4096];
    float w2[2][256][8];
    u16 apm[2][65536][33];
    __m128 w[NSET][2048][NIN / 4];
    u32 mt[1 << MBITS];
    u32 ht[(1 << HBITS) * 16]; u32 hf[(1 << HBITS) * 16];

    SMALL static float squash(float x) {
        // e^x = (1+x/4096)^4096
        if (x > 12.f) x = 12.f;
        if (x < -12.f) x = -12.f;
        float y = 1.f + x * (1.f / 4096);
        for (int i = 0; i < 12; i++) y *= y;
        return y / (1.f + y);
    }

    SMALL void lookup() {      // zu Beginn jedes Nibbles: 64-Byte-Zeile je Kontext suchen
        for (u32 i = 0; i < nc; i++) {
            u32 h = (ch[i] + c0 * 0x2F0B4C47u) * 0x9E3779B1u;
            h ^= h >> 15; h *= 0x85EBCA77u;
            u32 chk = (h << HBITS) | 1;
            u32 *a = ht + (u64)(h >> (32 - HBITS)) * 16;
            chk ^= ch[i] & 0xFFFF0; chk |= 1;
            if (a[0] != chk) {
                u32 *b = ht + ((a - ht) ^ 16);
                if (b[0] == chk) a = b;
                else {
                    if ((a[1] & 1023) > (b[1] & 1023)) a = b;
                    for (int k = 1; k < 16; k++) a[k] = 1u << 31, hf[a - ht + k] = 1u << 31;
                    a[0] = chk;
                }
            }
            slot[i] = a;
        }
    }

    SMALL void byteCtx() {     // neue Kontext-Hashes nach jedem Byte
        seg = pos >= P->segEnd[0];
        const u16 *m = P->mask[seg];
        for (u32 i = 0; i < nc; i++) {
            u32 k = m[i], h = i * 0x3D4D51CBu + seg;
            for (u32 j = 0; j < 8; j++)
                if (k >> j & 1) h = (h + (pos > j ? buf[pos - 1 - j] : 0) + 1) * 0x2C1B3C6Du, h ^= h >> 13;
            if (k & 0x100) h = (h + word) * 0x297A2D39u;
            if (k & 0x200) h = (h + (seg ? pos & 3 : xs * 8 + xr) + 1) * 0x297A2D39u;
            if (k & 0x400) h = (h + pword) * 0x1B873593u;
            ch[i] = h;
        }
        // Match-Modell
        if (mlen && buf[mptr] == buf[pos - 1]) { mptr++; if (mlen < 63) mlen++; } else mlen = 0;
        if (pos >= 5) {
            u32 h = 0;
            for (u32 j = 1; j <= 5; j++) h = (h + buf[pos - j] + 1) * 0x2F0B4C47u;
            h >>= 32 - MBITS;
            if (!mlen) {
                mptr = mt[h];
                if (mptr) while (mlen < 40 && mptr > mlen && buf[mptr - 1 - mlen] == buf[pos - 1 - mlen]) mlen++;
            }
            mt[h] = pos;
        }
        c0 = 1; bit = 0;
    }

    // verfolgt die Befehlsstruktur: 0 = Opcode, 1 = nach 0F, 2 = nach 0F38/0F3A, 3 = ModRM, 4 = SIB, 5 = Operandbytes
    SMALL void x64(u32 c) {
        u32 imm = 0;
        if (xs == 5) { if (!--xr) xs = 0; }
        else if (xs == 4) { if (xm < 64 && (c & 7) == 5) xr += 4; xs = xr ? 5 : 0; }
        else if (xs == 3) {
            xm = c; u32 rm = c & 7;
            if ((xop & 0x3FE) == 0xF6 && (c & 0x30)) xr = 0;              // F6/F7: Direktwert nur bei TEST
            if (c < 0xC0) { if (c >= 0x80 || (c < 64 && rm == 5)) xr += 4; else if (c >= 64) xr++; if (rm == 4) { xs = 4; return; } }
            xs = xr ? 5 : 0;
        } else {
            u32 mod = 0;
            if (!xs) {
                if (c == 0x0F) { xs = 1; return; }
                if ((c & 0xF0) == 0x40 || c == 0x66 || (c & 0xFE) == 0xF2) return;
                mod = (c < 64 && (c & 4) == 0) || (c & 0xF0) == 0x80 || (c & 0xFC) == 0xD0 || (c & 0xF6) == 0xF6 || (c & 0xFE) == 0xC0 || (c & 0xFE) == 0xC6 || (c & 0xFD) == 0x69 || c == 0x63;
                if ((c < 64 && (c & 7) == 4) || (c & 0xF0) == 0x70 || (c & 0xFD) == 0x80 || c == 0x83 || (c & 0xFE) == 0xC0 || c == 0xC6 || c == 0xF6 || c == 0xEB || c == 0xA8 || (c & 0xFE) == 0x6A || (c & 0xF8) == 0xB0) imm = 1;
                if ((c < 64 && (c & 7) == 5) || (c & 0xFE) == 0x68 || c == 0x81 || c == 0xC7 || c == 0xF7 || (c & 0xFE) == 0xE8 || c == 0xA9 || (c & 0xF8) == 0xB8) imm = 4;
            } else if (xs == 1) {
                if ((c & 0xFD) == 0x38) { xs = 2; xop = c; return; }
                mod = (c & 0xF0) != 0x80 && c != 0x0B && c != 5; if (!mod && c >= 0x80) imm = 4;
                if ((c & 0xFC) == 0x70 || c == 0xC2 || c == 0xC6 || c == 0xBA) imm = 1;
                c += 256;
            } else { mod = 1; imm = xop == 0x3A; c += 512; }
            xp = xop; xop = c; xm = 0; xr = imm; xs = mod ? 3 : imm ? 5 : 0;
        }
    }

    void init(const Params *p, u8 *b) {
        P = p; buf = b; nc = p->nctx;
        // stretch(p) = ln(p/(1-p)) numerisch integriert
        float s = 0;
        for (int i = 0; i < 2048; i++) {
            float q = (2048 + i + .5f) / 4096;
            s += (1.f / 4096) / (q * (1.f - q)) * .5f;
            st[2048 + i] = s; st[2047 - i] = -s;
            s += (1.f / 4096) / (q * (1.f - q)) * .5f;
        }
        for (int k = 0; k < NSET; k++) for (int i = 0; i < 2048; i++) for (int j = 0; j < NIN / 4; j++) w[k][i][j] = _mm_set1_ps(.11f);
        for (int k = 0; k < 2; k++) {
            for (int i = 0; i < 256; i++) for (int j = 0; j < 8; j++) w2[k][i][j] = 1.f / NSET;
            for (int i = 0; i < 65536; i++) for (int j = 0; j < 33; j++) apm[k][i][j] = (u16)(squash((j - 16) * .5f) * 65535.f);
            for (int i = 0; i < 64; i++) mmap[k][i] = 3u << 30;
        }
        byteCtx();
        lookup();
    }

    SMALL float predict() {
        float *x = (float *)in;
        u32 nb = bit < 4 ? c0 : (c0 & ((1 << (bit - 4)) - 1)) | (1 << (bit - 4));
        u32 conf = 0;
        for (u32 i = 0; i < nc; i++) {
            u32 v = slot[i][nb], n = v & 1023;
            float s = 0, d = 0;
            if (n) {
                s = st[v >> 20];
                d = ((float)(int)(v >> 10) * (1.f / 4194304) - .5f) * (n > 3 ? 4.f : n * 1.f);
                if (i < 12) conf += n > 2;
            }
            x[i * 2] = s; x[i * 2 + 1] = n ? st[hf[slot[i] + nb - ht] >> 20] * .25f : 0;
        }
        float a = 0, b = 0;
        if (mlen) {
            mexp = (buf[mptr] | 256) >> (7 - bit);
            if (mexp >> 1 == c0) {
                mexp &= 1;
                u32 v = mmap[seg][mlen];
                a = st[v >> 20]; b = ((float)(int)(v >> 10) * (1.f / 4194304) - .5f) * 4;
                if (!mexp) a = -a, b = -b;
            } else mlen = 0;
        }
        x[nc * 2] = a; x[nc * 2 + 1] = b; x[nc * 2 + 2] = .4f; x[nc * 2 + 3] = 0;
        set[0] = seg * 512 + (seg ? c0 : (xs * 8 + xr) * 8 + bit);   // Code: Befehlszustand, Daten: Teilbyte
        set[1] = seg * 256 + (mlen > 15 ? 15 : mlen) * 16 + conf;
        set[3] = seg * 512 + (pos > 1 ? buf[pos - 2] : 0);set[4] = seg * 512 + (pos > 2 ? buf[pos - 3] : 0);
        set[2] = pos ? seg * 1024 + (bit > 3 ? 512 : 0) + buf[pos - 1] : 0;
        float t = 0;
        for (int k = 0; k < NSET; k++) {
            __m128 sum = _mm_setzero_ps(), *ww = w[k][set[k]];
            for (u32 j = 0; j < (nc * 2 + 7) / 4; j++) sum = _mm_add_ps(sum, _mm_mul_ps(ww[j], in[j]));
            float f[4]; _mm_storeu_ps(f, sum);
            float d = f[0] + f[1] + f[2] + f[3];
            if (d > 11.f) d = 11.f;
            if (d < -11.f) d = -11.f;
            dot[k] = d;
            t += d * w2[seg][c0][k];
        }
        pm = squash(t);
        if (t > 7.99f) t = 7.99f;
        if (t < -7.99f) t = -7.99f;
        float q = (t + 8.f) * 2.f;
        int qi = (int)q; q -= qi;
        u32 h1 = pos ? buf[pos - 1] : 0, h2 = pos > 1 ? buf[pos - 2] : 0;
        ai[0] = c0 + (seg ? h1 : (xs * 32 + xr * 4 + (xm >> 6)) & 255) * 256;
        ai[1] = ((h2 * 0x1F35 + h1 * 0x6D2B + c0 * 0x101 + seg) * 0x9E3779B1u) >> 16;
        float r = pm * 2;
        for (int k = 0; k < 2; k++) {
            u16 *e = apm[k][ai[k]] + qi;
            r += (e[0] * (1.f - q) + e[1] * q) * (1.f / 65536);
            ai[k] = (u32)(ai[k] * 33 + qi + (q > .5f));
        }
        return pf = r * .25f;
    }

    SMALL void update(u32 y) {
        u32 nb = bit < 4 ? c0 : (c0 & ((1 << (bit - 4)) - 1)) | (1 << (bit - 4));
        for (int k = 0; k < NSET; k++) {
            __m128 e = _mm_set1_ps((y - squash(dot[k])) * P->lr), *ww = w[k][set[k]];
            for (u32 j = 0; j < (nc * 2 + 7) / 4; j++) ww[j] = _mm_add_ps(ww[j], _mm_mul_ps(e, in[j]));
            w2[seg][c0][k] += (y - pm) * dot[k] * .002f;
        }
        for (int k = 0; k < 2; k++) {
            u16 *e = (u16 *)apm[k] + ai[k];
            int g = y ? 65535 : 0;
            *e = (u16)(*e + (g - *e) / 48);
        }
        for (u32 i = 0; i <= nc; i++) {
            u32 *s = i < nc ? slot[i] + nb : mmap[seg] + mlen, yy = y, lim = P->limit;
            if (i == nc) { if (!mlen) break; yy = y == mexp; lim = 400; }
            u32 v = *s, n = v & 1023;
            if (i < nc) { u32 *f = hf + (s - ht); int q = *f >> 8; q += ((yy ? 0xFFFFFF : 0) - q) / 2; *f = q << 8; }
            int p = v >> 10;
            p += (int)(((yy ? 4194303 : 0) - p) / (n + 1.4f));
            if (n < lim) n++;
            *s = (u32)p << 10 | n;
        }
        c0 = c0 * 2 + y; bit++;
        if (bit == 8) {
            u32 c = c0 & 255;
            buf[pos++] = (u8)c;
            if (!seg) {
                x64(c); word = (xs * 8 + xr) * 0x10000 + (xs ? xop : 0) + 1; word = word * 256 + (xs > 3 ? xm : 0); pword = xs ? xp : xop + xp * 1024;
            } else if ((c | 32) - 'a' < 26 || c - '0' < 10 || c == '_') word = (word + c + 1) * 0x2F0B4C47u;
            else if (word) pword = word, word = 0;
            byteCtx();
            lookup();
        } else if (bit == 4) lookup();
    }
};
