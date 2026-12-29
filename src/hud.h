// hud.h - Anzeigen, Karten, Menues. Virtuelle Hoehe 1080, Breite nach Seitenverhaeltnis
#pragma once
static float VW() { return 1080 * g_asp; }
static void quad(float x, float y, float w, float h, vec4 c, float t = 1, float a = 0, float b = 0, float d = 0) { if (g_hn < MAXHUD) { float W = 1 / VW(), H = 1 / 1080.f; Quad q = { x * W, y * H, w * W, h * H, 0, 0, 1, 1, c, t, a, b, d }; g_hud[g_hn++] = q; } }
static int nextCh(const char *&s) { int c = (u8)*s++; if (c >= 0xC2) c = (c & 3) << 6 | (*s++ & 63); return c; }
static float textW(const char *s, float sz, float sp = 0, const char *end = 0) { float w = 0; while (*s && s != end) w += g_glyphW[nextCh(s)] * sz * 1.391f + sp; return w; }
static void text(float x, float y, float sz, const char *s, vec4 c, int al = 0, float sp = 0, const char *end = 0) {   // al: 0 links, 1 mittig, 2 rechts
    if (al) x -= textW(s, sz, sp, end) * al * .5f; float q = sz * 1.391f;
    while (*s && s != end && g_hn < MAXHUD) { int k = nextCh(s); if (k > 32) { quad(x - q / 16, y - q / 16, q, q, c, 0); Quad &g = g_hud[g_hn - 1]; g.u0 = (k & 15) / 16.f; g.v0 = (k / 16 - 2) / 16.f; g.u1 = g.u0 + 1 / 16.f; g.v1 = g.v0 + 1 / 16.f; } x += g_glyphW[k] * q + sp; }
}
static float para(float x, float y, float w, float sz, const char *s, vec4 c, int maxCh = 9999, int al = 0) {   // Blocktext mit Umbruch
    const char *line = s, *sp = 0, *p = s; int n = 0;
    while (1) {
        const char *q = p; bool stop = !*p || n >= maxCh; if (stop || (*p == ' ')) { if (textW(line, sz, 0, p) > w && sp) { text(x, y, sz, line, c, al, 0, sp); y += sz * 1.35f; line = sp + 1; } sp = p; }
        if (stop) { text(x, y, sz, line, c, al, 0, p); return y + sz * 1.35f; } nextCh(q); p = q; n++;
    }
}
static const vec4 cWhite(.86f, .95f, .96f, 1), cCyan(.35f, .88f, 1, 1), cDim(.68f, .84f, .88f, .9f), cRed(1, .32f, .22f, 1), cGreen(.35f, 1, .6f, 1), cGold(1, .78f, .35f, 1);
static vec4 al(vec4 c, float a) { c.w *= sat(a); return c; }
static char g_buf[256]; static const char *fmt(const char *f, ...) { static int k; static char b[8][128]; k = (k + 1) & 7; va_list a; va_start(a, f); wvsprintfA(b[k], f, a); va_end(a); return b[k]; }

static void marker(vec3 p, vec4 c, const char *name, float sz) {   // Weltmarkierung, am Rand festgehalten
    vec4 q = xf(g_f.cVP, p); bool back = q.w < .1f; float iw = 1 / mx(ab(q.w), .1f), x = q.x * iw, y = q.y * iw; if (back) x = -x, y = -1; float m = mx(ab(x) / .9f, ab(y) / .8f); bool edge = m > 1 || back; if (edge) x /= m, y /= m;
    x = (x * .5f + .5f) * VW(); y = (.5f - y * .5f) * 1080; quad(x - sz / 2, y - sz / 2, sz, sz, al(c, edge ? .6f : 1), 3); if (name) { text(x, y + sz * .6f, 17, fmt("%d m", (int)dist(p, g_pl.p)), c, 1); if (!edge) text(x, y - sz * .6f - 20, 16, name, c, 1, 2); }
}
static int depthDM() { const ZoneDef &z = *g_z; return (int)(lerp((float)z.depth1, (float)z.depth0, sat((g_pl.p.y - (g_zone == 4 ? 50 : 40)) / 140)) * 10) + (g_zone == 4 ? 6 : 0); }

static void drawHud() {
    Player &p = g_pl; float W = VW(), cx = W / 2; float maxE = 100.f + p.up[U_ENERGY] * 50, maxH = 100.f + p.up[U_HULL] * 50, h = p.hull / maxH, e = p.energy / maxE, in = sat(g_stT - .5f);
    if (g_fpv) {                                             // Cockpit: Bullauge mit Schraubenkranz und Streben
        float R = W * .62f; quad(cx - R, 540 - R, R * 2, R * 2, vec4(.012f, .018f, .024f, 1), 2, 0, 1, .27f); quad(cx - R * .735f, 540 - R * .735f, R * 1.47f, R * 1.47f, vec4(.12f, .16f, .19f, 1), 2, 0, 1, .012f); quad(cx - R * .73f, 540 - R * .73f, R * 1.46f, R * 1.46f, vec4(.03f, .045f, .055f, 1), 2, 0, 1, .045f);
        FOR(i, 40) { float a = i * PI / 20 + .08f, x = cx + cosf(a) * R * .79f, y = 540 + sinf(a) * R * .79f; quad(x - 11, y - 11, 22, 22, vec4(.09f, .12f, .14f, 1), 5, .22f); quad(x - 7, y - 8, 9, 9, vec4(.4f, .5f, .55f, .7f), 5, 1); }
    }
    // Fadenkreuz
    vec4 cc = al(g_aimE ? cRed : cWhite, .85f * in); quad(cx - 2.5f, 537.5f, 5, 5, cc, 5, .3f); FOR(i, 3) quad(cx - 22, 518, 44, 44, al(cc, .7f), 2, i / 3.f + .06f, i / 3.f + .27f, .09f);
    if (g_damage > .02f) { vec3 d = g_from - p.p; float a = 1 - atan2f(dot(d, g_earR), dot(d, dirOf(p.yaw, p.pitch))) / (2 * PI); a -= flr(a); FOR(i, 3) quad(cx - 130, 410, 260, 260, al(cRed, g_damage * 2), 2, a + i - 1.07f, a + i - .93f, .07f); }   // Richtung des Treffers
    if (g_hitMark > 0) quad(cx - 34, 506, 68, 68, al(cRed, g_hitMark * 4), 2, 0, 1, .06f);
    // Huelle und Energie als Boegen
    float x = 62, y = 842; vec4 hc = h > .5f ? cGreen : h > .3f ? cGold : cRed; if (h < .3f) hc.w = .6f + .4f * sinf(g_time * 9);
    quad(x - 20, y - 20, 216, 216, vec4(0, .03f, .04f, .5f * in), 5, .35f); quad(x, y, 176, 176, al(cDim, .25f * in), 2, 0, .75f, .11f); quad(x, y, 176, 176, al(hc, in), 2, 0, .75f * h, .11f);
    quad(x + 16, y + 16, 144, 144, al(cDim, .25f * in), 2, 0, .75f, .1f); quad(x + 16, y + 16, 144, 144, al(cCyan, in), 2, 0, .75f * e, .1f);
    text(x + 88, y + 58, 50, fmt("%d", (int)(p.hull + .99f)), al(hc, in), 1); text(x + 88, y + 106, 17, "HULL", al(cDim, in), 1, 3);
    text(x + 194, y + 122, 20, fmt("ENERGY %d", (int)p.energy), al(cCyan, in), 0, 2); text(x + 194, y + 148, 20, p.lamp ? "LIGHT ON" : "LIGHT OFF", al(p.lamp ? cGold : cDim, in), 0, 2);
    // Tiefe
    int d = depthDM(); text(W - 62, 900, 64, fmt(d >= 10000 ? "%d,%03d.%d" : "%d%03d.%d", d / 10000, d / 10 % 1000, d % 10) + (d < 10000), al(cWhite, in), 2); text(W - 62, 966, 19, "METERS DEEP", al(cDim, in), 2, 4); text(W - 62, 992, 19, g_z->name, al(cCyan, in), 2, 4);
    // Kompass
    float cw = 520; FOR(i, 24) { float a = i * PI / 12 + p.yaw; a -= flr(a / (2 * PI) + .5f) * 2 * PI; if (ab(a) < 1.15f) { float X = cx + a / 1.15f * cw / 2; static const char *const nm[4] = { "N", "E", "S", "W" }; float f = 1 - ab(a) / 1.2f; if (i % 6 == 0) text(X, 34, 22, nm[i / 6], al(cWhite, f * in), 1); else quad(X - 1, 42, 2, 9, al(cDim, f * in)); } }
    // Echos
    if (g_zone < 4) FOR(i, 3) { quad(W - 176 + i * 40, 38, 32, 32, al(i < p.echoes ? cGreen : cDim, i < p.echoes ? in : .5f * in), 3); }
    else if (g_lv.on && g_lv.dead == 0) { auto &L = g_lv; text(cx, 74, 19, "LEVIATHAN", al(cRed, 1), 1, 9); FOR(i, LCORE) { quad(cx - 260 + i * 105, 104, 100, 7, al(cDim, .3f)); quad(cx - 260 + i * 105, 104, sat(L.core[i] / 85) * 100, 7, cRed); } if (!L.cores) { quad(cx - 260, 104, 520, 7, vec4(.2f, .02f, .05f, 1)); quad(cx - 260, 104, sat(L.hp / 450) * 520, 7, vec4(1, .3f, .7f, 1)); } }
    // Markierungen der georteten Objekte
    FOR(i, COUNT(g_en)) { Ent &t = g_en[i]; if (t.seen <= 0 || !t.type) continue; vec4 c = al(t.type == E_ECHO ? cCyan : t.type <= E_MINE ? cRed : cGreen, mn(t.seen * .5f, 1) * in); if (t.type == E_ECHO) marker(t.p, c, "ECHO", 30); else if (dist(t.p, p.p) < 110) marker(t.p, al(c, .8f), 0, t.type <= E_MINE ? 20.f : 13.f); }
    if (g_zone < 4 && g_gateOpen) marker(g_gate, al(cGreen, in), "SEAL", 34);
    // Meldungen
    if (g_msgT > 0) text(cx, 236, 34, g_msg, al(cWhite, mn(g_msgT, 1)), 1, 5);
    if (g_logT > 0 && g_log) { float a = mn(g_logT, 1); const char *s = g_log; int n = 0; while (s[n] != '/') n++; quad(0, 470, 640, 250, vec4(0, .04f, .05f, .75f * a), 6); quad(62, 486, 3, 200, al(cCyan, a)); text(84, 484, 20, g_log, al(cCyan, a), 0, 3, g_log + n - 1); para(84, 524, 460, 26, g_log + n + 2, al(cWhite, a), (int)((15 - g_logT) * 34)); }
    else if (g_zone == 0 && p.echoes == 0 && g_stT < 34) { static const char *const hint[6] = { "MOUSE: STEER    W A S D: THRUST", "SPACE / C: RISE / SINK    SHIFT: BOOST", "RIGHT MOUSE: SONAR REVEALS ECHOES AND PREDATORS", "LEFT MOUSE: TORPEDO    Q: SHOCKWAVE", "F: LIGHTS OFF MAKES YOU HARDER TO SPOT    V: COCKPIT", "RECOVER THREE ECHOES TO OPEN THE SEAL" }; float t = (g_stT - 4) / 5; if (t > 0) { int i = (int)t; t -= i; text(cx, 1022, 22, hint[i], al(cWhite, mn(t, 1 - t) * 6), 1, 3); } }
}

// ---- Menues ----
static int g_sel, g_saveZone; static float g_mxp, g_myp; static bool g_mouseMoved; static int g_best, g_res; static int g_cards[3]; static bool g_picked, g_quit;
static bool hot(int i, float x, float y, float w, float h) { bool in = g_mxp > x && g_mxp < x + w && g_myp > y && g_myp < y + h; if (in && g_mouseMoved && g_sel != i) g_sel = i, sfx(S_UI, .6f); return in && g_hit[VK_LBUTTON]; }
static int menuList(const char *const *it, int n, float x, float y, int align) {   // liefert gewaehlten Punkt oder -1
    if (g_hit[VK_DOWN] || g_hit['S']) g_sel = (g_sel + 1) % n, sfx(S_UI, .6f); if (g_hit[VK_UP] || g_hit['W']) g_sel = (g_sel + n - 1) % n, sfx(S_UI, .6f); g_sel = imn(g_sel, n - 1); int r = -1;
    FOR(i, n) { float Y = y + i * 50, X = align ? x - 300 : x - 20; if (hot(i, X, Y - 8, 600, 48)) r = i; bool s = i == g_sel; if (s) quad(align ? x - 300 : x - 34, Y - 5, 600, 44, vec4(.1f, .6f, .7f, .28f), 4); text(x, Y, 28, it[i], s ? cWhite : cDim, align, s ? 4.f : 3.f); }
    if (g_hit[VK_RETURN]) r = g_sel; if (r >= 0) sfx(S_SEL, .8f); return r;
}
static const char *bar(const char *n, float v) { return fmt("%s   < %d >", n, (int)(v * 100 + .5f)); }
static float cyc(float v, int d, float lo, float hi) { v += d * .1f; return v > hi + .01f ? lo : v < lo - .01f ? hi : v; }
static int adj(int i, int chosen) { int d = 0; if (g_sel == i) d = (g_hit[VK_RIGHT] || g_hit['D']) - (g_hit[VK_LEFT] || g_hit['A']); if (chosen == i) d = 1; if (d) sfx(S_UI, .6f); return d; }
static void options(int first, int ch) {             // gemeinsame Einstellzeilen ab Menuepunkt first
    int d; if ((d = adj(first, ch)) != 0) g_sens = cyc(g_sens, d, .2f, 3); if ((d = adj(first + 1, ch)) != 0) g_master = cyc(g_master, d, 0, 1); if ((d = adj(first + 2, ch)) != 0) g_musicVol = cyc(g_musicVol, d, 0, 1); if ((d = adj(first + 3, ch)) != 0) g_res = (g_res + d + 5) % 5;
}
static const char *const g_resN[5] = { "GRAPHICS   < AUTO >", "GRAPHICS   < ULTRA 150% >", "GRAPHICS   < 100% >", "GRAPHICS   < 70% >", "GRAPHICS   < 50% >" };
static const char *const g_diffN[3] = { "DIFFICULTY   < CALM >", "DIFFICULTY   < NORMAL >", "DIFFICULTY   < HADAL >" };

static int drawTitle() {                             // liefert 1 = neu, 2 = fortsetzen
    float t = g_stT, W = VW(); quad(0, 0, W * .62f, 1080, vec4(0, .015f, .03f, .8f), 6); text(120, 170, 190, "HADAL", al(cWhite, t * .5f), 0, 34); text(132, 382, 24, "65,536 BYTES UNDER THE SEA", al(cCyan, t * .5f - .4f), 0, 9);
    const char *it[8]; int n = 0, r = 0; it[n++] = "NEW DIVE"; it[n++] = g_saveZone ? fmt("CONTINUE: %s", g_zones[g_saveZone].name) : "CONTINUE: NO SAVED DIVE"; it[n++] = g_diffN[g_diff]; it[n++] = bar("MOUSE", g_sens); it[n++] = bar("VOLUME", g_master); it[n++] = bar("MUSIC", g_musicVol); it[n++] = g_resN[g_res]; it[n++] = "QUIT";
    int c = menuList(it, n, 132, 500, 0); int d = adj(2, c); if (d) g_diff = (g_diff + d + 3) % 3; options(3, c); if (c == 0) r = 1; if (c == 1 && g_saveZone) r = 2; if (c == 7) g_quit = true;
    if (g_best) text(132, 960, 20, fmt("BEST SCORE %d", g_best), cGold, 0, 3); return r;
}
static int drawPause() {                             // 1 = weiter, 2 = Hauptmenue
    float cx = VW() / 2; quad(0, 0, VW(), 1080, vec4(0, .02f, .03f, .6f)); text(cx, 220, 64, "PAUSED", cWhite, 1, 20); const char *it[6] = { "RESUME", bar("MOUSE", g_sens), bar("VOLUME", g_master), bar("MUSIC", g_musicVol), g_resN[g_res], "ABANDON DIVE" };
    int c = menuList(it, 6, cx, 380, 1); options(1, c); text(cx, 780, 20, "W A S D  THRUST    SPACE / C  RISE / SINK    SHIFT  BOOST    F  LIGHTS    V  COCKPIT", cDim, 1, 2); text(cx, 812, 20, "LEFT MOUSE  TORPEDO    RIGHT MOUSE / E  SONAR    Q  SHOCKWAVE", cDim, 1, 2); return c == 0 ? 1 : c == 5 ? 2 : 0;
}
static void drawDive(float load) {
    float cx = VW() / 2, t = g_stT; text(cx, 120, 26, "NEXT ZONE", al(cDim, t), 1, 8); text(cx, 156, 62, g_zones[g_pl.zone + 1].name, al(cWhite, t), 1, 14);
    if (!g_picked) { text(cx, 262, 24, "CHOOSE AN UPGRADE", al(cCyan, t - .5f), 1, 5); FOR(i, 3) { float x = cx - 570 + i * 390, y = 640; if (g_hit[VK_RIGHT] || g_hit[VK_LEFT]) {} bool ck = hot(i, x, y, 360, 230); if (g_hit['1' + i]) g_sel = i, ck = true; bool s = g_sel == i; quad(x, y, 360, 230, vec4(0, s ? .16f : .05f, s ? .2f : .07f, .72f * sat(t))); quad(x, y, 360, 3, al(s ? cCyan : cDim, t)); int u = g_cards[i]; text(x + 180, y + 40, 32, g_upName[u], al(s ? cWhite : cDim, t), 1, 2); para(x + 180, y + 104, 300, 22, g_upDesc[u], al(cDim, t), 999, 1); text(x + 180, y + 192, 18, fmt("[ %d ]", i + 1), al(cCyan, t), 1); if ((ck || (s && g_hit[VK_RETURN])) && t > .8f) { g_picked = true; g_stT = mx(g_stT, 1); g_pl.up[u]++; sfx(S_SEL, 1); g_pl.hull = u == U_HULL ? 9999 : g_pl.hull + 35; } }
        if (g_hit[VK_RIGHT] || g_hit['D']) g_sel = (g_sel + 1) % 3, sfx(S_UI, .6f); if (g_hit[VK_LEFT] || g_hit['A']) g_sel = (g_sel + 2) % 3, sfx(S_UI, .6f); }
    else text(cx, 262, 22, "DESCENDING", al(cCyan, .6f + .4f * sinf(g_time * 5)), 1, 5);
    quad(cx - 200, 1010, 400, 3, al(cDim, .4f)); quad(cx - 200, 1010, 400 * load, 3, cCyan);
}
static int drawEnd(bool win) {                       // 1 = nochmal, 2 = Hauptmenue
    float cx = VW() / 2, t = g_stT - (win ? 3 : 1.5f); Player &p = g_pl; if (t < 0) return 0; quad(0, 0, VW(), 1080, vec4(0, .01f, .02f, .62f * sat(t)));
    text(cx, 170, 74, win ? "SILENCE" : "LOST TO THE DEEP", al(win ? cGreen : cRed, t), 1, 16);
    if (win) para(cx, 290, 1000, 27, "The heartbeat stops. For the first time since 1964 the seabed is silent. Then, from far deeper down, a second one answers.", al(cWhite, t - 1), (int)(mx(0, t - 1) * 30), 1);
    text(cx, 440, 24, fmt("DEPTH REACHED   %d m", depthDM() / 10), al(cWhite, t), 1, 3); text(cx, 478, 24, fmt("KILLS   %d      TIME   %d:%02d", p.kills, (int)p.time / 60, (int)p.time % 60), al(cWhite, t), 1, 3); text(cx, 516, 30, fmt("SCORE   %d", (int)p.score), al(cGold, t), 1, 4); if ((int)p.score >= g_best) text(cx, 556, 20, "NEW BEST SCORE", al(cGold, t - .5f), 1, 5);
    if (win) { text(cx, 900, 20, "HADAL. World, creatures, sound and voice from 65,536 bytes.", al(cDim, t - 2), 1, 1); }
    if (t < .8f) return 0; const char *it[2] = { win ? "NEW DIVE" : "RESTART ZONE", "MAIN MENU" }; int c = menuList(it, 2, cx, 660, 1); return c + 1;
}
