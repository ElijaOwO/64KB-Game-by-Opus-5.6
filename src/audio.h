// audio.h - Echtzeit-Synthesizer: adaptive Musik, Effekte, Hall und Bordcomputer-Stimme
#pragma once
#include <sapi.h>
enum { SR = 44100, BUF = 1024, NBUF = 4 };
enum { S_PING, S_TORP, S_BOOM, S_HIT, S_BITE, S_ROAR, S_PICK, S_BLIP, S_UI, S_SEL, S_ALARM, S_ZAP, S_GATE, S_SHOT, S_BEEP, S_WHALE, S_EMP, S_THUD, S_GLASS };
struct Voice { int type; float t, vol, pan, pitch, lp, s0, s1, ph; };
static Voice g_vo[32]; static volatile long g_voN;
static volatile float g_tension, g_engine, g_master = .8f, g_musicVol = .8f, g_deep; static volatile int g_song;   // g_song: 0-4 Zonen, 5 Titel/Abspann, 6 Boss
static vec3 g_ear, g_earR;
static volatile bool g_audioOn;

static void sfx(int type, float vol = 1, float pitch = 1, float pan = 0) {
    Voice &v = g_vo[_InterlockedIncrement(&g_voN) & 31]; v.type = -1; v.t = v.s0 = v.s1 = v.ph = 0; v.vol = vol; v.pitch = pitch; v.pan = pan; v.lp = 1; v.type = type + 1;
}
static void sfx3(int type, vec3 p, float vol = 1, float pitch = 1) {
    vec3 d = p - g_ear; float l = len(d); if (l > 140) return; Voice *before = 0; (void)before;
    sfx(type, vol / (1 + l * .06f), pitch, cl(dot(d, g_earR) / (l + 2), -.85f, .85f));
}
static u32 g_ns = 22222; __forceinline float nz() { g_ns = g_ns * 196314165 + 907633515; return (int)g_ns * (1.f / 2147483648.f); }
static float g_sin[4097]; __forceinline float sn(float p) { p = (p - flr(p)) * 4096; int i = (int)p; return g_sin[i] + (g_sin[i + 1] - g_sin[i]) * (p - i); }   // Phase in Umdrehungen
__forceinline float ex(float x) { x = 1 + x * (1.f / 256); if (x < 0) return 0; x *= x; x *= x; x *= x; x *= x; x *= x; x *= x; x *= x; return x * x; }
static float note(float n) { return 440 * powf(2, (n - 69) / 12); }

static float voiceSample(Voice &v) {
    float t = v.t, p = v.pitch, o = 0; v.t += 1.f / SR; float n = nz();
    auto lp = [&](float c) { v.s0 += (n - v.s0) * c; v.s1 += (v.s0 - v.s1) * c; return v.s1; };
    auto osc = [&](float f) { v.ph += f * p / SR; return v.ph; };
    float end = 1;
    switch (v.type - 1) {
    case S_PING: o = (sn(osc(1180 - 60 * sat(t * 3))) + .3f * sn(v.ph * 2.01f)) * ex(-t * 2.6f) * sat(t * 300) * .5f; end = 2.6f; break;
    case S_TORP: o = lp(.32f * ex(-t * 6) + .02f) * 1.8f * ex(-t * 5) + sn(osc(150 * ex(-t * 9) + 38)) * ex(-t * 8) * .8f; break;
    case S_BOOM: o = lp(.22f * ex(-t * 3.2f) + .008f) * 5 * ex(-t * 1.9f) + sn(osc(70 * ex(-t * 2.4f) + 24)) * ex(-t * 2.2f) * 1.3f; o = cl(o * 1.4f, -1, 1); end = 3; break;
    case S_HIT: o = sn(osc(420) + sn(v.ph * 1.41f) * 2.2f * ex(-t * 14)) * ex(-t * 13) * .7f + n * ex(-t * 60) * .4f; end = .6f; break;
    case S_BITE: o = lp(.4f) * ex(-t * 16) * 3 * (sn(t * 34) > 0 ? 1 : .2f) + sn(osc(90)) * ex(-t * 12); end = .5f; break;
    case S_ROAR: { float e = sat(t * 4) * sat((3.4f - t) * .7f), f = 44 + 26 * sn(t * .31f) + 6 * sn(t * 5.1f); osc(f); o = (sn(v.ph + sn(v.ph * .5f) * 1.6f + n * .05f) + .7f * sn(v.ph * 2.98f + sn(v.ph * 1.01f) * 2) * (.6f + .4f * sn(t * 23)) + lp(.09f) * 3) * e * .6f; end = 3.4f; break; }
    case S_PICK: o = sn(osc(t < .09f ? 660 : t < .18f ? 880 : 1320)) * ex(-(t < .18f ? 0 : t - .18f) * 7) * .4f; break;
    case S_BLIP: o = (sn(osc(2093)) + .5f * sn(v.ph * 1.5f)) * ex(-t * 9) * .35f; break;
    case S_UI: o = sn(osc(1400)) * ex(-t * 60) * .25f; end = .15f; break;
    case S_SEL: o = sn(osc(520 + 520 * (t > .07f)) + .4f * sn(v.ph * 2)) * ex(-t * 9) * .35f; break;
    case S_ALARM: o = sn(osc(740 - 180 * sn(t * 2))) * (sn(t * 4) > 0 ? .22f : 0); break;
    case S_ZAP: o = (n * .5f + sn(osc(90 + 900 * nz() * nz()))) * ex(-t * 6) * (nz() > .1f ? 1 : .1f) * .8f; end = .8f; break;
    case S_GATE: o = (lp(.02f) * 9 + sn(osc(36 + 9 * t)) * .7f + (sn(t * 5.5f) > .93f ? sn(t * 190) : 0) * .5f) * sat(t * 2) * sat((5 - t)); end = 5; break;
    case S_SHOT: o = sn(osc(900 * ex(-t * 9) + 120) + .5f * sn(v.ph * .5f)) * ex(-t * 7) * .5f; end = .7f; break;
    case S_BEEP: o = sn(osc(1760)) * .4f * (t < .09f); end = .1f; break;
    case S_WHALE: { float e = sat(t * .8f) * sat((5 - t) * .6f); osc(210 + 90 * sn(t * .13f) + 45 * sn(t * .37f + .3f)); o = (sn(v.ph) + .35f * sn(v.ph * 2) + .12f * sn(v.ph * 3.01f)) * e * .3f; end = 5; break; }
    case S_EMP: o = sn(osc(1500 * ex(-t * 2.6f) + 30) + sn(v.ph * .25f) * 2) * ex(-t * 2) * .8f + lp(.3f * ex(-t * 2)) * ex(-t * 3) * 3; end = 2; break;
    case S_THUD: o = sn(osc(80 * ex(-t * 14) + 34)) * ex(-t * 9) + lp(.06f) * ex(-t * 12) * 4; end = .7f; break;
    case S_GLASS: o = (sn(osc(3100)) + sn(v.ph * 1.37f) + sn(v.ph * 1.91f)) * ex(-t * 7) * .15f + n * ex(-t * 40) * .2f; break;
    }
    if (t > end) v.type = 0;
    return o * v.vol;
}

// ---- Hall: 8 rueckgekoppelte Verzoegerungen mit Householder-Mischung ----
static float g_dl8[8][8192], g_dlp[8]; static int g_di;
static void reverb(float in, float &L, float &R) {
    static const u16 len8[8] = { 1557, 2053, 2741, 3331, 4129, 5003, 6151, 7919 }; float x[8], s = 0;
    FOR(i, 8) { x[i] = g_dl8[i][(g_di - len8[i]) & 8191]; g_dlp[i] += (x[i] - g_dlp[i]) * .42f; x[i] = g_dlp[i]; s += x[i]; }
    s *= .25f; FOR(i, 8) g_dl8[i][g_di & 8191] = (x[i] - s) * .9f + in * (i & 1 ? .32f : -.32f); g_di++;
    L = x[0] + x[2] - x[4] + x[6]; R = x[1] - x[3] + x[5] + x[7];
}

// ---- Musik ----
struct Song { u8 root, bpm; signed char ch[8]; };   // Akkordstufen: Halbtonversatz, >= 50 bedeutet Dur
static const Song g_songs[7] = {
    { 38, 72, { 0, 46, 53, 48, 0, 46, 5, 48 } }, { 40, 78, { 0, 5, 46, 0, 53, 48, 5, 57 - 7 } }, { 36, 88, { 0, 51, 0, 48, 0, 51, 5, 51 } }, { 41, 84, { 0, 53, 48, 5, 46, 53, 51, 48 } },
    { 35, 66, { 0, 51, 46, 49, 0, 6, 51, 49 } }, { 38, 68, { 0, 46, 53, 48, 5, 46, 57 - 7, 48 } }, { 35, 132, { 0, 0, 51, 0, 53, 51, 46, 49 } },
};
static const signed char g_theme[] = { 69,4, 74,4, 77,6, 76,2, 74,8, 70,8, 72,6, 69,2, 65,8, 67,8, 72,8, 74,6, 77,2, 81,8, 82,6, 81,2, 77,8, 79,6, 77,2, 76,8, 74,16, 0,16 };
static struct { float ph[24], f[24], amp[2], lp[2][2], bph, bf, benv, blp, kph, kt, ht, st, lead, leadF, leadA, leadPh, bellPh[6], bellF[6], bellT[6]; int step, bar, song, cur, ti, tl; float cnt; } g_mu;
static float g_echo[2][SR]; static int g_ei;
static void chord(int bank, int root, int c) {
    int maj = c >= 40, r = root + (maj ? c - 50 : c); static const u8 iv[2][4] = { { 12, 15, 19, 26 }, { 12, 16, 19, 23 } };
    FOR(i, 4) FOR(k, 3) { g_mu.f[bank * 12 + i * 3 + k] = note(r + iv[maj][i] + (i == 0 && k == 2 ? 12 : 0) + (k - 1) * .09f) / SR; }
    g_mu.bf = note(r + 0.f) / SR;
}
static void bell(float n, float v) { static int i; i = (i + 1) % 6; g_mu.bellF[i] = note(n) / SR; g_mu.bellT[i] = v > 0 ? 0 : 9; g_mu.bellPh[i] = 0; }
static void musicStep() {
    auto &m = g_mu; int sg = g_song; if (sg != m.song) { m.song = sg; m.step = m.bar = m.ti = m.tl = 0; }
    const Song &s = g_songs[m.song]; int st = m.step & 15; float ten = m.song == 6 ? 1 : g_tension;
    if (st == 0 && !(m.step & 31 && m.song != 6 && m.song != 5)) { m.cur ^= 1; chord(m.cur, s.root, s.ch[m.bar++ & 7]); }
    int c = s.ch[(m.bar - 1) & 7], maj = c >= 40, r = s.root + (maj ? c - 50 : c); static const u8 pent[8] = { 24, 27, 31, 34, 36, 39, 43, 46 }, pentM[8] = { 24, 28, 31, 35, 36, 40, 43, 47 };
    u32 h = hsh(m.step * 7 + m.song * 1001);
    if (m.song == 5) {                               // Titelthema mit gleitender Stimme
        if (m.tl-- <= 0) { int n = g_theme[m.ti * 2]; m.tl = g_theme[m.ti * 2 + 1] - 1; m.ti = (m.ti + 1) % (COUNT(g_theme) / 2); if (n) { m.leadF = note((float)n) / SR; m.leadA = 1; } else m.leadA = 0; }
        if (!(st & 3) && h % 3) bell(r + (maj ? pentM : pent)[h >> 8 & 7], .5f);
    } else {
        m.leadA = 0;
        if ((h & 15) < (ten > .3f ? 9 : 3)) bell(r + (maj ? pentM : pent)[h >> 8 & 7] + (m.song == 1 ? 12 : 0), .5f);
    }
    if (ten > .15f) {
        static const u16 kick[2] = { 0x0101, 0x4949 }, sn2[2] = { 0x1000, 0x1010 };
        if (kick[ten > .6f] >> st & 1) m.kt = 0; if (sn2[ten > .6f] >> st & 1 && ten > .4f) m.st = 0; if (st & 1 || ten > .7f) m.ht = 0;
        if (!(st & 1) || ten > .7f) m.benv = 1;
    } else if (st == 0) m.benv = .7f;
    m.step++;
}
static void music(float &L, float &R, float &send) {
    auto &m = g_mu; const Song &s = g_songs[m.song]; m.cnt -= 1; if (m.cnt <= 0) { m.cnt += SR * 15.f / s.bpm; musicStep(); }
    float a = 0, b = 0, ten = m.song == 6 ? 1.f : g_tension;
    FOR(k, 2) { m.amp[k] += ((k == m.cur) - m.amp[k]) * .00003f; if (m.amp[k] > .001f) FOR(i, 12) { int j = k * 12 + i; m.ph[j] += m.f[j]; m.ph[j] -= flr(m.ph[j]); float w = (m.ph[j] - .5f) * m.amp[k]; if (i % 3 == 1) a += w, b += w; else if (i % 3) a += w * 1.3f; else b += w * 1.3f; } }
    float cu = .018f + .012f * sn(m.step * .008f) + .05f * ten; m.lp[0][0] += (a - m.lp[0][0]) * cu; m.lp[0][1] += (m.lp[0][0] - m.lp[0][1]) * cu; m.lp[1][0] += (b - m.lp[1][0]) * cu; m.lp[1][1] += (m.lp[1][0] - m.lp[1][1]) * cu;
    L = m.lp[0][1] * .13f; R = m.lp[1][1] * .13f; send = (L + R) * .5f;
    // Bass
    m.bph += m.bf; m.bph -= flr(m.bph); m.benv *= 1 - (ten > .15f ? 9.f : 1.2f) / SR; float bw = (m.bph - .5f) * m.benv; m.blp += (bw - m.blp) * (.015f + .12f * m.benv * ten); float x = m.blp * .55f + sn(m.bph) * m.benv * .22f;
    // Schlagwerk
    m.kt += 1.f / SR; m.ht += 1.f / SR; m.st += 1.f / SR; float duck = 1;
    if (m.kt < .5f) { m.kph += (120 * ex(-m.kt * 30) + 42) / SR; x += sn(m.kph) * ex(-m.kt * 8) * .55f * sat(ten * 2); duck = 1 - .5f * ex(-m.kt * 9) * ten; }
    float n = nz(); static float hp; float h = n - hp; hp = n; if (m.ht < .1f) x += h * ex(-m.ht * 70) * .05f * ten;
    if (m.st < .5f) { x += (n * .25f + sn(m.st * 185) * .3f) * ex(-m.st * 16) * ten; send += n * .1f * ex(-m.st * 12) * ten; }
    // FM-Glocken
    float bl = 0; FOR(i, 6) if (m.bellT[i] < 4) { m.bellT[i] += 1.f / SR; m.bellPh[i] += m.bellF[i]; float t = m.bellT[i]; bl += sn(m.bellPh[i] + sn(m.bellPh[i] * 3.01f) * .35f * ex(-t * 5)) * ex(-t * 2.3f) * sat(t * 400); }
    int d1 = (int)(SR * 45.f / s.bpm); float e0 = g_echo[0][(g_ei + SR - d1) % SR], e1 = g_echo[1][(g_ei + SR - d1) % SR]; g_echo[0][g_ei] = bl * .06f + e1 * .5f; g_echo[1][g_ei] = e0 * .55f; g_ei = (g_ei + 1) % SR;
    // Titelstimme mit Portamento und Vibrato
    m.lead += (m.leadF - m.lead) * .0004f; static float la, vb; la += (m.leadA - la) * .00012f; vb += 4.7f / SR; m.leadPh += m.lead * (1 + .006f * sn(vb)); float ld = (sn(m.leadPh) + .22f * sn(m.leadPh * 2) + .08f * sn(m.leadPh * 3)) * la * .10f;
    L = (L + ld) * duck + x + bl * .05f + e0; R = (R + ld) * duck + x + bl * .05f + e1; send += bl * .06f + ld * 1.2f + (e0 + e1) * .3f;
}

// ---- Bordcomputer-Stimme (Windows-Sprachausgabe, falls eine englische Stimme vorhanden ist) ----
enum { V_START, V_ECHO, V_GATE, V_HULL, V_ENERGY, V_BIO, V_DEAD, V_WIN, V_ZONE, V_COUNT = V_ZONE + 5 };
static const wchar_t *const g_say[V_COUNT] = {
    L"Onboard computer active. Submersible K sixty four, ready to dive.", L"Echo recovered.", L"All echoes recovered. The seal is open.", L"Warning. Hull critical.", L"Energy low.", L"Warning. Massive biological signature.", L"Hull breach. Connection lost.", L"Target destroyed. Silence. Welcome to the deep.",
    L"Twilight zone.", L"Luminous gardens.", L"Smoker fields.", L"Sunken city.", L"Hadal. There are no charts beyond this point.",
};
static struct { short *d; int n; } g_sp[V_COUNT]; static volatile int g_spk = -1; static volatile float g_spp;
static void say(int i) { if (g_sp[i].d) { g_spk = -1; g_spp = 0; g_spk = i; } }
static DWORD WINAPI speechThread(void *) {
    CoInitializeEx(0, 0); ISpVoice *v = 0; if (CoCreateInstance(__uuidof(SpVoice), 0, CLSCTX_ALL, __uuidof(ISpVoice), (void **)&v) < 0) return 0;
    static const GUID fmt = { 0xC31ADBAE, 0x527F, 0x4FF5, { 0xA2, 0x30, 0xF6, 0x2B, 0xB6, 0x1F, 0xF7, 0x0C } }; WAVEFORMATEX wf = { 1, 1, 22050, 44100, 2, 16, 0 };
    FOR(i, V_COUNT) {
        IStream *is; ISpStream *ss; if (CreateStreamOnHGlobal(0, 1, &is) < 0 || CoCreateInstance(__uuidof(SpStream), 0, CLSCTX_ALL, __uuidof(ISpStream), (void **)&ss) < 0) return 0;
        ss->SetBaseStream(is, fmt, &wf); v->SetOutput(ss, 0); static wchar_t b[300]; wchar_t *q = b; for (const wchar_t *p = L"<voice required=\"Language=409\"><rate speed=\"1\"/><pitch middle=\"-4\"/>"; *p;) *q++ = *p++; for (const wchar_t *p = g_say[i]; *p;) *q++ = *p++; for (const wchar_t *p = L"</voice>"; (*q++ = *p++) != 0;);
        if (v->Speak(b, 8, 0) < 0) return 0;
        HGLOBAL h; STATSTG st; is->Stat(&st, 1); GetHGlobalFromStream(is, &h); g_sp[i].n = (int)(st.cbSize.QuadPart / 2); g_sp[i].d = (short *)GlobalLock(h);
    }
    return 0;
}

static void audioBlock(short *o) {
    static float el, eph, ln, bub, bubF, dcL, spL, spB; 
    FOR(i, BUF) {
        float mL, mR, send; music(mL, mR, send); float gm = g_musicVol; gm *= 1.5f; mL *= gm; mR *= gm; send *= gm * .9f;
        float L = 0, R = 0;
        FOR(k, 32) { Voice &v = g_vo[k]; if (v.type <= 0) continue; float s = voiceSample(v) * .5f; L += s * (1 - v.pan); R += s * (1 + v.pan); send += s * .55f; }
        // Motor, Wasserrauschen, Blasen
        el += (g_engine - el) * .0002f; eph += (38 + 46 * el) / SR; float n = nz(); ln += (n - ln) * (.008f + .02f * el);
        float w = ln * (.35f + el * .9f) + (sn(eph) + .5f * sn(eph * 2.02f) * sn(eph * .5f) + .25f * sn(eph * 5.03f)) * .05f * el * (1 + .3f * sn(eph * .13f));
        if (bub <= 0 && (g_ns & 0xFFFF) < 2 + el * 6) bub = 1, bubF = 500 + 900 * nz() * nz(); if (bub > 0) { bub -= 14.f / SR; bubF += .03f; static float bp; bp += bubF / SR; w += sn(bp) * bub * bub * .02f; }
        w *= g_deep;
        // Sprache: Bandpass, Ringmodulation, Hall
        int sp = g_spk; if (sp >= 0) { float p = g_spp; int j = (int)p; if (j + 1 >= g_sp[sp].n) g_spk = -1; else { float s = lerp(g_sp[sp].d[j], g_sp[sp].d[j + 1], p - j) / 32768.f; spL += (s - spL) * .35f; spB += (spL - spB) * .04f; s = (spL - spB) * (.8f + .2f * sn(p * .0021f)); w += s * 1.1f; send += s * .22f; g_spp = p + .5f; } }
        float rL, rR; reverb(send, rL, rR);
        L = (L + mL + w + rL * .55f) * g_master; R = (R + mR + w + rR * .55f) * g_master;
        L = L / (1 + ab(L) * .6f); R = R / (1 + ab(R) * .6f); (void)dcL;
        o[i * 2] = (short)(cl(L, -1, 1) * 32000); o[i * 2 + 1] = (short)(cl(R, -1, 1) * 32000);
    }
}
static DWORD WINAPI audioThread(void *) {
    static short buf[NBUF][BUF * 2]; static WAVEHDR h[NBUF]; WAVEFORMATEX wf = { 1, 2, SR, SR * 4, 4, 16, 0 }; HWAVEOUT wo; HANDLE ev = CreateEventA(0, 0, 0, 0);
    if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT)) return 0;
    FOR(i, NBUF) { h[i].lpData = (char *)buf[i]; h[i].dwBufferLength = BUF * 4; waveOutPrepareHeader(wo, h + i, sizeof(WAVEHDR)); h[i].dwFlags |= WHDR_DONE; }
    for (int i = 0;; i = (i + 1) % NBUF) { while (!(h[i].dwFlags & WHDR_DONE)) WaitForSingleObject(ev, 50); audioBlock(buf[i]); waveOutWrite(wo, h + i, sizeof(WAVEHDR)); }
}
static void initAudio() {
    FOR(i, 4097) g_sin[i] = sinf(i * 2 * PI / 4096); FOR(i, 6) g_mu.bellT[i] = 9; g_mu.song = -1; g_mu.kt = g_mu.ht = g_mu.st = 9; g_mu.song = 5; g_song = 5;
}
static void startAudio() { SetThreadPriority(CreateThread(0, 0, audioThread, 0, 0, 0), THREAD_PRIORITY_TIME_CRITICAL); CreateThread(0, 0, speechThread, 0, 0, 0); }
