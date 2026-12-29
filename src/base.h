// base.h - Typen, Mathematik, Zufall, Rauschen, Threads (keine C-Runtime, nur msvcrt-Importe)
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <GL/gl.h>
#include <intrin.h>
#include <smmintrin.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
extern "C" {
    int _fltused = 0;
    __declspec(dllimport) float __cdecl sinf(float); __declspec(dllimport) float __cdecl cosf(float); __declspec(dllimport) float __cdecl tanf(float);
    __declspec(dllimport) float __cdecl atan2f(float, float); __declspec(dllimport) float __cdecl acosf(float); __declspec(dllimport) float __cdecl powf(float, float);
    __declspec(dllimport) float __cdecl expf(float); __declspec(dllimport) float __cdecl logf(float); __declspec(dllimport) float __cdecl fmodf(float, float);
    void *__cdecl memset(void *, int, size_t); void *__cdecl memcpy(void *, const void *, size_t);
}
#pragma function(sinf, cosf, tanf, atan2f, acosf, powf, expf, logf, fmodf)
#define PI 3.14159265f
#define NOINL __declspec(noinline)
#ifndef FI
#define FI __forceinline
#endif
#define COUNT(a) (int)(sizeof(a) / sizeof(a[0]))
#define FOR(i, n) for (int i = 0; i < (int)(n); i++)

FI float sqr(float x) { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }
FI float mn(float a, float b) { return a < b ? a : b; }
FI float mx(float a, float b) { return a > b ? a : b; }
FI int imn(int a, int b) { return a < b ? a : b; }
FI int imx(int a, int b) { return a > b ? a : b; }
FI float ab(float a) { return a < 0 ? -a : a; }
FI float cl(float x, float a, float b) { return mn(mx(x, a), b); }
FI float sat(float x) { return cl(x, 0, 1); }
FI float lerp(float a, float b, float t) { return a + (b - a) * t; }
FI float flr(float x) { return _mm_cvtss_f32(_mm_floor_ss(_mm_setzero_ps(), _mm_set_ss(x))); }
FI float sst(float a, float b, float x) { x = sat((x - a) / (b - a)); return x * x * (3 - 2 * x); }

typedef float f4 __attribute__((ext_vector_type(4)));        // eine SSE-Instruktion statt drei: spart viel Code
struct vec3 {
    union { f4 v; struct { float x, y, z, w; }; };
    vec3() = default;
    constexpr vec3(f4 a) : v(a) {}
    constexpr vec3(float a) : v{a, a, a, a} {}
    constexpr vec3(int a) : v{(float)a, (float)a, (float)a, (float)a} {}
    constexpr vec3(float a, float b, float c) : v{a, b, c, 0} {}
};
struct vec4 {
    union { f4 q; struct { float x, y, z, w; }; };
    vec4() = default;
    constexpr vec4(float a, float b, float c, float d) : q{a, b, c, d} {}
    vec4(vec3 a, float d) : q(a.v) { q.w = d; }
    vec3 v() const { return vec3(q); }
};
struct p3 {                                                  // gepackt fuer GPU-Strukturen
    float x, y, z;
    p3() = default; p3(vec3 a) : x(a.x), y(a.y), z(a.z) {}
    operator vec3() const { return vec3(x, y, z); }
};
FI vec3 operator+(vec3 a, vec3 b) { return a.v + b.v; }
FI vec3 operator-(vec3 a, vec3 b) { return a.v - b.v; }
FI vec3 operator*(vec3 a, vec3 b) { return a.v * b.v; }
FI vec3 operator*(vec3 a, float b) { return a.v * b; }
FI vec3 operator-(vec3 a) { return -a.v; }
FI void operator+=(vec3 &a, vec3 b) { a.v += b.v; }
FI float dot(vec3 a, vec3 b) { return _mm_cvtss_f32(_mm_dp_ps((__m128)a.v, (__m128)b.v, 0x71)); }
FI vec3 cross(vec3 a, vec3 b) { return (a.v * b.v.yzxw - a.v.yzxw * b.v).yzxw; }
FI float len(vec3 a) { return sqr(dot(a, a)); }
NOINL vec3 norm(vec3 a) { return a * (1 / (len(a) + 1e-9f)); }
FI vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
FI float dist(vec3 a, vec3 b) { return len(a - b); }
NOINL vec3 hex(u32 c) { return vec3((c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f); }

// ---- Matrizen (spaltenweise) ----
struct mat4 { union { float m[16]; f4 c[4]; }; };
NOINL vec4 xf(const mat4 &a, vec3 p) { vec4 r; r.q = a.c[0] * p.x + a.c[1] * p.y + a.c[2] * p.z + a.c[3]; return r; }
NOINL mat4 mul(const mat4 &a, const mat4 &b) { mat4 r; FOR(i, 4) { f4 k = b.c[i]; r.c[i] = a.c[0] * k.x + a.c[1] * k.y + a.c[2] * k.z + a.c[3] * k.w; } return r; }
NOINL mat4 basis(vec3 x, vec3 y, vec3 z, vec3 p) { mat4 r; x.w = y.w = z.w = 0; p.w = 1; r.c[0] = x.v; r.c[1] = y.v; r.c[2] = z.v; r.c[3] = p.v; return r; }
NOINL mat4 orient(vec3 z, vec3 up, vec3 p, float s = 1) {   // z = Blickrichtung (normiert)
    vec3 x = norm(cross(up, z)); return basis(x * s, cross(z, x) * s, z * s, p);
}
NOINL mat4 rigidInv(const mat4 &a) {
    vec3 x(a.c[0]), y(a.c[1]), z(a.c[2]), p(a.c[3]);
    mat4 r = basis(vec3(x.x, y.x, z.x), vec3(x.y, y.y, z.y), vec3(x.z, y.z, z.z), vec3(-dot(x, p), -dot(y, p), -dot(z, p))); return r;
}
NOINL mat4 persp(float fov, float asp, float n, float f) {
    float t = 1 / tanf(fov / 2); mat4 r = { t / asp, 0, 0, 0, 0, t, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0 }; return r;
}
NOINL mat4 ortho(float s, float n, float f) { mat4 r = { 1 / s, 0, 0, 0, 0, 1 / s, 0, 0, 0, 0, 2 / (n - f), 0, 0, 0, (f + n) / (n - f), 1 }; return r; }
NOINL mat4 rot(int ax, float a) {
    mat4 r = {}; r.m[15] = 1; r.m[ax * 5] = 1; int b = (ax + 1) % 3, c = (ax + 2) % 3; float s = sinf(a), k = cosf(a);
    r.m[b * 5] = r.m[c * 5] = k; r.m[b * 4 + c] = s; r.m[c * 4 + b] = -s; return r;
}
NOINL mat4 trans(vec3 p, float s = 1) { return basis(vec3(s, 0, 0), vec3(0, s, 0), vec3(0, 0, s), p); }
NOINL mat4 inv(const mat4 &a) {     // allgemeine Inverse (Gauss-Jordan)
    float t[4][8]; FOR(i, 4) FOR(j, 8) t[i][j] = j < 4 ? a.m[j * 4 + i] : (float)(j - 4 == i);
    FOR(c, 4) {
        int p = c; for (int i = c + 1; i < 4; i++) if (ab(t[i][c]) > ab(t[p][c])) p = i;
        FOR(j, 8) { float s = t[c][j]; t[c][j] = t[p][j]; t[p][j] = s; }
        float d = 1 / t[c][c]; FOR(j, 8) t[c][j] *= d;
        FOR(i, 4) if (i != c) { float f = t[i][c]; FOR(j, 8) t[i][j] -= f * t[c][j]; }
    }
    mat4 r; FOR(i, 4) FOR(j, 4) r.m[j * 4 + i] = t[i][j + 4]; return r;
}

// ---- Zufall und Rauschen ----
static u32 g_seed = 1;
NOINL u32 rndi() { g_seed ^= g_seed << 13; g_seed ^= g_seed >> 17; g_seed ^= g_seed << 5; return g_seed; }
NOINL float rnd() { return (rndi() >> 8) * (1.f / 16777216); }
NOINL float rnd(float a, float b) { return a + (b - a) * rnd(); }
NOINL vec3 rndDir() { vec3 v; do v = vec3(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); while (dot(v, v) > 1); return norm(v); }
FI u32 hsh(u32 x) { x *= 0x9E3779B1u; x ^= x >> 15; x *= 0x85EBCA77u; x ^= x >> 13; return x; }
NOINL float hf(int x, int y = 0, int z = 0) { return (hsh(x + hsh(y + hsh(z + 77))) >> 8) * (1.f / 16777216); }

static float g_lat[64 * 64 * 64];
static float vnoise(vec3 p, int per = 63) {       // Wertrauschen, periodisch in per+1
    float fx = flr(p.x), fy = flr(p.y), fz = flr(p.z);
    int x = (int)fx, y = (int)fy, z = (int)fz;
    fx = p.x - fx; fy = p.y - fy; fz = p.z - fz;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
    int X = x + 1 & per, Y = (y + 1 & per) << 6, Z = (z + 1 & per) << 12; x &= per; y = (y & per) << 6; z = (z & per) << 12;
    const float *l = g_lat;
    float a = lerp(lerp(l[x + y + z], l[X + y + z], fx), lerp(l[x + Y + z], l[X + Y + z], fx), fy);
    float b = lerp(lerp(l[x + y + Z], l[X + y + Z], fx), lerp(l[x + Y + Z], l[X + Y + Z], fx), fy);
    return lerp(a, b, fz);
}
FI float smin(float a, float b, float k) { float h = mx(k - ab(a - b), 0) / k; return mn(a, b) - h * h * k * .25f; }
FI float smax(float a, float b, float k) { return -smin(-a, -b, k); }

// ---- Threads ----
typedef void (*Job)(int);
static Job g_job; static volatile long g_jobNext, g_jobN, g_jobDone; static int g_cores = 4;
static DWORD WINAPI jobThread(void *) { long i; while ((i = _InterlockedExchangeAdd(&g_jobNext, 1)) < g_jobN) { g_job(i); _InterlockedExchangeAdd(&g_jobDone, 1); } return 0; }
NOINL void parallel(int n, Job j) {     // nur von einem Thread gleichzeitig aufrufen
    HANDLE h[64]; g_job = j; g_jobNext = 0; g_jobDone = 0; g_jobN = n;
    int c = imn(imn(g_cores, n), 32);
    FOR(i, c) h[i] = CreateThread(0, 0, jobThread, 0, 0, 0);
    WaitForMultipleObjects(c, h, 1, INFINITE);
    FOR(i, c) CloseHandle(h[i]);
}

#ifdef DEV
static void dbg(const char *f, ...) { char b[1024]; va_list a; va_start(a, f); int n = wvsprintfA(b, f, a); va_end(a); DWORD w; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), b, n, &w, 0); }
#else
#define dbg(...)
#endif
