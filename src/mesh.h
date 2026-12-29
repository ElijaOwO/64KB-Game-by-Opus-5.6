// mesh.h - alle Modelle entstehen beim Start: SDF-Funktionen -> Surface Nets, dazu Roehren entlang von Kurven
#pragma once
struct Vtx { p3 p, n; u32 c, a; };                // Farbe 0xEERRGGBB (EE = Leuchten), a = rauh | metall<<8 | gewicht<<16
struct Mesh { u32 first, count; float rad; };
struct Grid { float *d; int nx, ny, nz; vec3 lo; float h; };

static Vtx *g_v; static u32 *g_x; static int g_nv, g_nx;   // Ziel fuer den Mesh-Bau
static int *g_cell;                                         // Zelle -> Vertexindex

static float samp(const Grid &g, vec3 p) {                  // trilinear, ausserhalb geklemmt
    p = (p - g.lo) * (1 / g.h);
    p.x = cl(p.x, 0, g.nx - 1.01f); p.y = cl(p.y, 0, g.ny - 1.01f); p.z = cl(p.z, 0, g.nz - 1.01f);
    int x = (int)p.x, y = (int)p.y, z = (int)p.z; float fx = p.x - x, fy = p.y - y, fz = p.z - z;
    int sy = g.nx, sz = g.nx * g.ny; const float *d = g.d + x + y * sy + z * sz;
    float a = lerp(lerp(d[0], d[1], fx), lerp(d[sy], d[sy + 1], fx), fy); d += sz;
    float b = lerp(lerp(d[0], d[1], fx), lerp(d[sy], d[sy + 1], fx), fy);
    return lerp(a, b, fz);
}
static vec3 grad(const Grid &g, vec3 p, float e) {
    return norm(vec3(samp(g, vec3(p.x + e, p.y, p.z)) - samp(g, vec3(p.x - e, p.y, p.z)), samp(g, vec3(p.x, p.y + e, p.z)) - samp(g, vec3(p.x, p.y - e, p.z)),
        samp(g, vec3(p.x, p.y, p.z + e)) - samp(g, vec3(p.x, p.y, p.z - e))));
}

NOINL void netVerts(const Grid &g) {        // ein Vertex je Zelle mit Vorzeichenwechsel
    int sy = g.nx, sz = g.nx * g.ny; int ofs[8]; FOR(i, 8) ofs[i] = (i & 1) + (i >> 1 & 1) * sy + (i >> 2) * sz;
    FOR(z, g.nz - 1) FOR(y, g.ny - 1) {
        const float *d = g.d + y * sy + z * sz; int *c = g_cell + y * sy + z * sz;
        FOR(x, g.nx - 1) {
            int m = 0; FOR(i, 8) m |= (d[x + ofs[i]] < 0) << i;
            if (m == 0 || m == 255) continue;
            vec3 s(0); int n = 0;
            FOR(i, 8) FOR(a, 3) { int j = i | 1 << a; if (j != i && ((m >> i ^ m >> j) & 1)) {
                float u = d[x + ofs[i]], v = d[x + ofs[j]], t = u / (u - v);
                vec3 q((float)(i & 1), (float)(i >> 1 & 1), (float)(i >> 2)); (&q.x)[a] = t; s += q; n++; } }
            c[x] = g_nv; Vtx &o = g_v[g_nv++]; o.p = g.lo + (vec3((float)x, (float)y, (float)z) + s * (1.f / n)) * g.h; o.c = o.a = 0;
        }
    }
}
NOINL void netQuads(const Grid &g, int x0, int y0, int z0, int x1, int y1, int z1) {
    int st[3] = { 1, g.nx, g.nx * g.ny };
    for (int z = imx(z0, 1); z < imn(z1, g.nz - 1); z++) for (int y = imx(y0, 1); y < imn(y1, g.ny - 1); y++) for (int x = imx(x0, 1); x < imn(x1, g.nx - 1); x++) {
        int i = x + y * st[1] + z * st[2]; bool s = g.d[i] < 0;
        FOR(a, 3) if ((g.d[i + st[a]] < 0) != s) {
            int u = st[(a + 1) % 3], v = st[(a + 2) % 3], *c = g_cell + i;
            u32 q[4] = { (u32)c[-u - v], (u32)c[-v], (u32)c[0], (u32)c[-u] };
            static const u8 o[2][6] = { { 0, 2, 1, 0, 3, 2 }, { 0, 1, 2, 0, 2, 3 } };
            FOR(k, 6) g_x[g_nx++] = q[o[s][k]];
        }
    }
}

// ---- SDF-Baukasten ----
struct Sd { float d; vec3 c; float e, r, m; };      // Abstand, Farbe, Leuchten, Rauheit, Metall
typedef void (*Model)(vec3, Sd &);
static u32 mt(u32 m) { return m > 255 ? m >> 8 | (m & 255) << 8 : m; }   // 0xRRMM (Rauheit, Metall) bzw. nur 0xRR -> r | m<<8
static void add(Sd &s, float d, u32 col, u32 mat = 0xB0, float k = .02f) {
    mat = mt(mat); float h = sat(.5f + .5f * (s.d - d) / k);
    s.d = lerp(s.d, d, h) - k * h * (1 - h);
    s.c = mix(s.c, hex(col), h); s.e = lerp(s.e, (col >> 24) / 255.f, h); s.r = lerp(s.r, (mat & 255) / 255.f, h); s.m = lerp(s.m, (mat >> 8) / 255.f, h);
}
static void cut(Sd &s, float d, float k = .05f) { s.d = smax(s.d, -d, k); }
static void paint(Sd &s, float t, u32 col) { t = sat(t); s.c = mix(s.c, hex(col), t); s.e = lerp(s.e, (col >> 24) / 255.f, t); }
static float ell(vec3 p, vec3 c, vec3 r) { p = p - c; vec3 a(p.x / r.x, p.y / r.y, p.z / r.z), b(a.x / r.x, a.y / r.y, a.z / r.z); float k = len(a); return k * (k - 1) / (len(b) + 1e-6f); }
static float ball(vec3 p, vec3 c, float r) { return dist(p, c) - r; }
static float cap(vec3 p, vec3 a, vec3 b, float r0, float r1) { vec3 d = b - a; float t = sat(dot(p - a, d) / dot(d, d)); return dist(p, a + d * t) - lerp(r0, r1, t); }
static float box(vec3 p, vec3 c, vec3 b, float r) { p = p - c; vec3 q(ab(p.x) - b.x + r, ab(p.y) - b.y + r, ab(p.z) - b.z + r); return len(vec3(mx(q.x, 0), mx(q.y, 0), mx(q.z, 0))) + mn(mx(q.x, mx(q.y, q.z)), 0) - r; }
static float tor(vec3 p, vec3 c, float R, float r) { p = p - c; float q = sqr(p.x * p.x + p.y * p.y) - R; return sqr(q * q + p.z * p.z) - r; }   // Achse z
static vec3 rz(vec3 p, float n) {                    // n-fache Drehsymmetrie um z
    float a = atan2f(p.y, p.x), s = 2 * PI / n; a -= flr(a / s + .5f) * s; float r = sqr(p.x * p.x + p.y * p.y); return vec3(cosf(a) * r, sinf(a) * r, p.z);
}
static float fbm(vec3 p) { return vnoise(p) * .5f + vnoise(p * 2.03f) * .3f + vnoise(p * 4.1f) * .2f - .5f; }

// ---- Modelle (z = vorn, y = oben, Meter) ----
static void mSub(vec3 p, Sd &s) {
    float sx = p.x; p.x = ab(p.x);
    add(s, ell(p, vec3(0, 0, -.1f), vec3(1.05f, .98f, 2.55f)), 0xE8901A, 0x4860, .1f);
    paint(s, (p.y + .25f) * -20, 0x23303A); paint(s, 1 - ab(ab(p.z + .75f) - .22f) * 16, 0xE8E4D8);
    cut(s, 1.45f - p.z, .05f); add(s, ball(p, vec3(0, .08f, 1.5f), .8f), 0x0A2430, 0x0CFF, .01f); paint(s, .5f - dist(p, vec3(.2f, .3f, 2.2f)) * 1.4f, 0x7040C0E0);
    add(s, tor(p, vec3(0, .08f, 1.5f), .8f, .1f), 0x59646C, 0x40FF); add(s, tor(p, vec3(0, .08f, 2), .63f, .04f), 0x59646C, 0x40FF); add(s, mx(tor(vec3(p.z, p.y, p.x), vec3(1.5f, .08f, 0), .8f, .04f), 1.5f - p.z), 0x59646C, 0x40FF);
    add(s, box(p, vec3(0, 1, -.35f), vec3(.26f, .5f, .72f), .2f), 0xE8901A, 0x4860, .2f);
    add(s, cap(p, vec3(0, 1.4f, -.7f), vec3(0, 2.1f, -.8f), .04f, .03f), 0x39444C, 0x40FF);
    add(s, ball(p, vec3(0, 2.12f, -.8f), .07f), 0xFFFF3020);
    add(s, cap(p, vec3(1.18f, -.5f, -1.5f), vec3(1.18f, -.5f, 1.2f), .34f, .34f), 0x39444C, 0x50E0, .08f);
    paint(s, sat((p.x - .8f) * 9) * sat(1 - ab(ab(p.z + .1f) - .9f) * 9), 0xE8901A);
    add(s, cap(p, vec3(.72f, -1.25f, -1.2f), vec3(.72f, -1.25f, 1.1f), .09f, .09f), 0x59646C, 0x40FF, .05f);
    add(s, cap(p, vec3(.72f, -1.25f, .6f), vec3(.6f, -.7f, .5f), .06f, .06f), 0x59646C, 0x40FF, .05f);
    add(s, cap(p, vec3(.72f, -1.25f, -.8f), vec3(.6f, -.7f, -.8f), .06f, .06f), 0x59646C, 0x40FF, .05f);
    add(s, mx(tor(p, vec3(0, 0, -2.8f), .82f, .2f), ab(p.z + 2.8f) - .24f), 0x39444C, 0x50E0, .04f);
    { vec3 d = rz(vec3(sx, p.y, p.z), 12); paint(s, sat((len(vec3(sx, p.y, 0)) - .66f) * 20) * sat((-2.98f - p.z) * 30), 0x8A9298); add(s, ball(d, vec3(.83f, 0, -3.03f), .035f), 0x59646C, 0x40FF); d = rz(vec3(sx, p.y, p.z), 4); add(s, ball(vec3((d.x + d.y) * .7071f, (d.y - d.x) * .7071f, d.z), vec3(.83f, 0, -3.02f), .055f), 0xFF38B0FF); paint(s, 1 - ab(p.z + 2.7f) * 26, 0xE8901A); }
    add(s, box(rz(vec3(sx, p.y, p.z), 4), vec3(.5f, 0, -2.6f), vec3(.45f, .035f, .3f), .03f), 0xE8901A, 0x4860, .06f);
    add(s, ball(p, vec3(.62f, -.42f, 1.98f), .2f), 0x39444C, 0x40FF, .1f); add(s, ball(p, vec3(.63f, -.43f, 2.12f), .15f), 0xFFFFF2D0);
    add(s, cap(p, vec3(.35f, -.85f, 1.2f), vec3(.35f, -.9f, 2.1f), .11f, .09f), 0x2A3238, 0x40FF, .05f);
}
static void mViper(vec3 p, Sd &s) {
    p.x = ab(p.x);
    float y = .1f * sinf(p.z * 2);
    add(s, cap(p, vec3(0, 0, .5f), vec3(0, y * .3f, -1.2f), .24f, .03f), 0x101A2C, 0x3840, .1f);
    add(s, ell(p, vec3(0, .04f, .62f), vec3(.2f, .26f, .36f)), 0x182840, 0x3840, .12f);
    cut(s, box(p, vec3(0, -.06f, .95f), vec3(.3f, .055f, .42f), .02f));
    add(s, ball(p, vec3(.15f, .13f, .72f), .065f), 0xF0A0FFD0); paint(s, 2 - len(vec3(0, p.y - .13f, p.z - .745f)) * 60, 0x000000);
    paint(s, 1 - len(vec3(0, (p.y + .1f) * 26, (p.z * 7 - flr(p.z * 7) - .5f) * 3.5f)), 0xFF30D0FF);
    add(s, ell(p, vec3(0, .16f, -.3f + p.y * -.5f), vec3(.016f, .3f, .34f)) + .01f * sinf(p.z * 60 + p.y * 30), 0x503070A0, 0x60, .06f); add(s, ell(p, vec3(.3f, -.08f, .1f - p.x * .6f), vec3(.24f, .014f, .12f)), 0x503070A0, 0x60, .05f);
    add(s, ell(p, vec3(0, 0, -1.28f - ab(p.y) * .8f), vec3(.014f, .34f, .16f)), 0x503070A0, 0x60, .06f);
}
static void mAngler(vec3 p, Sd &s) {
    p.x = ab(p.x);
    float n = vnoise(p * 5) * .12f;
    add(s, ell(p, vec3(0, .1f, -.3f), vec3(1.05f, 1.15f, 1.6f)) + n, 0x2B2119, 0x60, .3f);
    add(s, cap(p, vec3(0, .1f, -1.5f), vec3(0, .1f, -2.6f), .5f, .12f) + n * .5f, 0x2B2119, 0x60, .4f);
    cut(s, ell(p, vec3(0, -.45f, 1.05f), vec3(1.1f, .62f, 1.1f)), .12f);
    paint(s, (1.9f - dist(p, vec3(0, -.4f, 1.3f))) * 1.5f, 0x4A1410);
    add(s, ball(p, vec3(.62f, .62f, .72f), .16f), 0xC0D8FFB0, 0x20, .05f); paint(s, 2.2f - dist(p, vec3(.71f, .66f, .87f)) * 24, 0x000000);
    add(s, ell(p, vec3(0, .1f, -3 - ab(p.y - .1f) * .4f), vec3(.05f, .85f, .5f)) + .02f * sinf(p.y * 22), 0x5A3A28, 0x60, .12f);
    add(s, ell(p, vec3(1.25f, -.1f, -.6f - (p.x - 1) * .5f), vec3(.55f, .36f, .05f)) + .02f * sinf(p.y * 30), 0x5A3A28, 0x60, .12f);
    add(s, ell(p, vec3(0, 1.15f, -1 - p.y * .2f), vec3(.05f, .55f, .62f)) + .02f * sinf(p.z * 22), 0x5A3A28, 0x60, .12f);
}
static void mJaw(vec3 p, Sd &s) {                    // Unterkiefer, Gelenk im Ursprung
    p.x = ab(p.x);
    add(s, ell(p, vec3(0, -.15f, .85f), vec3(1, .42f, 1.05f)) + vnoise(p * 5) * .1f, 0x2B2119, 0x60, .2f);
    cut(s, ell(p, vec3(0, .2f, .9f), vec3(.84f, .42f, .92f)), .05f); paint(s, (p.y + .22f) * 9, 0x4A1410);
}
static void mGuard(vec3 p, Sd &s) {
    add(s, ball(p, vec3(0), 1), 0x5A5240, 0x50FF);
    vec3 q = p; q.x = ab(q.x); q.y = ab(q.y);
    cut(s, mx(ab(ball(p, vec3(0), 1)) - .05f, mn(ab(p.y) - .05f, mn(ab(p.x) - .04f, ab(p.z + .1f) - .04f))), .02f); 
    paint(s, (.97f - len(p)) * 30, 0xC020C0A0);
    cut(s, ball(p, vec3(0, 0, 1.1f), .5f)); add(s, ball(p, vec3(0, 0, .62f), .3f), 0xFFFF9030); 
    add(s, cap(q, vec3(.5f, .5f, -.3f), vec3(.95f, .95f, -.9f), .16f, .03f), 0x8A7A50, 0x40FF, .05f);
}
static void mRing(vec3 p, Sd &s) {
    vec3 q = rz(p, 8); add(s, box(vec3(sqr(p.x * p.x + p.y * p.y), 0, p.z), vec3(1.7f, 0, 0), vec3(.09f, .1f, .16f), .03f), 0x8A7A50, 0x40FF);
    add(s, box(q, vec3(1.74f, 0, 0), vec3(.16f, .12f, .2f), .03f), 0x5A5240, 0x50FF); add(s, ball(q, vec3(1.92f, 0, 0), .07f), 0xFF40FFD0);
}
static void mLevHead(vec3 p, Sd &s) {
    p.x = ab(p.x);
    float n = vnoise(p * 2.2f) * .35f + vnoise(p * 6) * .1f;
    add(s, ell(p, vec3(0, .9f, 0), vec3(2.5f, 2, 4)) + n, 0x1C2430, 0x50, 1);
    add(s, cap(p, vec3(0, .7f, 2), vec3(0, .35f, 6.6f), 1.7f, .9f) + n * .7f, 0x1C2430, 0x50, 1.2f);
    add(s, cap(p, vec3(1.4f, 1.8f, 1), vec3(.7f, 1.3f, 5), .5f, .25f), 0x2A3444, 0x40, .5f);
    add(s, cap(p, vec3(.5f, 1.55f, 5.6f), vec3(.9f, 2.1f, 1.5f), .16f, .3f), 0x2A3444, 0x40, .3f); cut(s, ball(p, vec3(.42f, 1.05f, 7.1f), .2f), .15f);
    cut(s, box(p, vec3(0, -1.6f, 4), vec3(3, 1.6f, 4.5f), .2f), .2f); paint(s, (.35f - p.y) * 3 * sat(p.z), 0x5A1830);
    add(s, ball(p, vec3(1.62f, 1.45f, 2.6f), .46f), 0xFFFF6A20, 0x20, .1f); paint(s, 1.6f - ab(p.z - 2.72f + (p.y - 1.45f) * .15f) * 16 - sat(1.8f - p.x) * 9, 0x100000); add(s, cap(p, vec3(1.3f, 2.02f, 3.5f), vec3(1.95f, 1.95f, 2), .2f, .26f), 0x2A3444, 0x40, .2f);
    add(s, cap(p, vec3(1.5f, 2, -1), vec3(3.4f, 4.2f, -5), .6f, .06f), 0x9A9484, 0x5030, .3f);
    add(s, cap(p, vec3(2.2f, .6f, -1.2f), vec3(4.6f, .6f, -4.6f), .5f, .06f), 0x9A9484, 0x5030, .3f);
    add(s, cap(p, vec3(0, 2.6f, 0), vec3(0, 4.6f, -3.5f), .5f, .05f), 0x9A9484, 0x5030, .3f);
    paint(s, 1 - ab(vnoise(p * 1.7f) - .5f) * 26 - sat(p.z - 1), 0xB06030FF);
}
static void mLevJaw(vec3 p, Sd &s) {
    p.x = ab(p.x);
    add(s, cap(p, vec3(0, -.6f, 0), vec3(0, -.25f, 6), 1.6f, .7f) + vnoise(p * 2.2f) * .3f, 0x1C2430, 0x50, .3f);
    cut(s, box(p, vec3(0, 1.45f, 3), vec3(4, 1.5f, 8), .1f), .15f); paint(s, (p.y + .3f) * 4, 0x5A1830);
}
static void mLevSeg(vec3 p, Sd &s) {
    p.x = ab(p.x);
    add(s, ell(p, vec3(0), vec3(2.2f, 2.3f, 3.6f)) + vnoise(p * 2.2f) * .35f, 0x1C2430, 0x50, .5f);
    paint(s, 1 - ab(vnoise(p * 1.7f) - .5f) * 22, 0xA06030FF); paint(s, -p.y - .9f, 0x59606A);
    add(s, cap(p, vec3(0, 1.8f, .3f), vec3(0, 4.6f, -2), .5f, .05f), 0x9A9484, 0x5030, .4f);
    add(s, cap(p, vec3(1.7f, .7f, 0), vec3(3.4f, 1.5f, -2), .35f, .05f), 0x9A9484, 0x5030, .3f);
    add(s, ell(p, vec3(2.6f, -.7f, -.5f - (p.x - 2) * .9f), vec3(1.9f, .09f, .95f)) + .03f * sinf(p.z * 14 + p.x * 6), 0x50502898, 0x60, .3f);
}
static void mCore(vec3 p, Sd &s) { add(s, ball(p, vec3(0), .95f) - fbm(p * 3) * .4f, 0xFFFF50A0, 0x30); }
static void mLevTail(vec3 p, Sd &s) {
    add(s, cap(p, vec3(0, 0, 2), vec3(0, 0, -4), 1.7f, .2f), 0x1C2430, 0x50, .5f);
    add(s, ell(p, vec3(0, 0, -4 - ab(p.y) * .7f), vec3(.12f, 4.2f, 1.6f)) + .04f * sinf(p.y * 9), 0x60502898, 0x60, .5f);
}
static void mGate(vec3 p, Sd &s) {                   // Siegel, liegt in der xy-Ebene
    vec3 q = rz(p, 12), t = rz(p, 3);
    add(s, box(vec3(sqr(p.x * p.x + p.y * p.y), 0, p.z), vec3(10, 0, 0), vec3(.8f, 1, 1), .2f), 0x3A4448, 0x50FF);
    add(s, box(q, vec3(10.4f, 0, 0), vec3(1.2f, .9f, 1.3f), .15f), 0x6A5A38, 0x50FF); cut(s, box(q, vec3(9.1f, 0, 0), vec3(.35f, 5, .3f), .05f));
    paint(s, (.4f - ab(p.z)) * 9 * (9.45f - sqr(p.x * p.x + p.y * p.y)) * 3, 0xE040E0D0);
    add(s, box(t, vec3(11.4f, 0, 0), vec3(1.1f, 1.6f, 1.6f), .3f), 0x3A4448, 0x50FF); add(s, cap(t, vec3(11.4f, 0, 1.2f), vec3(11.4f, 0, 2), .7f, .5f), 0x6A5A38, 0x50FF);
}
static void mEcho(vec3 p, Sd &s) {
    vec3 q = p; q.x = ab(q.x); q.z = ab(q.z);
    add(s, box(p, vec3(0), vec3(.5f, .38f, .5f), .08f), 0xD85A18, 0x50A0); paint(s, 1 - ab(p.y) * 14, 0xE8E4D8);
    add(s, box(q, vec3(.46f, 0, .46f), vec3(.1f, .46f, .1f), .04f), 0x39444C, 0x40FF);
    add(s, cap(p, vec3(0, .4f, 0), vec3(0, 1, 0), .06f, .04f), 0x39444C, 0x40FF); add(s, ball(p, vec3(0, 1.02f, 0), .13f), 0xFF40FFD0);
}
static void mCell(vec3 p, Sd &s) { add(s, cap(p, vec3(0, -.35f, 0), vec3(0, .35f, 0), .24f, .24f), 0xFF30D0FF); add(s, mx(cap(p, vec3(0, -.5f, 0), vec3(0, .5f, 0), .3f, .3f), .3f - ab(p.y)), 0x59646C, 0x40FF); }
static void mNano(vec3 p, Sd &s) {
    add(s, ball(p, vec3(0), .5f), 0xD8DCE0, 0x4080); 
    float c = mn(mx(ab(p.x), ab(p.y) - .28f), mx(ab(p.y), ab(p.x) - .28f)); paint(s, (.1f - c) * 20, 0xFF30FF70);
}
static void mMine(vec3 p, Sd &s) {
    add(s, ball(p, vec3(0), 1) + fbm(p * 4) * .05f, 0x3A302A, 0x7080);
    vec3 q(ab(p.x), ab(p.y), ab(p.z)); if (q.x < q.y) { float t = q.x; q.x = q.y; q.y = t; } if (q.x < q.z) { float t = q.x; q.x = q.z; q.z = t; }
    add(s, cap(q, vec3(.9f, 0, 0), vec3(1.32f, 0, 0), .11f, .09f), 0x6A5040, 0x6080); add(s, cap(q, vec3(.57f, .57f, .57f), vec3(.8f, .8f, .8f), .1f, .08f), 0x6A5040, 0x6080);
    add(s, ball(q, vec3(1.34f, 0, 0), .07f), 0xFFFF2010);
}
static void mTorp(vec3 p, Sd &s) { add(s, cap(p, vec3(0, 0, -.4f), vec3(0, 0, .3f), .1f, .13f), 0xFFA0F0FF); }
static void mBoulder(vec3 p, Sd &s) { add(s, len(p) - 1 + fbm(p * 1.3f + 7) * 1.1f + ab(vnoise(p * 2.5f) - .5f) * .3f, 0x808080, 0xE0); }
static void mWreck(vec3 p, Sd &s) {                  // gesunkener Frachter, 44 m
    vec3 o = p; p.x = ab(p.x);
    float n = fbm(o * .25f) * 5, w = 4.6f * sqr(sat((22 - ab(p.z)) * .09f)) * sat(.62f + p.y * .09f), h = 3.4f + (p.z * p.z) * .003f;
    float hull = mx(p.x - w, mx(p.y - h, -p.y - 3.6f)), in = mx(p.x - w + .35f, mx(-p.y - 3.1f, p.y - 9));
    add(s, mx(hull, -in), 0x7A5844, 0x9050);
    add(s, mx(ab(p.y - 1.9f) - .15f, mx(p.x - w, ab(p.z) - 19)), 0x8A7058, 0xA030); 
    add(s, mx(box(p, vec3(0, 5.2f, -11), vec3(3.4f, 3.4f, 3.6f), .2f), -box(p, vec3(0, 5.2f, -11), vec3(3.1f, 3.1f, 3.3f), .1f)), 0xA89C84, 0x9040);
    vec3 q = p; q.z = q.z - flr(q.z * .5f + .5f) * 2; cut(s, mx(box(q, vec3(3.4f, 6.4f, 0), vec3(1, .55f, .6f), .1f), ab(p.z + 11) - 2.9f)); cut(s, mx(box(vec3(p.x - flr(p.x * .5f + .5f) * 2, p.y, p.z), vec3(0, 6.4f, -7.4f), vec3(.6f, .55f, 1), .1f), p.x - 2.9f));
    add(s, cap(p, vec3(0, 8, -12.5f), vec3(0, 11.5f, -13), 1, .9f), 0x9A4830, 0x9040);
    paint(s, (1.2f - ab(p.y - 10.4f)) * 9 * (p.z < -11) * (p.y > 9), 0xD8D0C0); paint(s, 1 - ab(p.y - h + .5f) * 5 - sat(ab(p.x - w) * 3), 0xC8B8A0);
    { vec3 u = p; u.z -= flr(u.z / 2.2f + .5f) * 2.2f; cut(s, mx(sqr((p.y - 1.1f) * (p.y - 1.1f) + u.z * u.z) - .24f, ab(p.z - 1) - 13), .03f); add(s, mx(cap(u, vec3(w, h, 0), vec3(w, h + .9f, 0), .05f, .05f), ab(p.z) - 18), 0x7A5844, 0x9050, .03f); }
    add(s, mx(sqr((p.x - w) * (p.x - w) + (p.y - h - .9f) * (p.y - h - .9f)) - .05f, ab(p.z - 4) - 13 + n), 0x7A5844, 0x9050, .03f);
    add(s, cap(p, vec3(0, 2, 5), vec3(0, 14, 6), .3f, .16f), 0x4A3428, 0x9050); add(s, cap(p, vec3(0, 11, 5.6f), vec3(5, 8, 2), .14f, .1f), 0x4A3428, 0x9050);
    cut(s, ball(o, vec3(4.6f, -.5f, 6), 3.4f) + n * .4f, .2f); cut(s, ball(o, vec3(-3, 3.4f, 13), 2.6f) + n * .4f, .2f); cut(s, ball(o, vec3(0, 2, -1), 2.4f) + n * .3f, .2f);
    paint(s, fbm(o * .6f) * 3, 0xA05C30); s.d += vnoise(o * 2) * .08f;
}
static void mStation(vec3 p, Sd &s) {                // Forschungsstation Hadal-1
    vec3 q = p; q.x = ab(q.x);
    add(s, ell(p, vec3(0, 3, 0), vec3(7, 5.5f, 7)), 0x9AA0A0, 0x60C0); cut(s, p.y + .5f);
    add(s, cap(q, vec3(0, 2, 0), vec3(17, 2, 3), 1.7f, 1.7f), 0x7A8488, 0x60C0); add(s, ell(q, vec3(17, 2.4f, 3), vec3(4.6f, 4, 4.6f)), 0x9AA0A0, 0x60C0);
    add(s, cap(p, vec3(0, 2, 0), vec3(0, 2, -15), 1.7f, 1.7f), 0x7A8488, 0x60C0); add(s, ell(p, vec3(0, 2.4f, -15), vec3(4.6f, 4, 4.6f)), 0x9AA0A0, 0x60C0);
    float a = atan2f(p.x, p.z) * 14 / PI; a = ab(a - flr(a) - .5f); paint(s, mn(.3f - a, .35f - ab(p.y - 4)) * 9 * (vnoise(p * .8f) > .35f), 0xC0FFD890);
    paint(s, 1 - ab(p.y - 1.2f) * 5, 0xD85A18);
    add(s, cap(p, vec3(0, 8, 0), vec3(0, 16, 0), .35f, .12f), 0x59646C, 0x50FF); add(s, ball(p, vec3(0, 16, 0), .3f), 0xFFFF3020); add(s, tor(vec3(p.x, p.z, p.y), vec3(0, 0, 12), 1.2f, .12f), 0x59646C, 0x50FF);
    cut(s, ball(p, vec3(-5, 6, 4), 3.6f) + fbm(p * .5f) * 4, .1f); s.d += vnoise(p * 3) * .05f;
}
static void mManta(vec3 p, Sd &s) {
    p.x = ab(p.x);
    add(s, ell(p, vec3(0), vec3(.9f, .42f, 1.7f)), 0x1A2230, 0x5030, .3f);
    add(s, ell(p, vec3(1.6f, 0, -.1f - p.x * .25f), vec3(2, .12f, .95f - p.x * .16f)), 0x1A2230, 0x5030, .5f); paint(s, -p.y * 20, 0xB8C0C8);
    add(s, cap(p, vec3(0, 0, -1.4f), vec3(0, 0, -4), .1f, .015f), 0x1A2230, 0x5030, .2f); add(s, cap(p, vec3(.45f, 0, 1.3f), vec3(.5f, -.1f, 2.1f), .12f, .08f), 0x1A2230, 0x5030, .15f);
}
static void mWhale(vec3 p, Sd &s) {                  // Buckelwal, 15 m
    p.x = ab(p.x); float g = sat(-p.y - .1f) * sat(p.z * .7f + .5f);
    add(s, ell(p, vec3(0, 0, 1), vec3(1.9f, 1.75f, 5)) + g * .06f * sinf(p.x * 15), 0x26323E, 0x4830); add(s, cap(p, vec3(0, .1f, -1.5f), vec3(0, .35f, -7.4f), 1.35f, .22f), 0x26323E, 0x4830, 1.4f);
    add(s, ell(p, vec3(0, -.3f, 4.3f), vec3(1.35f, .95f, 2.7f)) + g * .06f * sinf(p.x * 15), 0x26323E, 0x4830, .9f);
    add(s, ell(p, vec3(1.35f, .36f, -7.7f - p.x * .42f), vec3(1.75f, .1f, .75f)), 0x26323E, 0x4830, .25f);
    add(s, ell(p, vec3(3, -.95f - (p.x - 1.4f) * .28f, 2 - (p.x - 1.4f) * .55f), vec3(2.3f, .14f, .5f)) + .03f * sinf(p.x * 9), 0x34424E, 0x4830, .4f);
    add(s, ell(p, vec3(0, 1.75f, -2.4f - p.y * .3f), vec3(.12f, .5f, .6f)), 0x26323E, 0x4830, .3f);
    paint(s, (-p.y - .55f + fbm(p * .7f) * 1.6f) * 2.5f, 0xC8D0D4); paint(s, 1 - ab(p.y + .28f - (p.z - 3) * .06f) * 22 - sat(2.6f - p.z) * 4, 0x0C1014); paint(s, (vnoise(p * 6) - .82f) * 14 * sat(p.z - 1), 0xB0B8B0);
    add(s, ball(p, vec3(1.42f, -.02f, 3.3f), .11f), 0x101418, 0x1010);
}
static void mSquid(vec3 p, Sd &s) {
    p.x = ab(p.x);
    add(s, cap(p, vec3(0, 0, -.2f), vec3(0, 0, -2.6f), .62f, .1f), 0x7A2430, 0x40, .1f); add(s, ell(p, vec3(0, 0, .35f), vec3(.5f, .46f, .55f)), 0x8A3440, 0x40, .15f);
    add(s, ell(p, vec3(.4f, 0, -2 + p.x * .35f), vec3(.85f, .05f, .6f)), 0x9A3448, 0x50, .1f);
    add(s, ball(p, vec3(.42f, .1f, .42f), .19f), 0xE0FFE060, 0x20, .03f); paint(s, 1.5f - ab(p.y - .1f) * 40 - ab(p.z - .42f) * 9 + sat(p.x - .5f) * 9 - 1, 0x100008); paint(s, (vnoise(p * 7) - .68f) * 12, 0xE0FF4080);
}
static void mPod(vec3 p, Sd &s) {                    // Leuchtpilz
    float r = sqr(p.x * p.x + p.z * p.z);
    add(s, cap(p, vec3(0), vec3(.1f, 1.6f, 0), .16f, .1f), 0x8A90B0, 0x60, .1f); add(s, ell(p, vec3(.1f, 1.6f, 0), vec3(.95f, .5f, .95f)), 0x60408A, 0x50, .1f);
    float la = .5f + .5f * sinf(atan2f(p.z, p.x - .1f) * 34); cut(s, ell(p, vec3(.1f, 1.2f, 0), vec3(.88f, .5f + la * .06f, .88f)), .03f); paint(s, sat((r - .25f) * 2.2f) * (.25f + .75f * la) * sat((1.62f - p.y) * 9) * (p.y > 1.15f), 0xFFFFFFFF); paint(s, (vnoise(p * 9) - .68f) * 14 * (p.y > 1.7f), 0xE0FFFFFF);
}
static void mBrain(vec3 p, Sd &s) {                  // Hirnkoralle mit Windungen
    vec3 q = p * 2.6f; float g = sinf((vnoise(q) * 2 + vnoise(q * 2.1f)) * 13); add(s, ell(p, vec3(0, .1f, 0), vec3(1, .78f, .95f)) - g * .035f, 0xB0B0B0, 0x5820); paint(s, -g, 0x505050);
}
static void mCrystal(vec3 p, Sd &s) {
    FOR(i, 5) { vec3 d = norm(vec3(cosf(i * 2.4f) * .5f * (i > 0), 1, sinf(i * 2.4f) * .5f * (i > 0))); float L = i ? 1.1f + hf(i) : 2.4f, t = dot(p, d); vec3 q = p - d * t; float a = 0; FOR(k, 3) a = mx(a, ab(q.x * cosf(k * PI / 3 + i) + q.z * sinf(k * PI / 3 + i)));
        add(s, mx(a - .24f, (t - L) * .6f + a), 0x90FFFFFF, 0x10, .01f); }
}
static void mHead(vec3 p, Sd &s) {                   // Kolossalkopf der versunkenen Stadt
    float n = fbm(p * 2.2f) * .16f; p.x = ab(p.x);
    add(s, ell(p, vec3(0, 1.5f, 0), vec3(.8f, 1.35f, .95f)) + n, 0x6A7068, 0xD0);
    add(s, cap(p, vec3(0, 1.95f, .78f), vec3(.6f, 2.02f, .5f), .15f, .12f) + n * .5f, 0x6A7068, 0xD0, .12f);
    add(s, cap(p, vec3(0, 1.9f, .86f), vec3(0, 1.35f, 1.12f), .1f, .17f) + n * .5f, 0x6A7068, 0xD0, .14f);
    cut(s, ell(p, vec3(.33f, 1.68f, .86f), vec3(.22f, .13f, .2f)), .06f); add(s, ell(p, vec3(.33f, 1.67f, .7f), vec3(.15f, .09f, .12f)), 0xFF60FFD8, 0x20);
    FOR(i, 5) { float x = .1f + i * .17f, w = sinf(p.y * 4 + i * 1.7f) * .07f; add(s, cap(p + vec3(w, 0, 0), vec3(x, 1.05f, .85f - i * i * .035f), vec3(x * 1.25f, -.6f + i * .12f, 1.05f - i * i * .03f), .13f, .05f) + n * .3f, 0x5A6660, 0xD0, .05f); }
    FOR(i, 4) { float a = .25f + i * .42f; vec3 d(sinf(a), cosf(a), -.15f); add(s, cap(p, vec3(0, 1.7f, -.25f) + d * .7f, vec3(0, 1.7f, -.3f) + d * (2 - i * .18f), .17f, .06f) + n * .3f, 0x7A7460, 0xD0, .06f); }
}
static void mVent(vec3 p, Sd &s) {                   // Schwarzer Raucher
    float r = sqr(p.x * p.x + p.z * p.z), n = fbm(p * .9f) * 1.6f;
    add(s, mx(r - lerp(2.6f, .9f, sat(p.y / 7)) - n, p.y - 7), 0x2A2420, 0xC0); cut(s, mx(r - .55f - n * .3f, 5.5f - p.y), .2f); paint(s, (.8f - r) * 4 * sat(p.y - 5), 0xFFFF7020);
    paint(s, fbm(p * 2) * 3, 0x6A5A30);
}

// ---- Netz aus SDF bauen ----
static struct { Model f; Grid g; } g_sm; static Mesh *g_curMesh;
static float evalD(vec3 p) { Sd s; s.d = 1e3f; s.c = 0; s.e = s.r = s.m = 0; g_sm.f(p, s); return s.d; }
static void smJob(int z) { Grid &g = g_sm.g; FOR(y, g.ny) FOR(x, g.nx) g.d[x + y * g.nx + z * g.nx * g.ny] = evalD(g.lo + vec3((float)x, (float)y, (float)z) * g.h); }
static int g_smFirst;
static void smVtx(int b) {
    for (int i = g_smFirst + b * 256; i < imn(g_smFirst + b * 256 + 256, g_nv); i++) {
        Vtx &v = g_v[i]; float e = g_sm.g.h * .25f;
        FOR(k, 3) {
            vec3 p = v.p; float d = evalD(p);
            v.n = norm(vec3(evalD(vec3(p.x + e, p.y, p.z)) - evalD(vec3(p.x - e, p.y, p.z)), evalD(vec3(p.x, p.y + e, p.z)) - evalD(vec3(p.x, p.y - e, p.z)), evalD(vec3(p.x, p.y, p.z + e)) - evalD(vec3(p.x, p.y, p.z - e))));
            if (k < 2) v.p = p + v.n * -cl(d, -e * 2, e * 2);
        }
        Sd s; s.d = 1e3f; s.c = 0; s.e = s.r = s.m = 0; g_sm.f(v.p, s);
        v.c = (u32)(sat(s.e) * 255) << 24 | (u32)(sat(s.c.x) * 255) << 16 | (u32)(sat(s.c.y) * 255) << 8 | (u32)(sat(s.c.z) * 255);
        v.a = (u32)(sat(s.r) * 255) | (u32)(sat(s.m) * 255) << 8;
    }
}
static Mesh g_mesh[64];
static void finish(int id, int v0, int x0, float wLo, float wHi, int ax) {   // Gewicht entlang einer Achse fuer die Animation
    Mesh &m = g_mesh[id]; m.first = x0; m.count = g_nx - x0; m.rad = 0;
    for (int i = v0; i < g_nv; i++) { Vtx &v = g_v[i]; m.rad = mx(m.rad, len(v.p)); if (wLo != wHi) v.a = v.a & 0xFFFF | (u32)(sat(((&v.p.x)[ax] - wLo) / (wHi - wLo)) * 255) << 16; }
}
static void build(int id, Model f, vec3 lo, vec3 hi, float h, float wLo = 0, float wHi = 0, int ax = 2) {
    h *= .68f; Grid &g = g_sm.g; g_sm.f = f; vec3 e = hi - lo; g.lo = lo; g.h = h; g.nx = (int)(e.x / h) + 2; g.ny = (int)(e.y / h) + 2; g.nz = (int)(e.z / h) + 2;
    parallel(g.nz, smJob); int v0 = g_nv, x0 = g_nx;
    netVerts(g); netQuads(g, 0, 0, 0, g.nx, g.ny, g.nz); g_smFirst = v0; parallel((g_nv - v0) / 256 + 1, smVtx);
    finish(id, v0, x0, wLo, wHi, ax);
}

// ---- Roehren entlang quadratischer Kurven: Pflanzen, Zaehne, Tentakel, Flossen ----
static void tube(vec3 a, vec3 b, vec3 c, float r0, float r1, float bulge, float flat, u32 c0, u32 c1, u32 mat, int sides, int segs) {
    mat = mt(mat); int base = g_nv; vec3 u = norm(cross(norm(c - a), vec3(.31f, .2f, .93f)));
    FOR(i, segs + 1) {
        float t = (float)i / segs, r = lerp(r0, r1, t) + bulge * sinf(PI * t) + .002f; vec3 p = mix(mix(a, b, t), mix(b, c, t), t), d = norm(mix(b - a, c - b, t)); vec3 v = norm(cross(d, u)); u = cross(v, d);
        vec3 k = mix(hex(c0), hex(c1), t); float em = lerp((float)(c0 >> 24), (float)(c1 >> 24), t);
        FOR(j, sides) { float w = 2 * PI * j / sides, x = cosf(w), y = sinf(w); Vtx &o = g_v[g_nv++]; o.p = p + (u * x + v * (y * flat)) * r; o.n = norm(u * (x * flat) + v * y); o.c = (u32)em << 24 | (u32)(k.x * 255) << 16 | (u32)(k.y * 255) << 8 | (u32)(k.z * 255); o.a = mat; }
    }
    FOR(i, segs) FOR(j, sides) { u32 p = base + i * sides + j, q = base + i * sides + (j + 1) % sides; u32 k[6] = { p, q, q + sides, p, q + sides, p + sides }; FOR(l, 6) g_x[g_nx++] = k[l]; }
}
static float g_flat = 1;                              // < 1: Aeste bleiben in einer Ebene (Faecher)
static void branch(vec3 p, vec3 d, float r, float l, int n, u32 c0, u32 c1) {
    d.z *= g_flat; d = norm(d);
    vec3 e = p + d * l; tube(p, p + d * (l * .5f) + rndDir() * (l * .15f), e, r, r * .75f, 0, 1, c0, n ? c0 : c1, 0x90, 6, 3);
    if (n) FOR(i, 2 + (rnd() > .5f)) branch(e, norm(d + rndDir() * .75f + vec3(0, .2f, 0)), r * .72f, l * .82f, n - 1, c0, c1);
}
static void blob(vec3 c, vec3 r, u32 col, u32 mat, int n) { tube(c - vec3(0, 0, r.z), c, c + vec3(0, 0, r.z), 0, 0, r.x, r.y / r.x, col, col, mat, n, n); }

enum { M_SUB, M_PROP, M_VIPER, M_ANGLER, M_AJAW, M_JELLY, M_SQUID, M_GUARD, M_RING, M_LHEAD, M_LJAW, M_LSEG, M_LTAIL, M_CORE, M_GATE, M_ECHO, M_CELL, M_NANO, M_MINE, M_TORP, M_WRECK, M_STATION, M_MANTA, M_FISH, M_CHAIN, M_HEAD, M_WHALE,
    F_KELP, F_GRASS, F_CORAL, F_POD, F_ANEM, F_WORM, F_CRYSTAL, F_VINE, F_BOULDER, F_BONE, F_SPONGE, F_VENT, F_STAR, F_URCHIN, F_FAN, F_BRAIN, F_REED, M_COUNT };
static volatile float g_load;       // Ladefortschritt 0..1

static void buildMeshes() {
    build(M_SUB, mSub, vec3(-1.7f, -1.5f, -3.2f), vec3(1.7f, 2.3f, 2.6f), .045f); g_load = .2f;
    int v0, x0;
#define BEGIN v0 = g_nv; x0 = g_nx;
    BEGIN FOR(i, 5) { float a = i * 2 * PI / 5; vec3 d(cosf(a), sinf(a), 0), t(-d.y, d.x, 0); tube(d * .05f, d * .4f + t * .12f, d * .72f + vec3(0, 0, .1f), .06f, .16f, .05f, .16f, 0x9A8A50, 0x9A8A50, 0x30FF, 8, 6); } blob(vec3(0), vec3(.16f, .16f, .3f), 0x59646C, 0x40FF, 8); finish(M_PROP, v0, x0, 0, 0, 0);
    BEGIN build(M_VIPER, mViper, vec3(-.6f, -.5f, -1.75f), vec3(.6f, .6f, 1.1f), .026f);
    FOR(i, 14) { float a = (i / 2 - 3) * .33f, u = i & 1 ? 1.f : -1.f, l = u * (.09f + .09f * hf(i)); vec3 q(sinf(a) * .15f, -.06f - u * .05f, .66f + cosf(a) * .25f); tube(q, q + vec3(0, l * .6f, .03f), q + vec3(0, l, .01f), .016f, 0, 0, 1, 0xC8D8E0, 0xF0F8FF, 0x2030, 5, 3); } finish(M_VIPER, v0, x0, .5f, -1.5f, 2);
    BEGIN build(M_ANGLER, mAngler, vec3(-1.8f, -1.4f, -3.6f), vec3(1.8f, 1.9f, 1.6f), .055f);
    FOR(i, 13) { float a = (i - 6) * .235f, x = sinf(a) * .95f, z = cosf(a) * .98f; vec3 p(x, .02f - .1f * cosf(a), z + .22f); tube(p, p + vec3(0, -.2f, .06f), p + vec3(0, -.34f - .25f * hf(i), -.04f), .055f, 0, 0, 1, 0xD8D0B0, 0xE8E4D0, 0x3030, 5, 4); }
    tube(vec3(0, 1.2f, .2f), vec3(0, 2.6f, .9f), vec3(0, 1.7f, 2.4f), .05f, .02f, 0, 1, 0x2B2119, 0x402B4040, 0x60, 6, 12); finish(M_ANGLER, v0, x0, .2f, -3.4f, 2);
    BEGIN build(M_AJAW, mJaw, vec3(-1.2f, -.8f, -.4f), vec3(1.2f, .5f, 2.1f), .05f);
    FOR(i, 13) { float a = (i - 6) * .235f, x = sinf(a) * .85f, z = .85f + cosf(a) * .9f; vec3 p(x, -.05f, z); tube(p, p + vec3(0, .25f, .06f), p + vec3(0, .36f + .3f * hf(i + 20), -.04f), .055f, 0, 0, 1, 0xD8D0B0, 0xE8E4D0, 0x3030, 5, 4); } finish(M_AJAW, v0, x0, 0, 0, 0);
    // Qualle: Glocke + Tentakel, Gewicht nach unten
    BEGIN { u32 b = g_nv; FOR(i, 17) FOR(j, 48) { float t = i / 16.f, a = j * PI / 24, r = sinf(t * 1.75f) * (1 + .06f * cosf(a * 8) * t), y = cosf(t * 1.75f) * .85f; Vtx &o = g_v[g_nv++]; o.p = vec3(cosf(a) * r, y, sinf(a) * r); o.n = norm(vec3(o.p.x, y + .1f, o.p.z)); o.c = (u32)(90 + 165 * t * t) << 24 | 0xFFFFFF; o.a = 0x40; }
        FOR(i, 16) FOR(j, 48) { u32 p = b + i * 48 + j, q = b + i * 48 + (j + 1) % 48; u32 k[6] = { p, q + 48, q, p, p + 48, q + 48 }; FOR(l, 6) g_x[g_nx++] = k[l]; } }
    FOR(i, 14) { float a = i * PI / 7, r = i & 1 ? .85f : .25f; vec3 p(cosf(a) * r, i & 1 ? -.1f : .4f, sinf(a) * r); tube(p, p + vec3(rnd(-.4f, .4f), -1.5f, rnd(-.4f, .4f)), p + vec3(rnd(-.5f, .5f), i & 1 ? -3.6f : -2.2f, rnd(-.5f, .5f)), i & 1 ? .03f : .13f, .01f, 0, 1, 0xC0FFFFFF, 0x40FFFFFF, 0x40, 6, 14); } finish(M_JELLY, v0, x0, .9f, -3.8f, 1);
    BEGIN build(M_SQUID, mSquid, vec3(-1.4f, -.8f, -3), vec3(1.4f, .8f, 1.1f), .045f);
    FOR(i, 10) { float a = i * PI / 5, L = i % 5 == 0 ? 3.6f : 2.2f; vec3 d(cosf(a), sinf(a), 0); tube(d * .22f + vec3(0, 0, .6f), d * .7f + vec3(0, 0, 1.4f), d * .3f + vec3(0, 0, .6f + L), .12f, .02f, 0, 1, 0x8A3440, 0xC0FF4080, 0x40, 7, 12); } finish(M_SQUID, v0, x0, .5f, 4, 2);
    build(M_GUARD, mGuard, vec3(-1.3f), vec3(1.3f), .04f); build(M_RING, mRing, vec3(-2.1f, -2.1f, -.35f), vec3(2.1f, 2.1f, .35f), .04f); g_load = .4f;
    BEGIN build(M_LHEAD, mLevHead, vec3(-5, -1.6f, -5.6f), vec3(5, 5, 8), .14f);
    FOR(i, 22) { int k = i / 2; float sd = i & 1 ? 1.f : -1.f, z = 2 + k * .52f; vec3 p(sd * (1.62f - k * .085f), .2f, z); tube(p, p + vec3(sd * .1f, -.6f, .1f), p + vec3(0, -.9f - .6f * hf(i), -.15f), .17f, 0, 0, 1, 0xC8C0A0, 0xF0ECD8, 0x3030, 6, 5); } finish(M_LHEAD, v0, x0, 0, 0, 0);
    BEGIN build(M_LJAW, mLevJaw, vec3(-2, -2.6f, -2), vec3(2, .5f, 7.2f), .13f);
    FOR(i, 20) { int k = i / 2; float sd = i & 1 ? 1.f : -1.f, z = 1 + k * .55f; vec3 p(sd * (1.35f - k * .08f), -.15f, z); tube(p, p + vec3(sd * .1f, .5f, .1f), p + vec3(0, .8f + .5f * hf(i + 9), -.15f), .15f, 0, 0, 1, 0xC8C0A0, 0xF0ECD8, 0x3030, 6, 5); } finish(M_LJAW, v0, x0, 0, 0, 0);
    build(M_LSEG, mLevSeg, vec3(-4.4f, -2.7f, -4), vec3(4.4f, 4.9f, 4), .15f); build(M_LTAIL, mLevTail, vec3(-2, -4.2f, -7.6f), vec3(2, 4.2f, 4), .13f, 2, -7); build(M_CORE, mCore, vec3(-1.4f), vec3(1.4f), .08f); g_load = .55f;
    build(M_GATE, mGate, vec3(-13.2f, -13.2f, -2), vec3(13.2f, 13.2f, 2.8f), .16f); g_load = .65f;
    build(M_ECHO, mEcho, vec3(-.7f, -.7f, -.7f), vec3(.7f, 1.3f, .7f), .032f); build(M_CELL, mCell, vec3(-.5f, -1, -.5f), vec3(.5f, 1, .5f), .035f); build(M_NANO, mNano, vec3(-.6f), vec3(.6f), .03f);
    build(M_MINE, mMine, vec3(-1.5f), vec3(1.5f), .05f); build(M_TORP, mTorp, vec3(-.2f, -.2f, -.6f), vec3(.2f, .2f, .5f), .03f);
    build(M_WRECK, mWreck, vec3(-6, -4, -23), vec3(6, 15, 23), .19f); g_load = .8f; build(M_STATION, mStation, vec3(-22, -1, -20), vec3(22, 17, 8), .22f);
    build(M_MANTA, mManta, vec3(-3.8f, -.6f, -4.2f), vec3(3.8f, .6f, 2.4f), .07f, 0, 3.6f, 0);
    { for (u32 i = g_mesh[M_MANTA].first; i < (u32)g_nx; i++) { Vtx &v = g_v[g_x[i]]; v.a = v.a & 0xFFFF | (u32)(sat(ab(v.p.x) / 3.6f) * 255) << 16; } }
    BEGIN tube(vec3(0, 0, .5f), vec3(0), vec3(0, 0, -.45f), 0, .02f, .11f, 1.9f, 0xF0F4F8, 0x90A0B0, 0x1840, 10, 14); tube(vec3(0, 0, -.4f), vec3(0, .05f, -.55f), vec3(0, .2f, -.72f), .03f, 0, .05f, .2f, 0x7898A8, 0x7898A8, 0x40, 4, 3); tube(vec3(0, 0, -.4f), vec3(0, -.05f, -.55f), vec3(0, -.2f, -.72f), .03f, 0, .05f, .2f, 0x7898A8, 0x7898A8, 0x40, 4, 3); finish(M_FISH, v0, x0, .5f, -.7f, 2);
    BEGIN tube(vec3(0), vec3(0, -20, 0), vec3(0, -40, 0), .07f, .07f, 0, 1, 0x3A302A, 0x3A302A, 0x7080, 5, 20); finish(M_CHAIN, v0, x0, 0, 0, 0);
    // ---- Flora: Gewicht = Hoehe ----
    g_seed = 4711;
    BEGIN { vec3 p(0); FOR(i, 14) { vec3 q = p + vec3(rnd(-.2f, .2f), 1, rnd(-.2f, .2f)); tube(p, mix(p, q, .5f), q, .05f, .05f, 0, 1, 0x3A4A18, 0x4A5A1C, 0x80, 5, 2); FOR(k, 2) { float a = i * 2.4f + k * 2.8f; vec3 d(cosf(a), .25f, sinf(a)); tube(p, p + d * .7f, p + d * 1.7f + vec3(0, .5f, 0), .03f, 0, .17f, .12f, 0x5A6A1C, 0x8A8A2C, 0x60, 6, 5); } p = q; } } finish(F_KELP, v0, x0, 0, 14, 1);
    BEGIN FOR(i, 16) { float a = i * 2.4f, r = .04f * i; vec3 p(cosf(a) * r, 0, sinf(a) * r); tube(p, p + vec3(rnd(-.1f, .1f), .6f, rnd(-.1f, .1f)), p + vec3(cosf(a) * .4f, rnd(.8f, 1.5f), sinf(a) * .4f), .035f, 0, .02f, .2f, 0x2A4A28, 0x5A8A3C, 0x80, 4, 4); } finish(F_GRASS, v0, x0, 0, 1.6f, 1);
    BEGIN FOR(i, 3) branch(vec3(rnd(-.2f, .2f), -.1f, rnd(-.2f, .2f)), norm(vec3(rnd(-.5f, .5f), 1, rnd(-.5f, .5f))), .13f, .55f, 4, 0xC0C0C0, 0x50FFFFFF); finish(F_CORAL, v0, x0, 0, 0, 0);
    build(F_POD, mPod, vec3(-1.2f, -.3f, -1.2f), vec3(1.3f, 2.3f, 1.2f), .05f, 0, 2.2f, 1);
    BEGIN FOR(i, 34) { float a = i * 2.4f, r = .09f * sqr((float)i); vec3 d(cosf(a) * r, 0, sinf(a) * r); tube(d * .6f, d * .8f + vec3(0, .5f, 0), d * 1.5f + vec3(0, .9f - r * .6f, 0), .07f, .045f, 0, 1, 0x404060, 0xFFFFFFFF, 0x50, 6, 5); } finish(F_ANEM, v0, x0, 0, 1, 1);
    BEGIN FOR(i, 15) { float a = i * 2.4f, r = .11f * sqr((float)i), h = rnd(.9f, 2.4f); vec3 p(cosf(a) * r, -.1f, sinf(a) * r), q = p * 1.4f + vec3(rnd(-.2f, .2f), h, rnd(-.2f, .2f)); tube(p, mix(p, q, .5f) + rndDir() * .1f, q, .07f, .1f, 0, 1, 0xB8B0A0, 0xE8E0D0, 0x70, 7, 6); FOR(k, 5) { vec3 d(cosf(k * 1.26f) * .16f, .3f, sinf(k * 1.26f) * .16f); tube(q, q + d * .7f, q + d * 1.3f, .04f, 0, .04f, .3f, 0xC01810, 0x40FF3020, 0x60, 5, 4); } } finish(F_WORM, v0, x0, 0, 2.6f, 1);
    build(F_CRYSTAL, mCrystal, vec3(-1.5f, -.4f, -1.5f), vec3(1.5f, 2.6f, 1.5f), .06f);
    BEGIN FOR(i, 5) { vec3 p(rnd(-.8f, .8f), .2f, rnd(-.8f, .8f)); float h = rnd(3, 8); tube(p, p - vec3(0, h * .5f, 0), p - vec3(0, h, 0), .035f, .015f, 0, 1, 0x30404A, 0x40607080, 0x80, 5, 8); FOR(k, 9) { float z = rnd(.03f, .1f); blob(p - vec3(0, h * (k + rnd(.2f, 1)) / 9.2f, 0), vec3(z, z, z * 1.2f), 0xFFFFFFFF, 0x40, 10); } } finish(F_VINE, v0, x0, 0, -8, 1);
    build(F_BOULDER, mBoulder, vec3(-1.6f), vec3(1.6f), .1f);
    BEGIN FOR(i, 9) { float z = i * 1.3f - 5, h = 4 - ab(z) * .4f; FOR(k, 2) { float sd = k * 2.f - 1; tube(vec3(0, .2f, z), vec3(sd * h * 1.1f, h * .4f, z), vec3(sd * h * .5f, h, z - .4f), .22f, .05f, .05f, 1, 0x8A8470, 0xB0A890, 0xA0, 6, 10); } } tube(vec3(0, .2f, -7), vec3(0, .5f, 0), vec3(0, .1f, 7), .2f, .3f, .12f, 1, 0x8A8470, 0x8A8470, 0xA0, 8, 14); finish(F_BONE, v0, x0, 0, 0, 0);
    BEGIN FOR(i, 6) { float a = i * 2.4f, h = rnd(.8f, 1.8f); vec3 p(cosf(a) * .35f * sqr((float)i), -.1f, sinf(a) * .35f * sqr((float)i)); vec3 q = p + vec3(0, h, 0); tube(p, mix(p, q, .5f), q, .12f, .34f, .03f, 1, 0x808080, 0xD0D0D0, 0xA0, 10, 8); tube(q, mix(p, q, .5f), p + vec3(0, .2f, 0), .33f, .05f, 0, 1, 0xD0D0D0, 0x303030, 0xA0, 10, 4); } finish(F_SPONGE, v0, x0, 0, 0, 0);
    build(M_WHALE, mWhale, vec3(-5.6f, -2.6f, -9.6f), vec3(5.6f, 2.6f, 7.3f), .13f, -.5f, -8);
    build(M_HEAD, mHead, vec3(-2.4f, -.9f, -1.4f), vec3(2.4f, 4, 1.6f), .05f);
    BEGIN FOR(i, 5) { float a = i * 1.2566f; vec3 d(cosf(a), 0, sinf(a)); tube(vec3(0, .1f, 0), d * .35f + vec3(0, .14f, 0), d * .75f, .16f, .03f, 0, .5f, 0xD0D0D0, 0xF0F0F0, 0x90, 8, 7); } finish(F_STAR, v0, x0, 0, 0, 0);
    BEGIN blob(vec3(0, .2f, 0), vec3(.24f, .2f, .24f), 0x281830, 0x60, 10); FOR(i, 70) { vec3 d = rndDir(); d.y = ab(d.y); tube(vec3(0, .2f, 0), d * .4f + vec3(0, .2f, 0), d * rnd(.55f, .85f) + vec3(0, .2f, 0), .022f, 0, 0, 1, 0x302040, 0x40A070C0, 0x30, 4, 2); } finish(F_URCHIN, v0, x0, 0, 0, 0);
    BEGIN g_flat = .12f; FOR(i, 2) branch(vec3(i * .16f - .08f, -.1f, 0), vec3(i - .5f, 1.6f, 0), .1f, .62f, 6, 0xA0A0A0, 0x30FFFFFF); g_flat = 1; finish(F_FAN, v0, x0, 0, 7, 1);
    build(F_BRAIN, mBrain, vec3(-1.2f, -.5f, -1.2f), vec3(1.2f, 1.1f, 1.2f), .05f);
    BEGIN FOR(i, 11) { float a = i * 2.4f, h = rnd(2.5f, 6); vec3 p(cosf(a) * .1f * i, -.1f, sinf(a) * .1f * i), q = p * 1.6f + vec3(rnd(-.7f, .7f), h, rnd(-.7f, .7f)); tube(p, mix(p, q, .5f) + vec3(p.x, .4f, p.z) * .3f, q, .05f, .025f, 0, 1, 0x203040, 0x80A0A0A0, 0x50, 6, 12); blob(q, vec3(.1f, .1f, .24f), 0xFFFFFFFF, 0x40, 10); } finish(F_REED, v0, x0, 0, 6.5f, 1);
    build(F_VENT, mVent, vec3(-4, -1, -4), vec3(4, 7.4f, 4), .16f); g_load = 1;
}
