// render.h - Deferred Renderer: Schatten, G-Puffer, Volumenlicht, Beleuchtung, TAA, Bloom, Ausgabe
#pragma once
#include "shaders.h"
enum { SHS = 2560, SHD = 4096 };                      // Schattenkarten: Scheinwerfer, Sonne
struct Frame {                                       // entspricht dem std140-Block in common.glsl
    mat4 VP, iVP, pVP, cVP, SP, DP;
    vec4 cam, camF, res, sub, subD, son, fog, ext, sunC, rockA, rockB, sand, moss, glow, misc, mis2, shk, L[96];
};
static Frame g_f;
enum { P_TERRAIN, P_TSHADOW, P_MODEL, P_SHADOW, P_GHOST, P_LIGHT, P_VOL, P_TAA, P_BLOOM, P_FINAL, P_PART, P_SNOW, P_HUD, P_COUNT };
static GLuint g_prog[P_COUNT], g_ubo, g_ssbo, g_vaoE, g_vaoM, g_vaoT, g_vbM, g_ibM, g_vbT, g_ibT;
static GLuint t_noise, t_dens, t_lvol, t_font, t_shS, t_shD, f_shS, f_shD, f_g, f_vol, f_hdr, f_taa[2], f_bl[6];
static GLuint t_rt[9];                               // Tiefe, Albedo, Normale, Emission, Volumen, HDR, Historie A/B, Bloom
static int g_W, g_H, g_iw, g_ih, g_frame; static float g_scale = 1, g_asp = 1.78f;
static bool g_worldReady;

static const char *cat(const char *&s) { const char *r = s; while (*s++); return r; }
static bool loadGL() {
    const char *n = glNames; void **p = (void **)&gl; HMODULE h = GetModuleHandleA("opengl32.dll");
    while (*n) { const char *f = cat(n); *p = (void *)wglGetProcAddress(f); if (!*p) *p = (void *)GetProcAddress(h, f); if (!*p++) return false; }
    return true;
}
static GLuint shader(GLenum t, const char *src) {
    GLuint s = gl.CreateShader(t); const char *p[2] = { sh_common, src }; gl.ShaderSource(s, 2, p, 0); gl.CompileShader(s);
#ifdef DEV
    GLint ok; gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok); if (!ok) { static char b[4096]; gl.GetShaderInfoLog(s, 1000, 0, b); dbg("SHADERFEHLER in:\n%.300s\n", src); dbg("%s\n", b); }
#endif
    return s;
}
static GLuint program(const char *v, const char *f, const char *tc = 0, const char *te = 0) { GLuint p = gl.CreateProgram(); gl.AttachShader(p, shader(GL_VERTEX_SHADER, v)); if (tc) gl.AttachShader(p, shader(0x8E88, tc)), gl.AttachShader(p, shader(0x8E87, te)); gl.AttachShader(p, shader(GL_FRAGMENT_SHADER, f)); gl.LinkProgram(p);
#ifdef DEV
    GLint ok; gl.GetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { static char b[1024]; gl.GetProgramInfoLog(p, 1000, 0, b); dbg("LINKFEHLER: %s\n", b); }
#endif
    return p; }
static GLuint tex2(GLenum fmt, int w, int h, int mips = 1, GLint filt = GL_LINEAR) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); gl.TexStorage2D(GL_TEXTURE_2D, mips, fmt, w, h);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mips > 1 ? GL_LINEAR_MIPMAP_LINEAR : filt); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filt);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); return t;
}
static GLuint tex3(GLenum fmt, int x, int y, int z, int mips, GLint wrap) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_3D, t); gl.TexStorage3D(GL_TEXTURE_3D, mips, fmt, x, y, z);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, mips > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    FOR(i, 3) glTexParameteri(GL_TEXTURE_3D, i == 2 ? GL_TEXTURE_WRAP_R : GL_TEXTURE_WRAP_S + i, wrap); return t;
}
static GLuint fbo(GLuint depth, GLuint a, GLuint b = 0, GLuint c = 0, int mip = 0) {
    GLuint f; gl.GenFramebuffers(1, &f); gl.BindFramebuffer(GL_FRAMEBUFFER, f); GLuint t[3] = { a, b, c }; GLenum db[3]; int n = 0;
    if (depth) gl.FramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depth, 0);
    FOR(i, 3) if (t[i]) gl.FramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, t[i], mip), db[n++] = GL_COLOR_ATTACHMENT0 + i;
    gl.DrawBuffers(n, db); return f;
}
static GLuint shadowTex(int s) { GLuint t = tex2(GL_DEPTH_COMPONENT24, s, s); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); return t; }
static void setRes(int W, int H, float sc) {         // interne Aufloesung (neu) anlegen
    g_W = W; g_H = H; g_scale = sc; g_iw = imx((int)(W * sc), 64); g_ih = imx((int)(H * sc), 64); g_asp = (float)W / H;
    glDeleteTextures(9, t_rt);                       // alte FBOs bleiben leer zurueck (selten, wenige Byte)
    t_rt[0] = tex2(GL_DEPTH_COMPONENT32F, g_iw, g_ih, 1, GL_NEAREST); t_rt[1] = tex2(GL_RGBA8, g_iw, g_ih); t_rt[2] = tex2(GL_RGBA16F, g_iw, g_ih, 1, GL_NEAREST); t_rt[3] = tex2(GL_R11F_G11F_B10F, g_iw, g_ih);
    t_rt[4] = tex2(GL_R11F_G11F_B10F, g_iw / 2, g_ih / 2); FOR(i, 3) t_rt[5 + i] = tex2(GL_RGBA16F, g_iw, g_ih); t_rt[8] = tex2(GL_R11F_G11F_B10F, g_iw / 2, g_ih / 2, 6);
    f_g = fbo(t_rt[0], t_rt[1], t_rt[2], t_rt[3]); f_vol = fbo(0, t_rt[4]); f_hdr = fbo(0, t_rt[5]); f_taa[0] = fbo(0, t_rt[6]); f_taa[1] = fbo(0, t_rt[7]);
    FOR(i, 6) f_bl[i] = fbo(0, t_rt[8], 0, 0, i);
}
static void attribs(GLuint vao, GLuint vb, GLuint ib) {
    gl.BindVertexArray(vao); gl.BindBuffer(GL_ARRAY_BUFFER, vb); gl.BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
    FOR(i, 4) { gl.EnableVertexAttribArray(i); gl.VertexAttribPointer(i, i < 2 ? 3 : 4, i < 2 ? GL_FLOAT : GL_UNSIGNED_BYTE, i > 1, 32, (void *)(size_t)(i < 2 ? i * 12 : 16 + i * 4)); }
    gl.BindVertexArray(0);
}
static float g_glyphW[256]; static u8 *g_noiseD;
static void noiseJob(int z) {                       // R, B: weiches Rauschen, G: Zellabstand, A: Grate
    FOR(y, 128) FOR(x, 128) {
        vec3 p((float)x, (float)y, (float)z); u8 *o = g_noiseD + (x + (y + z * 128) * 128) * 4;
        vec3 h = p * (8 / 128.f); h = (vec3(vnoise(h, 7), vnoise(h + 13, 7), vnoise(h + 29, 7)) - .5f) * 26; vec3 h2 = p * .25f; p += h + (vec3(vnoise(h2, 31), vnoise(h2 + 13, 31), vnoise(h2 + 29, 31)) - .5f) * 7;   // Verzerrung bricht das Raster auf
        float a = 0, b = 0, w = .5f, r = 0; FOR(i, 5) { int m = imn(8 << i, 64), m2 = 4 << i; a += vnoise(p * (m / 128.f), m - 1) * w; float n = vnoise(p * (m2 / 128.f) + 31, m2 - 1); b += n * w; n = 1 - ab(vnoise(p * (m2 / 128.f) + 77, m2 - 1) * 2 - 1); r += n * n * w; w *= .5f; }
        float d = 9; vec3 q = vec3((float)x, (float)y, (float)z) * (8 / 128.f); FOR(i, 27) { int cx = (int)q.x + i % 3 - 1, cy = (int)q.y + i / 3 % 3 - 1, cz = (int)q.z + i / 9 - 1, h = (cx & 7) + (cy & 7) * 64 + (cz & 7) * 4096; d = mn(d, dist(q, vec3(cx + hf(h, 1), cy + hf(h, 2), cz + hf(h, 3)))); }
        o[0] = (u8)(sat((a / .97f - .5f) * 1.5f + .5f) * 255); o[1] = (u8)(sat(d) * 255); o[2] = (u8)(sat((b / .97f - .5f) * 1.5f + .5f) * 255); o[3] = (u8)(sat(r * 1.1f) * 255);
    }
}
static void initFont() {
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = 40; bi.bmiHeader.biWidth = 2048; bi.bmiHeader.biHeight = -2048; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    HDC dc = CreateCompatibleDC(0); u32 *px; SelectObject(dc, CreateDIBSection(dc, &bi, 0, (void **)&px, 0, 0));
    SelectObject(dc, CreateFontA(-92, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, "Bahnschrift")); SetTextColor(dc, 0xFFFFFF); SetBkMode(dc, TRANSPARENT);
    for (int c = 32; c < 256; c++) { wchar_t w = (wchar_t)c; SIZE s; GetTextExtentPoint32W(dc, &w, 1, &s); g_glyphW[c] = s.cx / 128.f; TextOutW(dc, c % 16 * 128 + 8, (c / 16 - 2) * 128 + 8, &w, 1); }
    GdiFlush(); u8 *b = (u8 *)px; FOR(i, 1 << 22) b[i] = b[i * 4 + 1];
    t_font = tex2(GL_R8, 2048, 2048, 6); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 2048, 2048, GL_RED, GL_UNSIGNED_BYTE, b); gl.GenerateMipmap(GL_TEXTURE_2D);
}
static void initShaders() {
    static const char *const s[][2] = { { sh_mesh_vs, sh_terrain_fs }, { sh_mesh_vs, sh_none_fs }, { sh_mesh_vs, sh_model_fs }, { sh_mesh_vs, sh_none_fs }, { sh_mesh_vs, sh_ghost_fs }, { sh_quad_vs, sh_light_fs }, { sh_quad_vs, sh_vol_fs }, { sh_quad_vs, sh_taa_fs }, { sh_quad_vs, sh_bloom_fs }, { sh_quad_vs, sh_final_fs }, { sh_part_vs, sh_part_fs }, { sh_snow_vs, sh_snow_fs }, { sh_hud_vs, sh_hud_fs } };
    FOR(i, P_COUNT) g_prog[i] = i < 2 ? program(s[i][0], s[i][1], sh_terrain_tc, sh_terrain_te) : program(s[i][0], s[i][1]); gl.PatchParameteri(0x8E72, 3);
}
static void initRender() {
    gl.GenVertexArrays(1, &g_vaoE); gl.GenVertexArrays(1, &g_vaoM); gl.GenVertexArrays(1, &g_vaoT); gl.GenBuffers(1, &g_ubo); gl.GenBuffers(1, &g_ssbo);
    gl.GenBuffers(1, &g_vbM); gl.GenBuffers(1, &g_ibM); gl.GenBuffers(1, &g_vbT); gl.GenBuffers(1, &g_ibT);
    attribs(g_vaoM, g_vbM, g_ibM); attribs(g_vaoT, g_vbT, g_ibT);
    gl.BindBuffer(GL_UNIFORM_BUFFER, g_ubo); gl.BufferData(GL_UNIFORM_BUFFER, sizeof(Frame), 0, GL_STREAM_DRAW); gl.BindBufferBase(GL_UNIFORM_BUFFER, 0, g_ubo);
    t_dens = tex3(GL_R16F, GX / 2, GY / 2, GZ / 2, 1, GL_CLAMP_TO_EDGE);
    t_lvol = tex3(GL_RGBA16F, LX, LY, LZ, 1, GL_CLAMP_TO_EDGE);
    t_shS = shadowTex(SHS); t_shD = shadowTex(SHD); f_shS = fbo(t_shS, 0); f_shD = fbo(t_shD, 0);
    initShaders();
}
static void uploadMeshes() {                         // nach dem Bau aller Modelle (Haupt-Thread)
    t_noise = tex3(GL_RGBA8, 128, 128, 128, 6, GL_REPEAT); gl.TexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, 128, 128, 128, GL_RGBA, GL_UNSIGNED_BYTE, g_noiseD); gl.GenerateMipmap(GL_TEXTURE_3D);
    gl.BindBuffer(GL_ARRAY_BUFFER, g_vbM); gl.BufferData(GL_ARRAY_BUFFER, g_nv * sizeof(Vtx), g_v, GL_STATIC_DRAW); gl.BindVertexArray(g_vaoM); gl.BufferData(GL_ELEMENT_ARRAY_BUFFER, g_nx * 4, g_x, GL_STATIC_DRAW); gl.BindVertexArray(0);
    dbg("Modelle: %d Vertices, %d Dreiecke\n", g_nv, g_nx / 3);
}
static void uploadWorld() {
    gl.BindBuffer(GL_ARRAY_BUFFER, g_vbT); gl.BufferData(GL_ARRAY_BUFFER, g_tnv * sizeof(Vtx), g_tv, GL_STATIC_DRAW); gl.BindVertexArray(g_vaoT); gl.BufferData(GL_ELEMENT_ARRAY_BUFFER, g_tnx * 4, g_tx, GL_STATIC_DRAW); gl.BindVertexArray(0);
    glBindTexture(GL_TEXTURE_3D, t_dens); gl.TexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, GX / 2, GY / 2, GZ / 2, GL_RED, GL_FLOAT, g_half);
    glBindTexture(GL_TEXTURE_3D, t_lvol); gl.TexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, LX, LY, LZ, GL_RGBA, GL_FLOAT, g_lv0); g_worldReady = true;
}

// ---- Zeichenlisten ----
enum { MAXI = 20000, MAXP = 9000, MAXHUD = 3000 };
static Inst g_dl[2000]; static u8 g_dm[2000]; static int g_dn; static Inst *g_up; static int g_upFirst[M_COUNT], g_upN[M_COUNT], g_un;
struct Part { vec4 p, c; }; static Part g_pd[MAXP]; static int g_pn;   // t = Typ + Deckkraft
struct Quad { float x, y, w, h, u0, v0, u1, v1; vec4 c; float t, a, b, d; }; static Quad g_hud[MAXHUD]; static int g_hn;
struct DLight { vec3 p; float r; vec3 c; }; static DLight g_dlt[64]; static int g_ndl;

static void draw(int mesh, const mat4 &m, vec4 par = vec4(0, 0, 0, 0), vec4 col = vec4(1, 1, 1, 0)) { if (g_dn < COUNT(g_dl)) { g_dm[g_dn] = (u8)mesh; setInst(g_dl[g_dn++], m, par, col); } }
static void part(vec3 p, float s, vec3 c, int type, float a) { if (g_pn < MAXP) { Part q = { vec4(p, s), vec4(c, type + mn(a, .99f)) }; g_pd[g_pn++] = q; } }
static void light(vec3 p, float r, vec3 c) { if (g_ndl < 64) { DLight l = { p, r, c }; g_dlt[g_ndl++] = l; } }

struct Frustum { vec4 p[6]; };
static Frustum frustum(const mat4 &m) { Frustum f; FOR(i, 6) { float s = i & 1 ? -1.f : 1.f; int r = i / 2; float v[4]; FOR(k, 4) v[k] = m.m[k * 4 + 3] + s * m.m[k * 4 + r]; float l = 1 / len(vec3(v[0], v[1], v[2])); f.p[i] = vec4(v[0] * l, v[1] * l, v[2] * l, v[3] * l); } return f; }
static bool inside(const Frustum &f, vec3 c, float r) { FOR(i, 6) if (dot(f.p[i].v(), c) + f.p[i].w < -r) return false; return true; }

static void bindT(int u, GLenum t, GLuint x) { gl.ActiveTexture(GL_TEXTURE0 + u); glBindTexture(t, x); }
static void fullscreen(int prog, GLuint f, int w, int h) { gl.BindFramebuffer(GL_FRAMEBUFFER, f); glViewport(0, 0, w, h); gl.UseProgram(g_prog[prog]); glDrawArrays(GL_TRIANGLES, 0, 3); }
static void drawTerrain(const mat4 &m, float maxD, vec3 eye, int prog = P_TSHADOW) {
    gl.UseProgram(g_prog[prog]);     Frustum fr = frustum(m); gl.UniformMatrix4fv(1, 1, 0, m.m); gl.Uniform1i(0, 0); gl.BindVertexArray(g_vaoT);
    FOR(i, COUNT(g_ch)) { Chunk &c = g_ch[i]; if (!c.count) continue; vec3 m2 = (c.lo + c.hi) * .5f; float r = len(c.hi - c.lo) * .5f + 1; if (dist(m2, eye) - r < maxD && inside(fr, m2, r)) glDrawElements(0xE, c.count, GL_UNSIGNED_INT, (void *)(size_t)(c.first * 4)); }
}
static void drawModels(const mat4 &m, bool ghost, bool shadow) {
    if (shadow) gl.UseProgram(g_prog[P_SHADOW]); gl.UniformMatrix4fv(1, 1, 0, m.m); gl.BindVertexArray(g_vaoM);
    FOR(i, M_COUNT) if (g_upN[i] && (i == M_JELLY) == ghost && !(shadow && (i == F_GRASS || i == M_SUB || i == M_PROP))) { gl.Uniform1i(0, g_upFirst[i]); gl.DrawElementsInstanced(GL_TRIANGLES, g_mesh[i].count, GL_UNSIGNED_INT, (void *)(size_t)(g_mesh[i].first * 4), g_upN[i]); }
}
static void upload(const void *d, size_t n) { gl.BindBuffer(GL_SHADER_STORAGE_BUFFER, g_ssbo); gl.BufferData(GL_SHADER_STORAGE_BUFFER, n, d, GL_STREAM_DRAW); gl.BindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, g_ssbo); }

struct Cam { vec3 p, f, u; float fov; }; static Cam g_cam;
static vec3 g_wave; static float g_waveR = 1e9f, g_waveS;     // laufende Druckwelle
static float g_volume = 1, g_son = -1; static vec3 g_sonP;
static float g_damage, g_fade = 1, g_time; static GLuint g_target;

static void renderScene() {
    const ZoneDef &z = *g_z; Frame &f = g_f; static mat4 last;
    static const mat4 bias = { .5f, 0, 0, 0, 0, .5f, 0, 0, 0, 0, .5f, 0, .5f, .5f, .5f, 1 };
    // Kamera
    mat4 view = rigidInv(orient(-g_cam.f, g_cam.u, g_cam.p)), pr = persp(g_cam.fov, g_asp, .25f, 420);
    f.pVP = last; f.cVP = last = mul(pr, view);
    float hx = 0, hy = 0, fr = 1; for (int i = g_frame % 8 + 1; i; i >>= 1) hx += (fr *= .5f) * (i & 1); fr = 1; for (int i = g_frame % 8 + 1; i; i /= 3) hy += (fr /= 3) * (i % 3);
    pr.m[8] += (hx - .5f) * 2 / g_iw; pr.m[9] += (hy - .5f) * 2 / g_ih; f.VP = mul(pr, view); f.iVP = inv(f.VP);
    f.cam = vec4(g_cam.p, g_time); f.camF = vec4(g_cam.f, (float)(g_frame & 1023)); f.res = vec4((float)g_iw, (float)g_ih, 1.f / g_iw, 1.f / g_ih);
    // Farben (sRGB -> linear genaehert)
    auto lin = [](u32 c, float w) { vec3 v = hex(c); return vec4(v * v, w); };
    vec4 fg = lin(z.fog, z.amb * .55f); f.fog = vec4(fg.v() * 1.1f, fg.w); f.sunC = vec4(lin(z.sun, 0).v() * 2.6f, z.sun ? 1.f : 0);
    f.rockA = vec4(hex(z.rockA), 0); f.rockB = vec4(hex(z.rockB), 0); f.sand = vec4(hex(z.sand), 0); f.moss = vec4(hex(z.moss), 0); f.glow = lin(z.glow, z.vein);
    f.ext = vec4(hex(z.extc) * (.08f * z.ext), g_volume); f.misc = g_worldReady ? vec4((float)g_zone, 1 / WS.x, 1 / WS.y, 1 / WS.z) : vec4(-1, 0, 0, 0);
    f.son = vec4(g_sonP, mx(g_son, 0));
    // Scheinwerfer- und Sonnenmatrix
    vec3 sp = f.sub.v(), sd = f.subD.v(); mat4 S = mul(persp(1.55f, 1, 1, 130), rigidInv(orient(-sd, vec3(.1f, 1, .05f), sp))); f.SP = mul(bias, S);
    vec3 ld = norm(vec3(.3f, 1, .18f)), sc = g_cam.p + g_cam.f * 45; float tx = 150.f / SHD; sc = vec3(flr(sc.x / tx) * tx, flr(sc.y / tx) * tx, flr(sc.z / tx) * tx);
    mat4 D = mul(ortho(75, 1, 260), rigidInv(orient(ld, vec3(0, 0, 1), sc + ld * 130))); f.DP = mul(bias, D);
    // naechste Lichter auswaehlen
    int n = 0; static float key[700]; FOR(i, g_nsl) key[i] = dist(g_sl[i].p, g_cam.p + g_cam.f * 22);
    FOR(i, g_ndl) { f.L[n * 2] = vec4(g_dlt[i].p, g_dlt[i].r); f.L[n * 2 + 1] = vec4(g_dlt[i].c, g_dlt[i].r != 13); if (++n == 24) break; }
    while (n < 48) { int b = -1; FOR(i, g_nsl) if (key[i] < 95 && (b < 0 || key[i] < key[b])) b = i; if (b < 0) break; Light &l = g_sl[b]; f.L[n * 2] = vec4(l.p, l.r); f.L[n * 2 + 1] = vec4(l.c * sat((95 - key[b]) * .05f) * (g_zone == 2 && l.r > 25 ? .75f + .25f * sinf(g_time * 7 + b) : 1), 1); key[b] = 1e9f; n++; }
    vec4 wq = xf(f.cVP, g_wave); f.shk = vec4(wq.x / wq.w * .5f + .5f, wq.y / wq.w * .5f + .5f, g_waveR / mx(wq.w, 1) * .8f, wq.w > .5f ? g_waveS * sat(1 - g_waveR / 40) : 0);
    f.mis2 = vec4((float)n, g_damage, g_fade, g_asp);
    gl.BindBuffer(GL_UNIFORM_BUFFER, g_ubo); gl.BufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(Frame), &f);

    // Instanzen: Index 0 = Einheitsmatrix (Gelaende), dann Modelle, dann sichtbare Flora
    setInst(g_up[0], trans(vec3(0)), vec4(0, 0, 0, 0), vec4(1, 1, 1, 0)); g_un = 1; Frustum fru = frustum(f.cVP), frS = frustum(S);
    FOR(t, M_COUNT) { g_upFirst[t] = g_un; FOR(i, g_dn) if (g_dm[i] == t) g_up[g_un++] = g_dl[i];
        if (g_worldReady) for (int i = g_flFirst[t]; i < g_flFirst[t + 1] && g_un < MAXI; i++) { Inst &s = g_fl[i]; vec3 p(s.m[3], s.m[7], s.m[11]); float d = dist(p, g_cam.p), r = g_mesh[t].rad * 2.5f; if (d < (t == F_GRASS ? 60 : g_zone == 4 ? 190 : 120) && (inside(fru, p, r) || (d < 60 && inside(frS, p, r)))) g_up[g_un++] = s; }
        g_upN[t] = g_un - g_upFirst[t]; }
    upload(g_up, g_un * sizeof(Inst));
    bindT(5, GL_TEXTURE_3D, t_noise); bindT(6, GL_TEXTURE_3D, t_dens); bindT(9, GL_TEXTURE_3D, t_lvol);

    bindT(0, GL_TEXTURE_2D, t_font); glEnable(GL_DEPTH_TEST); glDepthMask(1); glDisable(GL_BLEND); glDepthFunc(GL_LESS); glDisable(GL_CULL_FACE);
    // Schattenkarten
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(2, 3);
    gl.BindFramebuffer(GL_FRAMEBUFFER, f_shS); glViewport(0, 0, SHS, SHS); glClear(GL_DEPTH_BUFFER_BIT); drawTerrain(S, 130, sp); drawModels(S, false, true);
    if (z.sun) { gl.BindFramebuffer(GL_FRAMEBUFFER, f_shD); glViewport(0, 0, SHD, SHD); glClear(GL_DEPTH_BUFFER_BIT); drawTerrain(D, 500, sc); drawModels(D, false, true); }
    glDisable(GL_POLYGON_OFFSET_FILL);
    // G-Puffer
    gl.BindFramebuffer(GL_FRAMEBUFFER, f_g); glViewport(0, 0, g_iw, g_ih); glClearColor(0, 0, 0, 0); glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    gl.UseProgram(g_prog[P_MODEL]); drawModels(f.VP, false, false);
    glEnable(GL_CULL_FACE); drawTerrain(f.VP, 260, g_cam.p, P_TERRAIN); glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDepthMask(0); gl.BindVertexArray(g_vaoE);
    // Volumenlicht (halbe Aufloesung), Beleuchtung
    bindT(7, GL_TEXTURE_2D, t_shS); bindT(8, GL_TEXTURE_2D, t_shD); bindT(0, GL_TEXTURE_2D, t_rt[0]);
    fullscreen(P_VOL, f_vol, g_iw / 2, g_ih / 2);
    FOR(i, 4) bindT(i + 1, GL_TEXTURE_2D, t_rt[i + 1]);
    fullscreen(P_LIGHT, f_hdr, g_iw, g_ih);
    // Durchscheinendes: Quallen, Schnee, Partikel
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); bindT(1, GL_TEXTURE_2D, t_rt[0]);
    gl.UseProgram(g_prog[P_GHOST]); drawModels(f.VP, true, false); gl.BindVertexArray(g_vaoE);
    gl.UseProgram(g_prog[P_SNOW]); gl.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, 5000);
    if (g_pn) { upload(g_pd, g_pn * sizeof(Part)); gl.UseProgram(g_prog[P_PART]); gl.Uniform1i(0, 0); gl.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, g_pn); }
    glDisable(GL_BLEND);
    // zeitliche Kantenglaettung
    int cu = g_frame & 1; bindT(0, GL_TEXTURE_2D, t_rt[5]); bindT(1, GL_TEXTURE_2D, t_rt[7 - cu]); bindT(2, GL_TEXTURE_2D, t_rt[0]); bindT(3, GL_TEXTURE_2D, t_rt[2]);
    fullscreen(P_TAA, f_taa[cu], g_iw, g_ih);
    // Bloom: herunter, dann weich aufaddiert hinauf
    gl.UseProgram(g_prog[P_BLOOM]);
    for (int k = 0; k < 11; k++) {
        bool up = k > 5; int d = up ? 10 - k : k, s = up ? d + 1 : k - 1, sw = k ? (g_iw / 2) >> s : g_iw, sh = k ? (g_ih / 2) >> s : g_ih;
        bindT(0, GL_TEXTURE_2D, k ? t_rt[8] : t_rt[6 + cu]); if (k) { glTexParameteri(GL_TEXTURE_2D, 0x813C, s); glTexParameteri(GL_TEXTURE_2D, 0x813D, s); }
        gl.Uniform4f(0, 1.f / imx(sw, 1), 1.f / imx(sh, 1), 0, !k); if (up) glEnable(GL_BLEND), glBlendFunc(GL_ONE, GL_ONE);
        gl.BindFramebuffer(GL_FRAMEBUFFER, f_bl[d]); glViewport(0, 0, imx((g_iw / 2) >> d, 1), imx((g_ih / 2) >> d, 1)); glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    glDisable(GL_BLEND); glTexParameteri(GL_TEXTURE_2D, 0x813C, 0); glTexParameteri(GL_TEXTURE_2D, 0x813D, 5);
    bindT(0, GL_TEXTURE_2D, t_rt[6 + cu]); bindT(1, GL_TEXTURE_2D, t_rt[8]);
    fullscreen(P_FINAL, g_target, g_W, g_H);
    g_frame++;
}
static void renderHud() {
    g_f.mis2.w = g_asp; gl.BindBuffer(GL_UNIFORM_BUFFER, g_ubo); gl.BufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(Frame), &g_f);
    gl.BindFramebuffer(GL_FRAMEBUFFER, g_target); glViewport(0, 0, g_W, g_H); glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE);
    gl.BindVertexArray(g_vaoE); bindT(0, GL_TEXTURE_2D, t_font); gl.UseProgram(g_prog[P_HUD]); gl.Uniform1i(0, 0);
    if (g_hn) { upload(g_hud, g_hn * sizeof(Quad)); gl.DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, g_hn); }
    glDisable(GL_BLEND);
}
