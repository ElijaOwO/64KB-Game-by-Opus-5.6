// world.h - fuenf Tiefenzonen: Dichtefeld (positiv = Wasser, negativ = Fels), Netz, Flora, Lichter
#pragma once
enum { GX = 384, GY = 240, GZ = 384, CH = 32, NZONE = 5, LX = 96, LY = 60, LZ = 96 };   // LX..: Lichtvolumen
static constexpr float GH = 1; static constexpr vec3 WS(GX * GH, GY * GH, GZ * GH);

struct ZoneDef {
    const char *name; u16 depth0, depth1;                   // Meter
    u32 extc, fog, sun, rockA, rockB, sand, moss, glow, flora[3]; // Farben
    float ext, amb, vein, strata, warp;
    u8 nodes, viper, angler, jelly, squid, guard, mine, bpm;
};
static const ZoneDef g_zones[NZONE] = {
    { "TWILIGHT ZONE", 212, 840, 0xA44632, 0x0B4060, 0x94C4B4, 0x4A4E48, 0x6E6A58, 0x9A9070, 0x3E5A34, 0x40C0A0, { 0xC05040, 0xD09040, 0xB060A0 }, .8f, 1.0f, 0, 3, 12, 9, 6, 0, 3, 0, 0, 7, 78 },
    { "LUMINOUS GARDENS", 1064, 2210, 0xA85030, 0x0A1440, 0, 0x2E3048, 0x4A4664, 0x5A5870, 0x3A2A6A, 0x30D0FF, { 0x30D0FF, 0xFF40C0, 0x60FF90 }, 1.0f, .8f, .45f, 5, 16, 11, 9, 2, 14, 3, 0, 0, 84 },
    { "SMOKER FIELDS", 2560, 4096, 0x3C4C5C, 0x1C100C, 0, 0x26221F, 0x3C332C, 0x4A3A28, 0x5A4A20, 0xFF5010, { 0xFF7020, 0xE0C060, 0xFF4030 }, 1.25f, .7f, .8f, 2, 10, 11, 9, 4, 0, 5, 0, 7, 92 },
    { "SUNKEN CITY", 4640, 5888, 0xB04440, 0x061E22, 0, 0x3A4442, 0x5A6258, 0x6A6A5A, 0x2A4A40, 0x30FFC0, { 0x30FFC0, 0xFFC040, 0x40A0FF }, 1.0f, .8f, .1f, 1, 6, 11, 0, 5, 5, 4, 9, 6, 96 },
    { "HADAL", 6144, 6553, 0x4C6034, 0x22102E, 0, 0x3A3244, 0x5C5064, 0x6E6470, 0x3A2040, 0xA040FF, { 0xA040FF, 0xFF3070, 0x8060FF }, .8f, 1.3f, .7f, 3, 8, 2, 0, 0, 0, 0, 0, 0, 104 },
};

struct Node { vec3 p; float r; }; struct Edge { int a, b; float r; };
static Node g_n[16]; static Edge g_e[32]; static int g_nn, g_ne, g_zone; static const ZoneDef *g_z = g_zones;
static Grid g_w; static vec3 g_start, g_gate; static int g_echoNode[3];

struct Static { int mesh; Model f; vec3 p, c; float yaw, s; };  // grosse feste Objekte mit exakter SDF-Kollision
static Static g_st[48]; static int g_nst;
struct Light { vec3 p; float r; vec3 c; };
static Light g_sl[700]; static int g_nsl;                    // statische Lichter
struct Inst { float m[12]; vec4 p, c; };                     // 3x4-Matrix (zeilenweise), Parameter (Animation, Phase, Staerke, Blitz), Farbe
static Inst *g_fl; static int g_flFirst[M_COUNT + 1];        // Flora nach Typ sortiert
struct Chunk { u32 first, count; vec3 lo, hi; }; static Chunk g_ch[(GX / CH) * (GY / CH + 1) * (GZ / CH)];
static Vtx *g_tv; static u32 *g_tx; static int g_tnv, g_tnx; static float *g_half;
static volatile int g_genDone = -1;

static float segd(vec3 p, vec3 a, vec3 b) { vec3 d = b - a; return dist(p, a + d * sat(dot(p - a, d) / dot(d, d))); }

static float dens(vec3 p) {
    const ZoneDef &z = *g_z;
    float bd = mn(mn(mn(p.x, WS.x - p.x), mn(p.z, WS.z - p.z)), mn(p.y, WS.y + (g_zone ? 0 : 99) - p.y)) - 4;
    vec3 w = p * .035f; w = p + (vec3(vnoise(w), vnoise(w + 20), vnoise(w + 40)) - .5f) * z.warp;
    float f = -30, fl = 0, core = -30;
    FOR(i, g_nn) { vec3 d = w - g_n[i].p; float r = g_n[i].r, y = d.y + r * .42f; d.y *= 1.3f; float e = smin(r - len(d), y, 7); if (e > f) fl = g_n[i].p.y - r * .42f; f = smax(f, e, 7); core = mx(core, 9 - len(d)); }
    FOR(i, g_ne) { float e = g_e[i].r - segd(w, g_n[g_e[i].a].p, g_n[g_e[i].b].p); f = smax(f, e, 5); core = mx(core, e - g_e[i].r * .5f); }
    if (!g_zone) {                                           // offener Meeresboden mit Klippen am Rand
        float h = 74 + (vnoise(vec3(p.x * .016f, 3, p.z * .016f)) - .5f) * 90 + (vnoise(vec3(p.x * .05f, 9, p.z * .05f)) - .5f) * 22 + sst(60, 5, bd) * 190;
        f = smax(f, (p.y - h) * .7f, 10); fl = -99;
        FOR(i, g_nn) { vec3 d = w - g_n[i].p; if (d.y > 0) core = mx(core, 11 - sqr(d.x * d.x + d.z * d.z)); }   // Krater: jede Hoehle ist nach oben offen
    }
    if (f > -10 && f < 18) {
        float t = p.y * .2f + vnoise(p * .05f) * 3;
        f += (vnoise(p * .09f) - .5f) * 8 + (.25f - ab(vnoise(p * .13f + 9) - .5f)) * 9 + (.25f - ab(vnoise(p * .31f + 5) - .5f)) * 3.6f + (vnoise(p * .5f) - .5f) * 1.3f + (vnoise(p * 1.1f) - .5f) * .5f + (ab(t - flr(t) - .5f) - .25f) * z.strata;
        if (g_zone == 2) {                                   // Basaltsaeulen
            float u = p.x / 3, v = p.z / 5.196f, ax = u - flr(u + .5f), az = v - flr(v + .5f), bx = u - flr(u) - .5f, bz = v - flr(v) - .5f; int o = 0;
            if (ax * ax + az * az * 3 > bx * bx + bz * bz * 3) { ax = bx; az = bz; o = 1; }
            int ix = (int)flr((u - ax) * 2 + .5f), iz = (int)flr((v - az) * 2 + .5f); (void)o;
            float hx = mx(ab(ax), ab(ax) * .5f + ab(az) * 1.5f) * 3 - 1.42f, m = vnoise(vec3(p.x * .04f, 5, p.z * .04f));
            f = mn(f, mx(hx, p.y - fl - (hf(ix, iz) * 7 + m * 34 - 17)));
        }
        if (g_zone == 3) {                                   // Saeulen, Balken, Stufen der versunkenen Stadt
            vec3 c(p.x - flr(p.x / 15 + .5f) * 15, 0, p.z - flr(p.z / 15 + .5f) * 15); int ix = (int)flr(p.x / 15 + .5f), iz = (int)flr(p.z / 15 + .5f);
            float n = vnoise(p * .4f), h = fl + 8 + hf(ix, iz) * 34, y = p.y, q = sqr(c.x * c.x + c.z * c.z), cr = mx(mx(ab(c.x), ab(c.z)), (ab(c.x) + ab(c.z)) * .72f);
            float col = mx(cr - 1.7f - .7f * (ab(y - fl - 1.5f) < 1.5f) - .5f * (y > h - 2), y - h - n * 3);
            float beam = mx(mx(mn(ab(c.x), ab(c.z)) - 1.1f, ab(y - fl - 21) - 1.3f), (vnoise(vec3(p.x * .05f, 2, p.z * .05f)) - .56f) * 30);
            float stp = y - fl - flr(vnoise(vec3(flr(p.x / 6) * .3f, 7, flr(p.z / 6) * .3f)) * 6) * 1.6f + 3; (void)q;
            f = mn(f, mn(mn(col, beam) + (n - .5f) * .8f, stp));
        }
        if (g_zone == 4) FOR(i, 7) {                         // Rippenbogen eines toten Riesen
            vec3 c = p - vec3(WS.x / 2 - 66 + i * 22, fl + 2, WS.z / 2); float R = 58 - ab(i - 3.f) * 6, q = sqr(c.y * c.y + c.z * c.z);
            c.x += (q - 50) * .02f + c.y * .15f; float e = q - R; f = mn(f, sqr(e * e + c.x * c.x) - 2.6f + .02f * mx(c.y, 0) + 30 * sat((c.y - 44) * .1f));
        }
    }
    f = mx(f, core);                                         // Gaenge bleiben immer passierbar
    float s = dist(vec3(p.x, 0, p.z), vec3(g_gate.x, 0, g_gate.z)), y0 = g_gate.y;
    if (g_zone < 4 && p.y < y0 + 26 && p.y > y0 - 26) f = mx(f, 11 + 6 * sst(4, 22, p.y - y0) - s);  // Schacht zum Siegel
    if (g_zone) f = mx(f, mn(9 - dist(vec3(p.x, 0, p.z), vec3(g_start.x, 0, g_start.z)), p.y - g_start.y));
    return mn(f, bd);
}
static void densJob(int z) { FOR(y, GY) FOR(x, GX) g_w.d[x + y * GX + z * GX * GY] = dens(vec3(x + .5f, y + .5f, z + .5f) * GH); }

static u16 *g_reach;
static float solid(vec3 p) {                                 // Abstand zum naechsten Hindernis
    float f = samp(g_w, p);
    FOR(i, g_nst) { Static &s = g_st[i]; vec3 q = p - s.p; float R = g_mesh[s.mesh].rad * s.s;
        if (dot(q, q) < R * R * 1.4f) { float c = cosf(s.yaw), n = sinf(s.yaw); q = vec3(q.x * c - q.z * n, q.y, q.x * n + q.z * c) * (1 / s.s); Sd e; e.d = 1e3f; e.c = 0; e.e = e.r = e.m = 0; s.f(q, e); f = mn(f, e.d * s.s); } }
    return f;
}
static vec3 solidN(vec3 p) { float e = .3f; return norm(vec3(solid(p + vec3(e, 0, 0)) - solid(p - vec3(e, 0, 0)), solid(p + vec3(0, e, 0)) - solid(p - vec3(0, e, 0)), solid(p + vec3(0, 0, e)) - solid(p - vec3(0, 0, e)))); }
static float march(vec3 p, vec3 d, float mxd, float r = .3f) { float t = 0; while (t < mxd) { float f = samp(g_w, p + d * t) - r; if (f < .15f) break; t += mx(f * .7f, .25f); } return mn(t, mxd); }
// Flutfuellung auf halber Aufloesung: nur Orte, die das Boot vom Start aus erreicht, bekommen einen Abstand
static u32 *g_que;
static int cellOf(vec3 p) { p = p * (.5f / GH) + .25f; return imn(imx((int)p.x, 1), GX / 2 - 2) + (imn(imx((int)p.y, 1), GY / 2 - 2) + imn(imx((int)p.z, 1), GZ / 2 - 2) * (GY / 2)) * (GX / 2); }
static vec3 cellP(int c) { return vec3((c % (GX / 2)) + .25f, (c / (GX / 2) % (GY / 2)) + .25f, (c / (GX / 2 * GY / 2)) + .25f) * (2 * GH); }
static void flood(u16 *r, vec3 from) {
    memset(r, 255, GX * GY * GZ / 8 * 2); int h = 0, t = 0, c = cellOf(from), st[3] = { 1, GX / 2, GX / 2 * GY / 2 }; r[c] = 0; g_que[t++] = c;
    while (h < t) { c = g_que[h++]; vec3 p = cellP(c); if (p.x < 6 || p.y < 6 || p.z < 6 || p.x > WS.x - 6 || p.y > WS.y - 6 || p.z > WS.z - 6) continue; FOR(k, 6) { int n = c + (k & 1 ? st[k / 2] : -st[k / 2]); vec3 q = cellP(n) - g_gate; if (r[n] == 0xFFFF && g_half[n] > 2.2f && !(r == g_reach && q.y < 4 && q.x * q.x + q.z * q.z < 180) && (!g_nst || solid(cellP(n)) > 2)) r[n] = r[c] + 1, g_que[t++] = n; } }
}
static vec3 floorAt(vec3 p) { FOR(i, 200) { if (solid(p) < .3f) break; p.y -= .5f; } return p; }
static vec3 freeAt(int node, float cl0) { Node &n = g_n[node]; vec3 p = n.p; FOR(i, 40) { p = n.p + vec3(rnd(-1, 1), rnd(-.3f, .5f), rnd(-1, 1)) * (n.r * .8f); if (solid(p) > cl0 && g_reach[cellOf(p)] != 0xFFFF) break; } return p; }

static void setInst(Inst &o, const mat4 &m, vec4 p, vec4 c) { FOR(r, 3) FOR(k, 4) o.m[r * 4 + k] = m.m[k * 4 + r]; o.p = p; o.c = c; }
struct FloraDef { u8 zones, mesh; u16 count; float nlo, nhi, s0, s1; u8 tint, light; };   // tint: 0 = weiss, 1 = Florafarben, 2 = Fels
static const FloraDef g_fd[] = {
    { 1, F_KELP, 1500, .6f, 1.1f, .8f, 1.7f, 0, 0 }, { 1, F_GRASS, 6500, .7f, 1.1f, .8f, 1.8f, 0, 0 }, { 3, F_CORAL, 2000, .3f, 1.1f, .6f, 1.7f, 1, 0 }, { 31, F_BOULDER, 1100, .4f, 1.1f, .4f, 2.2f, 2, 0 },
    { 2, F_POD, 1900, .4f, 1.1f, .6f, 3.2f, 1, 9 }, { 18, F_ANEM, 2000, .1f, 1.1f, .5f, 1.6f, 1, 16 }, { 4, F_WORM, 2000, .5f, 1.1f, .6f, 1.6f, 0, 0 }, { 28, F_CRYSTAL, 700, -1, .4f, .5f, 2.4f, 1, 5 },
    { 26, F_VINE, 1300, -1.1f, -.4f, .7f, 2, 1, 12 }, { 23, F_SPONGE, 1100, .2f, 1.1f, .6f, 2, 1, 0 }, { 24, F_BONE, 70, .75f, 1.1f, .6f, 3, 0, 0 }, { 3, F_STAR, 1200, .2f, 1.1f, .4f, 1.3f, 1, 0 }, { 3, F_FAN, 900, -.3f, .8f, .5f, 1.5f, 1, 0 }, { 3, F_BRAIN, 700, .4f, 1.1f, .4f, 1.7f, 1, 0 }, { 26, F_REED, 700, .6f, 1.1f, .5f, 1.6f, 1, 9 }, { 19, F_URCHIN, 900, .3f, 1.1f, .5f, 1.6f, 0, 0 },
};
static void addStatic(int m, Model f, vec3 p, float yaw, float s, vec3 c = 1) { Static t = { m, f, p, c, yaw, s }; g_st[g_nst++] = t; }

// vorberechnetes Streulicht: jede Zelle sammelt alle Leuchtpflanzen mit weicher Verdeckung, dann breitet es sich aus
static vec4 *g_lv0, *g_lv1;
static void lightJob(int z) {
    FOR(y, LY) FOR(x, LX) {
        vec3 p = (vec3((float)x, (float)y, (float)z) + .5f) * (WS.x / LX), s(0);
        if (samp(g_w, p) > -5) FOR(i, g_nsl) {
            Light &l = g_sl[i]; vec3 d = l.p - p; float q = len(d), k = 1; if (q > 38) continue;
            FOR(j, 6) k = mn(k, sat(samp(g_w, p + d * ((j + .5f) / 6.5f)) * .5f + .6f));
            s += l.c * (k * (1 - q / 38) * (1 - q / 38) / (q * q * .5f + 2));
        }
        g_lv0[x + (y + z * LY) * LX] = vec4(s, 0);
    }
}
static void blurLight() { FOR(k, 3) { static const int st[3] = { 1, LX, LX * LY }; for (int i = LX * LY; i < LX * LY * (LZ - 1); i++) { f4 s = g_lv0[i].q * 2; FOR(a, 3) s += g_lv0[i - st[a]].q + g_lv0[i + st[a]].q; g_lv1[i].q = s * .125f; } vec4 *t = g_lv0; g_lv0 = g_lv1; g_lv1 = t; } }
static bool genTry(int zi, int tr) {
    g_zone = zi; g_z = g_zones + zi; const ZoneDef &z = *g_z; g_seed = 977 + zi * 131 + tr * 7;
    g_w.nx = GX; g_w.ny = GY; g_w.nz = GZ; g_w.lo = vec3(GH / 2); g_w.h = GH;
    // Hoehlengraph
    g_nn = z.nodes; g_ne = g_nst = g_nsl = 0;
    FOR(i, g_nn) {
        float sp = 74; Node n;
        for (;;) {
            float t = i == 0 ? 0 : i == g_nn - 1 ? 1 : rnd(.12f, .85f);
            n.r = rnd(24, 38) + (zi == 3) * 5; n.p = vec3(rnd(52, WS.x - 52), zi ? lerp(178, 66, t) : rnd(40, 62), rnd(52, WS.z - 52)); sp -= .05f;
            bool ok = true; FOR(j, i) ok &= dist(n.p, g_n[j].p) > sp * (i == g_nn - 1 && !j ? 2.4f : 1); if (ok) break;
        }
        if (zi == 4) { n.p = i ? vec3(WS.x / 2, 96, WS.z / 2) : vec3(WS.x / 2 - 50, 170, WS.z / 2); n.r = i ? 118 : 20.f; }
        g_n[i] = n;
        if (i) { int b = 0; FOR(j, i) if (dist(n.p, g_n[j].p) < dist(n.p, g_n[b].p)) b = j; Edge e = { i, b, rnd(9, 13) }; g_e[g_ne++] = e; }
    }
    if (zi && zi < 4) FOR(k, 4) { int a = rndi() % g_nn, b = rndi() % g_nn; if (a != b) { Edge e = { a, b, rnd(7, 10) }; g_e[g_ne++] = e; } }
    g_start = g_n[0].p; g_gate = g_n[g_nn - 1].p; g_gate.y -= g_n[g_nn - 1].r * .42f + 9; if (zi == 4) g_gate.y = -99;
    // drei Echo-Hoehlen: moeglichst weit von Start und voneinander
    FOR(k, 3) { float best = -1; FOR(i, g_nn) { float d = dist(g_n[i].p, g_start) * .7f; if (i == 0 || i == g_nn - 1) continue; FOR(j, k) d = mn(d, i == g_echoNode[j] ? 0 : dist(g_n[i].p, g_n[g_echoNode[j]].p)); if (d > best) best = d, g_echoNode[k] = i; } }
    parallel(GZ, densJob);
    g_load = .5f;
    // Netz in Bloecken
    g_v = g_tv; g_x = g_tx; g_nv = g_nx = 0; netVerts(g_w);
    int c = 0;
    for (int cz = 0; cz < GZ; cz += CH) for (int cy = 0; cy < GY; cy += CH) for (int cx = 0; cx < GX; cx += CH) {
        Chunk &k = g_ch[c++]; k.first = g_nx; netQuads(g_w, cx, cy, cz, cx + CH, cy + CH, cz + CH); k.count = g_nx - k.first;
        k.lo = vec3(cx - 1.f, cy - 1.f, cz - 1.f) * GH; k.hi = vec3(cx + CH + 1.f, cy + CH + 1.f, cz + CH + 1.f) * GH;
    }
    g_tnv = g_nv; g_tnx = g_nx;
    parallel(g_nv / 4096 + 1, [](int b) { for (int i = b * 4096; i < imn(b * 4096 + 4096, g_tnv); i++) g_tv[i].n = grad(g_w, g_tv[i].p, .9f); });
    FOR(z2, GZ / 2) FOR(y, GY / 2) FOR(x, GX / 2) g_half[x + (y + z2 * (GY / 2)) * (GX / 2)] = g_w.d[x * 2 + (y * 2 + z2 * 2 * GY) * GX];
    g_load = .8f;
    // grosse Objekte
    memset(g_reach, 0, GX * GY * GZ / 4);
    // Riesenpilze und Kristallgruppen als Landmarken, mit Kollision und eigenem Licht
    static const u8 big[5] = { 0, 20, 7, 24, 16 };
    FOR(i, big[zi]) {
        vec3 p = floorAt(zi == 4 ? vec3(WS.x / 2 + cosf(i * .4f) * rnd(62, 95), 100, WS.z / 2 + sinf(i * .4f) * rnd(62, 95)) : freeAt(1 + i % (g_nn - 1), 3)), c = hex(z.flora[i % 3]), d = p - g_gate;
        if (dist(vec3(p.x, 0, p.z), vec3(g_start.x, 0, g_start.z)) < 12 || d.x * d.x + d.z * d.z < 500 || samp(g_w, p + vec3(0, 6, 0)) < 4) continue;
        if (zi == 3 && i & 1) { float s = rnd(4, 7), y = atan2f(g_n[1 + i % (g_nn - 1)].p.x - p.x, g_n[1 + i % (g_nn - 1)].p.z - p.z); addStatic(M_HEAD, mHead, p + vec3(0, .1f * s, 0), y, s); Light l = { p + vec3(sinf(y), 1.7f, cosf(y)) * (s * 1.3f), 20, c * 7 }; g_sl[g_nsl++] = l; continue; }
        float s = zi == 1 ? rnd(3, 7) : rnd(2.5f, 5.5f); addStatic(zi == 1 ? F_POD : F_CRYSTAL, zi == 1 ? mPod : mCrystal, p - vec3(0, .15f * s, 0), rnd() * 6, s, c);
        Light l = { p + vec3(0, s * (zi == 1 ? 1 : 1.3f), 0), 16 + s * 4 + zi * 3, c * (s * (zi == 4 ? 15 : 6)) }; g_sl[g_nsl++] = l;
    }
    if (zi == 2) FOR(i, 60) { vec3 p = floorAt(freeAt(i % g_nn, 2)); if (p.y < 105) { Light l = { p + vec3(0, 1.2f, 0), 20, hex(0xFF4A10) * 9 }; g_sl[g_nsl++] = l; } }
    if (zi == 0) {                                           // Wrack auf der flachsten freien Stelle
        vec3 b; float bs = 1e9f; FOR(i, 300) { vec3 q(rnd(70, WS.x - 70), 150, rnd(70, WS.z - 70)), l = floorAt(q); float s = mx(0, 95 - dist(vec3(q.x, 0, q.z), vec3(WS.x / 2, 0, WS.z / 2)) * .2f - l.y); FOR(k, 8) s += ab(floorAt(q + vec3(cosf(k * .785f), 0, sinf(k * .785f)) * 15.f).y - l.y); if (dist(vec3(q.x, 0, q.z), vec3(g_gate.x, 0, g_gate.z)) > 60 && s < bs) bs = s, b = l; }
        addStatic(M_WRECK, mWreck, b + vec3(0, 2.2f, 0), 1.1f, 1); Light l = { b + vec3(0, 9, 0), 30, vec3(.5f, 1, .7f) * 7 }; g_sl[g_nsl++] = l; l.p = b + vec3(8, 6, 14); l.c = vec3(1, .7f, .3f) * 6; g_sl[g_nsl++] = l;
    }
    if (zi == 2) FOR(i, 20) { int n = 1 + rndi() % (g_nn - 2); vec3 p = floorAt(freeAt(n, 3)); if (dist(p, g_n[n].p) < 7) continue; float s = rnd(.8f, 1.7f); addStatic(F_VENT, mVent, p - vec3(0, .7f, 0), rnd() * 6, s); Light l = { p + vec3(0, 7.6f * s, 0), 26, hex(0xFF6018) * 26 }; g_sl[g_nsl++] = l; }
    if (zi == 4) { vec3 p = floorAt(vec3(WS.x / 2 + 74, 110, WS.z / 2 + 16)); addStatic(M_STATION, mStation, p + vec3(0, .4f, 0), 2.2f, 1); Light l = { p + vec3(0, 18, 0), 40, hex(0xFF9040) * 40 }; g_sl[g_nsl++] = l; }
    flood(g_reach, zi ? g_start : vec3(WS.x / 2, 168, WS.z / 2));
    if (zi < 4) { FOR(k, 3) if (g_reach[cellOf(g_n[g_echoNode[k]].p)] == 0xFFFF) return false; if (g_reach[cellOf(g_gate + vec3(0, 9, 0))] == 0xFFFF) return false; }
    // Flora auf zufaellige Netzpunkte setzen
    int n = 0;
    FOR(t, M_COUNT) {
        g_flFirst[t] = n;
        FOR(k, COUNT(g_fd)) { const FloraDef &f = g_fd[k]; if (f.mesh != t || !(f.zones >> zi & 1)) continue;
            float px = rnd(0, 50), dens2 = t == F_GRASS || t == F_KELP ? .5f : .42f;
            FOR(i, f.count * 14) {
                if (n - g_flFirst[t] >= f.count >> (zi == 4 && f.nhi < .5f)) break;
                Vtx &v = g_tv[(rndi() >> 4) % g_tnv];
                if (v.n.y < f.nlo || v.n.y > f.nhi || vnoise(v.p * .06f + px) < dens2 || dist(vec3(v.p.x, 0, v.p.z), vec3(g_gate.x, 0, g_gate.z)) < 15 || v.p.y > 150 + zi * 99) continue;
                float s = lerp(f.s0, f.s1, rnd() * rnd()) * (zi == 4 && v.n.y < .3f ? 2.6f : 1), a = rnd() * 6.28f; vec3 up = t == F_KELP || t == F_VINE || t == F_WORM || t == F_BONE || t == F_REED ? vec3(0, 1, 0) : norm(v.n + vec3(0, .4f * (v.n.y > 0), 0));
                mat4 m = orient(norm(cross(up, vec3(cosf(a), .01f, sinf(a)))), up, v.p - up * (.1f * s), s);
                vec3 col = f.tint == 1 ? hex(z.flora[rndi() % 3]) : f.tint == 2 ? mix(hex(z.rockA), hex(z.rockB), rnd()) * 1.6f : vec3(rnd(.8f, 1.1f));
                setInst(g_fl[n++], m, vec4(t == F_KELP || t == F_GRASS || t == F_ANEM || t == F_WORM || t == F_VINE || t == F_REED || t == F_FAN ? 3.f : 0, rnd() * 6, t == F_KELP ? 2.2f : t == F_VINE ? 1.2f : .25f, 0), vec4(col, .2f));
                if (f.light && g_nsl < 690 && i % f.light == 0) { Light l = { v.p + up * (1.6f * s), 9 + 4 * s, col * (3 + 2.5f * s) }; g_sl[g_nsl++] = l; }
            } }
    }
    g_flFirst[M_COUNT] = n; parallel(LZ, lightJob); blurLight(); g_load = 1;
    dbg("Zone %d: %d Vertices, %d Dreiecke, %d Flora, %d Lichter\n", zi, g_tnv, g_tnx / 3, n, g_nsl);
    return true;
}
static void genZone(int zi) { int t = 0; while (!genTry(zi, t)) t++; dbg("Versuche: %d\n", t + 1); }
