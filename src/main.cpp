// main.cpp - Fenster, Eingabe, Ablauf. HADAL: ein 3D-Spiel in exakt 65536 Byte.
#include "base.h"
#include "gl.h"
#include "mesh.h"
#include "world.h"
#include "render.h"
#include "audio.h"
#include "game.h"
#include "hud.h"

static HWND g_wnd; static HDC g_dc; static volatile int g_stage, g_req = -1, g_have = -1; static bool g_focus = true, g_down[256];
static struct Save { u32 magic; int zone, best, diff, res; float sens, vol, mus; Player pl; } g_save;
static const char g_saveName[] = "HADAL.sav";

static void loadSave() { HANDLE h = CreateFileA(g_saveName, GENERIC_READ, 1, 0, OPEN_EXISTING, 0, 0); DWORD n = 0; if (h != INVALID_HANDLE_VALUE) { ReadFile(h, &g_save, sizeof g_save, &n, 0); CloseHandle(h); } if (n != sizeof g_save || g_save.magic != 0x4C444149) return;
    g_saveZone = cl(g_save.zone, 0, 4); g_best = g_save.best; g_diff = g_save.diff % 3u; g_res = g_save.res % 5u; g_sens = cl(g_save.sens, .2f, 3); g_master = sat(g_save.vol); g_musicVol = sat(g_save.mus); }
static void storeSave() { g_save.magic = 0x4C444149; g_save.zone = g_saveZone; g_save.best = g_best; g_save.diff = g_diff; g_save.res = g_res; g_save.sens = g_sens; g_save.vol = g_master; g_save.mus = g_musicVol;
    HANDLE h = CreateFileA(g_saveName, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD n; if (h != INVALID_HANDLE_VALUE) { WriteFile(h, &g_save, sizeof g_save, &n, 0); CloseHandle(h); } }

static DWORD WINAPI loader(void *) {                 // erzeugt Modelle und Zonen im Hintergrund
    FOR(i, COUNT(g_lat)) g_lat[i] = rnd();
    g_noiseD = (u8 *)malloc(128 * 128 * 128 * 4); parallel(128, noiseJob); g_load = .1f; buildMeshes();
    g_stage = 1; while (g_stage < 2) Sleep(1);
    for (;;) { if (g_req != g_have) { int z = g_req; g_load = 0; genZone(z); g_have = z; } Sleep(2); }
}
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_INPUT) { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)b, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && !(r.data.mouse.usFlags & 1)) { g_mdx += r.data.mouse.lLastX; g_mdy += r.data.mouse.lLastY; } }
    if (m == WM_KEYDOWN || m == WM_SYSKEYDOWN) { if (a < 256 && !(b >> 30 & 1)) g_hit[a] = true; if (m == WM_KEYDOWN) return 0; }
    if (m == WM_LBUTTONDOWN) g_hit[VK_LBUTTON] = true; if (m == WM_RBUTTONDOWN) g_hit[VK_RBUTTON] = true;
    if (m == WM_ACTIVATE) { g_focus = LOWORD(a) != 0; if (!g_focus && g_state == ST_PLAY) g_paused = true; }
    if (m == WM_SETCURSOR) { SetCursor(g_state == ST_PLAY && !g_paused ? 0 : LoadCursorA(0, IDC_ARROW)); return 1; }
    if (m == WM_CLOSE) { g_quit = true; return 0; } if (m == WM_SYSCOMMAND && ((a & 0xFFF0) == SC_SCREENSAVE || (a & 0xFFF0) == SC_KEYMENU)) return 0;
    return DefWindowProcA(w, m, a, b);
}
static bool initWindow(int w, int h, bool show) {
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.lpszClassName = "HADAL"; wc.style = CS_OWNDC; wc.hIcon = LoadIconA(GetModuleHandleA(0), MAKEINTRESOURCEA(1)); RegisterClassA(&wc);
    PIXELFORMATDESCRIPTOR pf = { sizeof pf, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, 0, 32 };
    typedef HGLRC (WINAPI *PCC)(HDC, HGLRC, const int *); typedef BOOL (WINAPI *PSI)(int);
    g_wnd = CreateWindowA("HADAL", "HADAL", WS_POPUP | (show ? WS_VISIBLE : 0), 0, 0, w, h, 0, 0, 0, 0); g_dc = GetDC(g_wnd); SetPixelFormat(g_dc, ChoosePixelFormat(g_dc, &pf), &pf);
    HGLRC t = wglCreateContext(g_dc); wglMakeCurrent(g_dc, t); PCC cc = (PCC)wglGetProcAddress("wglCreateContextAttribsARB"); if (!cc) return false;
    static const int at[] = { 0x2091, 4, 0x2092, 3, 0x9126, 1, 0 }; HGLRC c = cc(g_dc, 0, at); if (!c) return false; wglMakeCurrent(g_dc, c); wglDeleteContext(t);
    PSI si = (PSI)wglGetProcAddress("wglSwapIntervalEXT"); if (si) si(1);
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); return loadGL();
}
static float wantScale() { static const float s[5] = { 0, 1.5f, 1, .7f, .5f }; return g_res ? s[g_res] : mn(1, 1440.f / g_H); }
static void beginDive() {                            // Uebergang: Aufruestung waehlen, waehrenddessen naechste Zone berechnen
    Player &p = g_pl; p.score += 1500 + mx(0, 600 - p.time) ; memset(g_en, 0, sizeof g_en); g_worldReady = false; g_picked = false; g_sel = 1; g_req = p.zone + 1; g_load = 0; g_logT = g_msgT = 0; g_lv.on = false;
    static const u8 mxU[U_COUNT] = { 3, 3, 1, 1, 1, 1, 1, 1, 1, 1 }; g_seed = (u32)(g_time * 1000) | 1; FOR(i, 3) { bool ok; do { g_cards[i] = rndi() % U_COUNT; ok = p.up[g_cards[i]] < mxU[g_cards[i]]; FOR(j, i) ok &= g_cards[i] != g_cards[j]; } while (!ok); }
}
static void enterZone(int z) { uploadWorld(); startZone(z); if (z >= g_saveZone || z == 0) {} g_saveZone = z; g_save.pl = g_pl; storeSave(); }
static void toMenu() { g_state = ST_MENU; g_stT = 0; g_song = 5; g_tension = 0; g_deep = .5f; g_engine = 0; g_paused = false; g_sel = 0; g_lv.on = false; memset(g_en, 0, sizeof g_en); g_damage = 0; g_req = 0; if (g_zone) g_worldReady = false; }

#ifdef DEV
#include "dev.h"
#endif

static void frame(float dt) {
    g_time += dt; g_stT += dt; g_dn = g_pn = g_ndl = g_hn = 0; g_damage = mx(0, g_damage - dt * 1.2f); g_msgT -= dt; g_logT -= dt; g_hitMark -= dt; Player &p = g_pl; bool ui3d = true;
    if (g_stage == 1) { uploadMeshes(); g_stage = 2; }
    if (g_have == g_req && g_req >= 0 && !g_worldReady && g_state != ST_DIVE) uploadWorld();
    bool esc = g_hit[VK_ESCAPE];
    switch (g_state) {
    case ST_LOAD: { ui3d = false; float cx = VW() / 2; quad(0, 0, VW(), 1080, vec4(.004f, .012f, .02f, 1)); text(cx, 430, 90, "HADAL", al(cWhite, .4f + .6f * g_load), 1, 40); quad(cx - 200, 590, 400, 3, al(cDim, .4f)); quad(cx - 200, 590, 400 * (g_stage ? .7f + g_load * .3f : g_load * .7f), 3, cCyan); if (g_worldReady) toMenu(); break; }
    case ST_MENU: {
        if (!g_worldReady) { ui3d = false; quad(0, 0, VW(), 1080, vec4(0, .01f, .02f, 1)); }
        static vec3 c; if (g_worldReady && c.x == 0) c = g_st[0].p + vec3(9, 7.5f, 7);
        float a = .75f + .55f * sinf(g_time * .05f); vec3 e = norm(vec3(cosf(a), .34f + .12f * sinf(g_time * .08f), sinf(a))); if (g_worldReady) g_cam.p = c + e * (march(c, e, 12) - .5f); vec3 rt = norm(cross(-e, vec3(0, 1, 0))); g_cam.f = norm(c - rt * 5.f - g_cam.p); g_cam.u = vec3(0, 1, 0); g_cam.fov = 1; g_fade = sat(g_stT * .5f);
        vec3 d = norm(rt - e * .5f + vec3(0, .1f * sinf(g_time * .5f), 0)); g_pl.lamp = true; g_pl.p = c + vec3(0, sinf(g_time * .7f) * .3f, 0); g_aim = c + d * 40.f; if (ui3d) drawWorld(), drawShip(g_pl.p, d, norm(vec3(0, 1, 0) + rt * (.1f * sinf(g_time * .6f))), g_time * 7, .3f);
        int r = drawTitle(); if (r == 1 && g_worldReady) { newGame(); g_saveZone = 0; startZone(0); g_save.pl = g_pl; storeSave(); } if (r == 2) { g_pl = g_save.pl; g_req = g_saveZone; if (g_have != g_req) g_worldReady = false; g_state = ST_DIVE; g_stT = 0; g_picked = true; g_pl.zone = g_saveZone - 1; } break; }
    case ST_PLAY: case ST_DEAD: case ST_WIN: {
        if (esc && g_state == ST_PLAY) g_paused = !g_paused, g_sel = 0, esc = false;
        float s = g_paused ? 0 : dt; if (g_state == ST_PLAY && !g_paused) updPlayer(s); if (!g_paused) updWorld(s);
        if (g_state == ST_DIVE) { beginDive(); ui3d = false; break; }
        updCamera(s + 1e-5f);
#ifdef DEV
        devCamera();
#endif
        g_fade = g_state == ST_DEAD ? mx(.35f, 1 - g_stT * .4f) : sat(g_stT * .6f); drawWorld();
        if (g_state == ST_PLAY) { if (!g_paused) drawHud(); else { int c = drawPause(); if (c == 1) g_paused = false; if (c == 2) toMenu(); } }
        else { if (g_stT - dt <= 0) g_sel = 0, g_best = imx(g_best, 0); int c = drawEnd(g_state == ST_WIN); if (c) { g_best = imx(g_best, (int)p.score); bool w = g_state == ST_WIN; if (w) g_saveZone = 0; storeSave(); if (c == 2 || w) toMenu(); else { int z = p.zone; g_pl = g_save.pl; g_pl.hull = mx(g_pl.hull, 60); startZone(z); } } }
        break; }
    case ST_DIVE: {                                  // Fall durch die Ringe
        float y = -g_stT * 26; p.p = vec3(0, y, 0); p.yaw = g_time * .1f; p.pitch = -.5f; p.lamp = true; float a = g_time * .16f; g_cam.p = p.p + vec3(cosf(a) * 11, 3.5f, sinf(a) * 11); g_cam.f = norm(p.p - vec3(0, 1.1f, 0) - g_cam.p); g_cam.u = vec3(0, 1, 0); g_cam.fov = 1.1f; g_fade = sat(g_stT); g_aim = p.p + vec3(0, -40, 0); g_worldReady = false;
        drawShip(p.p, dirOf(p.yaw, p.pitch), vec3(0, 1, 0), g_time * 20, .8f); 
#ifdef DEV
        if (!argf("noring=", 0))
#endif
        FOR(i, 6) { float Y = flr(y / 34) * 34 + 68 - i * 34.f; draw(M_GATE, mul(trans(vec3(0, Y, 0), 1.7f), rot(0, PI / 2))); light(vec3(0, Y, 0), 44, hex(g_z->glow) * 34 + 6); }
        FOR(i, 260) { float h = hf(i, 3), Y = y + 26 - fmodf(h * 60 - y * .8f, 60), a = i * 2.4f + Y * .05f, r = 5 + hf(i, 7) * 13; part(vec3(cosf(a) * r, Y, sinf(a) * r), i & 3 ? .05f + h * .07f : .5f, i & 3 ? vec3(.5f, .7f, .75f) : hex(g_z->flora[i / 4 % 3]) * .7f, i & 3 ? 2 : 0, .9f); }
        drawDive(g_load); if (g_picked && g_have == g_req && g_stT > 2.5f) { p.zone++; enterZone(p.zone); } break; }
    }
    if (esc && g_state == ST_MENU) g_quit = true;
    if (ui3d && g_stage >= 2) renderScene(); else { gl.BindFramebuffer(GL_FRAMEBUFFER, g_target); glViewport(0, 0, g_W, g_H); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }
#ifdef DEV
    if (argf("nohud=", 0)) g_hn = 0;
#endif
    renderHud(); memset(g_hit, 0, sizeof g_hit); g_mdx = g_mdy = 0; g_mouseMoved = false;
}

extern "C" void __cdecl start() {
    timeBeginPeriod(1); SYSTEM_INFO si; GetSystemInfo(&si); g_cores = imx(1, si.dwNumberOfProcessors - 2); g_seed = 1337;
    int W = GetSystemMetrics(SM_CXSCREEN), H = GetSystemMetrics(SM_CYSCREEN);
#ifdef DEV
    devArgs(W, H);
    bool ok = initWindow(W, H, devShow);
#else
    bool ok = initWindow(W, H, true);
#endif
    if (!ok) { MessageBoxA(0, "HADAL needs a graphics card with OpenGL 4.3 and an up-to-date driver.", "HADAL", MB_ICONERROR); ExitProcess(1); }
    g_x = (u32 *)malloc(4 << 24); g_v = (Vtx *)malloc(sizeof(Vtx) << 21); g_tv = (Vtx *)malloc(sizeof(Vtx) * 2200000); g_tx = (u32 *)malloc(4 * 13200000); g_w.d = (float *)malloc(4 * GX * GY * GZ); g_half = (float *)malloc(4 * GX * GY * GZ / 8); g_cell = (int *)malloc(4 * GX * GY * GZ); g_sm.g.d = (float *)malloc(4 << 24); g_lv0 = (vec4 *)calloc(LX * LY * LZ, 16); g_lv1 = (vec4 *)calloc(LX * LY * LZ, 16); g_reach = (u16 *)malloc(GX * GY * GZ / 4); g_que = (u32 *)malloc(GX * GY * GZ / 2); g_fl = (Inst *)malloc(sizeof(Inst) * 24000); g_up = (Inst *)malloc(sizeof(Inst) * (MAXI + 2100));
    g_iw = g_ih = 64; loadSave(); initFont(); initRender(); g_W = W; g_H = H; float sc = wantScale(); setRes(W, H, sc); initAudio();
#ifdef DEV
    if (devTarget(W, H)) { CreateThread(0, 0, loader, 0, 0, 0); devRun(); ExitProcess(0); }
#endif
    startAudio(); g_req = 0; CreateThread(0, 0, loader, 0, 0, 0);
    LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a); float slow = 0, autoS = sc; int lastRes = g_res;
    while (!g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
        QueryPerformanceCounter(&b); float dt = (float)(b.QuadPart - a.QuadPart) / f.QuadPart; a = b;
        FOR(i, 256) g_key[i] = g_focus && GetAsyncKeyState(i) < 0;
        POINT c; GetCursorPos(&c); static POINT o; g_mouseMoved = c.x != o.x || c.y != o.y; o = c; g_mxp = c.x * 1080.f / H; g_myp = c.y * 1080.f / H; bool grab = g_focus && g_state == ST_PLAY && !g_paused; static bool was; if (grab) { SetCursorPos(W / 2, H / 2); if (!was) g_mdx = g_mdy = 0; } if (was != grab) { was = grab; SendMessageA(g_wnd, WM_SETCURSOR, 0, 0); }
        // automatische Aufloesung: bei dauerhaft unter 50 Bildern/s schrittweise senken
        if (g_state == ST_PLAY && !g_paused) { slow = mx(0, slow + (dt > .021f ? 1.f : -.6f)); if (slow > 70 && !g_res && autoS > .4f) { autoS *= .82f; setRes(W, H, autoS); slow = 0; } }
        if (g_res != lastRes) { lastRes = g_res; autoS = wantScale(); setRes(W, H, autoS); }
        frame(mn(dt, .04f)); SwapBuffers(g_dc); if (!g_focus) Sleep(30);
    }
    storeSave(); ExitProcess(0);
}
