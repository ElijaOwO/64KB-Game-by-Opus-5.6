// game.h - Spiellogik: Tauchboot, Gegner, Projektile, Echos, Siegel, Leviathan
#pragma once
enum { E_NONE, E_VIPER, E_ANGLER, E_JELLY, E_SQUID, E_GUARD, E_MINE, E_LEV, E_ECHO, E_CELL, E_NANO, E_TORP, E_SHOT, E_ORB };
enum { ST_LOAD, ST_MENU, ST_PLAY, ST_DIVE, ST_DEAD, ST_WIN };
struct Ent { int type, st, node; vec3 p, v, d, home; float hp, t, a, r, flash, seen, stun, cd; };
static Ent g_en[320];
enum { U_HULL, U_ENERGY, U_REGEN, U_TWIN, U_HOMING, U_ARMOR, U_SPEED, U_SILENT, U_EMP, U_MAGNET, U_COUNT };
static const char *const g_upName[U_COUNT] = { "TITANIUM HULL", "EXTRA CELLS", "THERMAL REACTOR", "TWIN TUBES", "SEEKER HEADS", "CERAMIC ARMOR", "TURBINE", "WHISPER SONAR", "SHOCKWAVE+", "MAGNETIC ARM" };
static const char *const g_upDesc[U_COUNT] = { "+50 hull, full repair", "+50 energy", "Energy recharges 60% faster", "Two torpedoes per shot", "Torpedoes track targets", "30% less damage taken", "25% faster", "Sonar no longer attracts predators", "Wider, at half the energy cost", "Pulls in pickups, +50% effect" };

struct Player { vec3 p, v; float yaw, pitch, roll, hull, energy, cd, sonCd, empCd, inv, shake, prop, boost, thr; int up[U_COUNT], echoes, kills, zone, side; float time, score; bool lamp; };
static Player g_pl; static int g_state = ST_LOAD; static float g_stT, g_timeScale = 1; static int g_diff = 1;
static bool g_paused, g_gateOpen, g_fpv; static float g_empR = -1; static vec3 g_empP;
static const char *g_msg; static float g_msgT; static const char *g_log; static float g_logT; static int g_logN;
static bool g_key[256], g_hit[256]; static float g_mdx, g_mdy; static float g_sens = 1;
static vec3 g_aim; static bool g_aimE; static float g_hitMark; static int g_logs;

struct Fx { vec3 p, v, c; float s, t, life, grow; int type; }; static Fx g_fx[1800]; static int g_fxi;
static void fx(vec3 p, vec3 v, float s, vec3 c, float life, int type = 0, float grow = 0) { Fx f = { p, v, c, s, life, life, grow, type }; g_fx[g_fxi = (g_fxi + 1) % COUNT(g_fx)] = f; }
static void burst(vec3 p, vec3 c, int n, float sp, float s, float life) { FOR(i, n) fx(p, rndDir() * (sp * rnd(.2f, 1)), s * rnd(.5f, 1.4f), c, life * rnd(.5f, 1.2f)); }
static void say2(int v, const char *m, float t = 4) { g_msg = m; g_msgT = t; if (v >= 0) say(v); }

static const char *const g_logText[12] = {
    "FREIGHTER OSTWIND, 1964 / The sounder shows a seabed where there should be none. Now that seabed is rising. We are sending a distress call.",
    "BUOY 7 / Something has been transmitting from the deep since 1964. Every 65.536 seconds. The instrument is not faulty.",
    "DIVER M. / All the fish are swimming in the same direction. Up.",
    "HADAL-1, DAY 12 / The gardens glow in time with the signal. Lena says they are breathing. I have stopped laughing about it.",
    "HADAL-1, DAY 19 / Light draws them in. Sound wakes them. We now dive dark and silent.",
    "HADAL-1, DAY 23 / Behind the jellyfish lies a seal. Metal, older than any metal. It answered our sonar.",
    "HADAL-1, DAY 31 / The smokers stand in rows. Nobody says it out loud: someone planted them.",
    "HADAL-1, DAY 34 / Drill core: scales. Four kilometres down, layer upon layer, twelve metres thick.",
    "HADAL-1, DAY 40 / We measured the rhythm. It is getting faster. It is a heartbeat.",
    "HADAL-1, DAY 47 / A city. Pillars for beings without hands. The wardens still run. They guard nothing from us. They guard us from it.",
    "HADAL-1, DAY 52 / Lena reads the glyphs: SHE SLEEPS AS LONG AS NO ONE CALLS. We have been calling for forty days.",
    "HADAL-1, DAY 58 / The last seal was already open when we arrived. It had been opened from below.",
};

static bool los(vec3 a, vec3 b) { vec3 d = b - a; float l = len(d); return march(a, d * (1 / (l + .01f)), l, .1f) > l - .6f; }
static Ent *spawn(int type, vec3 p, float hp, float r) { FOR(i, COUNT(g_en)) if (!g_en[i].type) { Ent &e = g_en[i]; e = {}; e.type = type; e.p = e.home = p; e.hp = hp; e.r = r; e.a = rnd() * 6; e.d = norm(vec3(rnd(-1, 1), 0, rnd(-1, 1))); e.t = rnd(); return &e; } return &g_en[COUNT(g_en) - 1]; }
static void aggro(vec3 p, float r) { FOR(i, COUNT(g_en)) { Ent &e = g_en[i]; if (e.type >= E_VIPER && e.type <= E_GUARD && e.type != E_JELLY && !e.st && dist(e.p, p) < r) e.st = 1, e.t = 0; } }

static float g_whale; static vec3 g_from;
static void hurt(float d, vec3 from) {
    Player &p = g_pl; if (p.inv > 0 || g_state != ST_PLAY) return; g_from = from;
    d *= p.up[U_ARMOR] ? .7f : 1; d *= g_diff ? g_diff == 2 ? 1.4f : 1 : .55f; float o = p.hull; p.hull -= d; p.inv = .35f; p.shake = mn(p.shake + d * .03f, 1); g_damage = mn(g_damage + d * .04f, 1); p.v += norm(p.p - from) * mn(d * .5f, 9); sfx(d > 9 ? S_HIT : S_THUD, .9f, rnd(.8f, 1));
    float m = 100.f + p.up[U_HULL] * 50; if (o > m * .3f && p.hull <= m * .3f && p.hull > 0) say2(V_HULL, "WARNING: HULL CRITICAL"), sfx(S_ALARM, .7f);
    if (p.hull <= 0) { p.hull = 0; g_state = ST_DEAD; g_stT = 0; say(V_DEAD); sfx(S_BOOM, 1.4f, .8f); sfx(S_GLASS, 1); burst(p.p, vec3(1, .6f, .3f) * 3, 90, 14, .5f, 2); }
}
static void explode(vec3 p, float r, float dmg, bool hurtsPlayer);

// ---- Leviathan ----
enum { LSEG = 22, LCORE = 5 };
static struct { vec3 p[LSEG + 2], d; float hp, core[LCORE], t, jaw, flash, cflash[LCORE], roll, spit, dead; int st, cores, wave; bool on, scripted; } g_lv;
static vec3 coreP(int i) { int s = 3 + i * 4; vec3 d = norm(g_lv.p[s - 1] - g_lv.p[s + 1]); return g_lv.p[s] + cross(d, norm(cross(vec3(0, 1, 0), d))) * 2.9f; }
static float segS(int i) { return i < 4 ? .85f + i * .05f : 1.02f - (i - 4) * .036f; }
static void levInit(vec3 p, vec3 d) { memset(&g_lv, 0, sizeof g_lv); g_lv.on = true; g_lv.d = d; FOR(i, LSEG + 2) g_lv.p[i] = p - d * (i * 5.2f); g_lv.hp = 450; g_lv.cores = LCORE; FOR(i, LCORE) g_lv.core[i] = 85; }
static void levBody() { for (int i = 1; i < LSEG + 2; i++) { float s = 5.2f * segS(i); g_lv.p[i] = g_lv.p[i - 1] + norm(g_lv.p[i] - g_lv.p[i - 1]) * s; } }

static void kill(Ent &e) {
    Player &p = g_pl; vec3 c = e.type == E_JELLY ? hex(g_z->flora[0]) * 2 : e.type == E_GUARD ? vec3(.3f, 1.4f, 1) : vec3(.9f, .25f, .2f);
    burst(e.p, c, 26, 8, .35f, 1.2f); FOR(i, 7) fx(e.p, rndDir() * 2, e.r * .8f, e.type == E_GUARD ? vec3(.03f) : vec3(.10f, .02f, .03f), 2.4f, 1, 1.2f);
    static const u8 sc[8] = { 0, 10, 40, 15, 35, 60, 5, 0 }; p.score += sc[e.type] * 10; p.kills++; g_hitMark = .4f; sfx3(e.type == E_GUARD ? S_BOOM : S_BITE, e.p, 1, e.type == E_VIPER ? 1.4f : .7f);
    if (e.type == E_JELLY) { sfx3(S_ZAP, e.p, 1); fx(e.p, 0, 1, hex(g_z->flora[0]) * 1.5f, .7f, 4, 12); explode(e.p, 7, 0, false); }
    int ty = e.type; vec3 q = e.p; e.type = E_NONE; float k = rnd(); if (ty != E_MINE && ty != E_JELLY && k < (ty == E_VIPER ? .22f : .8f)) spawn(k < .1f || (ty != E_VIPER && k < .4f) ? E_NANO : E_CELL, q, 1, .5f);
}
static void hitEnt(Ent &e, float dmg) { e.hp -= dmg; e.flash = 1; g_hitMark = mx(g_hitMark, .2f); if (!e.st) e.st = 1, e.t = 0; aggro(e.p, 18); if (e.hp <= 0) { if (e.type == E_MINE) { vec3 q = e.p; e.type = E_NONE; explode(q, 10, 60, true); } else kill(e); } else sfx3(S_THUD, e.p, .7f, 1.5f); }
static void explode(vec3 q, float r, float dmg, bool hp) {
    if (dmg > 0) { sfx3(S_BOOM, q, dmg > 30 ? 1.5f : .8f, dmg > 30 ? .8f : 1.3f); burst(q, vec3(1, .55f, .2f) * 3, dmg > 30 ? 60 : 14, dmg > 30 ? 16 : 7, .3f, .9f); fx(q, 0, r * .25f, 1, dmg > 30 ? .8f : .35f, 5, r * .8f); if (dmg > 30) g_wave = q, g_waveR = 0, g_waveS = 1; fx(q, 0, r * .8f, vec3(1.6f, 1, .5f), .22f); FOR(i, dmg > 30 ? 46 : 6) fx(q + rndDir() * (r * .2f), rndDir() * (r * rnd(.3f, 1)) + vec3(0, 2, 0), rnd(.05f, .3f), vec3(.45f, .6f, .65f), rnd(1, 2.6f), 2, .06f); g_pl.shake = mn(1, g_pl.shake + r * .03f / (1 + dist(q, g_pl.p) * .08f)); }
    FOR(i, COUNT(g_en)) { Ent &e = g_en[i]; if (e.type >= E_VIPER && e.type <= E_MINE && dist(e.p, q) < r + e.r) { if (dmg > 0) hitEnt(e, dmg); else e.stun = 2.5f; } }
    if (hp && dist(q, g_pl.p) < r) hurt(dmg * .6f * (1 - dist(q, g_pl.p) / r * .6f), q);
}

static void startZone(int zi) {
    Player &p = g_pl; memset(g_en, 0, sizeof g_en); memset(g_fx, 0, sizeof g_fx); const ZoneDef &z = g_zones[zi]; g_seed = 5555 + zi * 77 + (u32)(g_time * 1000);
    p.zone = zi; p.p = g_start; p.v = vec3(0, -3, 0); p.pitch = -.15f; p.inv = 2; p.echoes = 0; g_gateOpen = false; g_son = g_empR = -1; g_logs = zi * 3; g_lv.on = false; g_logT = 0;
    if (!zi) p.p = vec3(WS.x / 2, 168, WS.z / 2); vec3 t = zi == 4 ? vec3(WS.x / 2, 100, WS.z / 2) : g_n[g_echoNode[0]].p; p.yaw = atan2f(t.x - p.p.x, t.z - p.p.z); g_start = p.p; g_whale = PI / 2 - p.yaw - .55f;
    float k = g_diff == 2 ? 1.35f : g_diff ? 1 : .75f;
    static const u8 ty[6] = { E_VIPER, E_ANGLER, E_JELLY, E_SQUID, E_GUARD, E_MINE }; static const u8 hp[6] = { 18, 80, 30, 55, 95, 1 }; static const float rad[6] = { .8f, 1.8f, 1.7f, 1.4f, 1.9f, 1.4f };
    if (zi < 4) FOR(i, 3) { int n = g_echoNode[i]; vec3 q, o; bool ok = false; for (int k = 0; k < 60 && !ok; k++) { o = !zi && !i ? g_st[0].p + vec3(rnd(-15, 15), 10, rnd(-15, 15)) : freeAt(n, 3); q = floorAt(o) + vec3(0, 2, 0); ok = g_reach[cellOf(o)] != 0xFFFF && g_reach[cellOf(q + vec3(0, 1.5f, 0))] != 0xFFFF && solid(q + vec3(0, 1, 0)) > 2 && (zi || i || dist(q, g_st[0].p) < 17); } if (!ok) q = g_n[n].p; spawn(E_ECHO, q, 1, .8f)->node = i; }
    FOR(j, 6) FOR(i, (int)((&z.viper)[j] * k + .5f)) {
        int n = 1 + rndi() % (g_nn - 1); vec3 q = freeAt(n, rad[j] + 1.5f); if (!zi) q.y += rnd(0, 30);
        if (zi < 4 && i < 6 && (j == 0 || j == 1 || j == 4) && i % 2 == 0) { vec3 h = g_en[i / 2].p; FOR(c, 30) { q = h + vec3(rnd(-16, 16), rnd(3, 11), rnd(-16, 16)); if (solid(q) > rad[j] + 1 && dist(q, h) > 8) break; } }   // Wachen am Echo
        if (dist(q, p.p) < 45) q = freeAt(g_nn - 1, 3); if (j == 1) q = floorAt(q) + vec3(0, 3, 0);
        FOR(c, j ? 1 : 1 + (i % 3 == 0) * 2) { Ent *e = spawn(ty[j], q + rndDir() * (j ? 0 : 2.f), hp[j] * (1 + zi * .12f), rad[j]); e->node = n; if (j == 2) e->a = rnd() * 6; }
    }
    FOR(i, zi == 4 ? 10 : g_nn * 2) { vec3 q = zi == 4 ? freeAt(1, 3) : freeAt(i % g_nn, 2); spawn(i % 3 == 2 ? E_NANO : E_CELL, q, 1, .5f); }
    g_state = ST_PLAY; g_stT = 0; g_song = zi; g_fade = 0; g_tension = 0; g_deep = 1; say2(V_ZONE + zi, z.name, 5);
}
static void newGame() { Player &p = g_pl; memset(&p, 0, sizeof p); p.hull = 100; p.energy = 100; p.lamp = true; }
static vec3 dirOf(float yaw, float pitch) { return vec3(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)); }

static void avoid(Ent &e, float dt) { float s = samp(g_w, e.p + norm(e.v) * 2.f); if (s < e.r + 2) e.v += grad(g_w, e.p, 1.5f) * ((e.r + 2 - s) * 22 * dt); s = samp(g_w, e.p); if (s < e.r * .7f) e.p += grad(g_w, e.p, 1.5f) * (e.r * .7f - s); }
static void steer(Ent &e, vec3 dir, float sp, float acc, float dt) { e.v += (dir * sp - e.v) * mn(acc * dt, 1); avoid(e, dt); e.p += e.v * dt; if (len(e.v) > .3f) e.d = norm(mix(e.d, norm(e.v), mn(dt * 5, 1))); }

static void updEnemy(Ent &e, float dt, float &ten) {
    Player &p = g_pl; vec3 to = p.p - e.p; float l = len(to); to = to * (1 / (l + .01f)); if (l > 150) return;
    e.t += dt; e.a += dt; e.flash = mx(0, e.flash - dt * 5); e.seen -= dt; if (e.stun > 0) { e.stun -= dt; e.v = e.v * (1 - dt * 2); e.p += e.v * dt; e.flash = mx(e.flash, .3f * rnd()); return; }
    float see = (p.lamp ? 36 : 17) * (g_diff == 2 ? 1.25f : 1) * (p.boost > .5f ? 1.3f : 1); bool act = g_state == ST_PLAY && p.inv < 1.5f;
    if (!act && e.st) e.st = 0;
    switch (e.type) {
    case E_VIPER:
        if (!e.st) { steer(e, norm(e.home + vec3(cosf(e.a * .4f + e.hp), sinf(e.a * .23f) * .4f, sinf(e.a * .4f + e.hp)) * 9.f - e.p), 4, 2, dt); if (act && l < see && los(e.p, p.p)) aggro(e.p, 14), e.st = 1, e.t = 0; }
        else if (e.st == 1) { vec3 s = cross(to, vec3(0, 1, 0)) * sinf(e.a * 3 + e.home.x) * .5f; steer(e, norm(to + s), 13.5f, 3, dt); ten = mx(ten, .55f); if (l < 2.6f) { hurt(7, e.p); sfx3(S_BITE, e.p, 1, 1.3f); e.st = 2; e.t = 0; } if (l > 75) e.st = 0; }
        else { steer(e, norm(rndDir() * .5f - to), 11, 3, dt); if (e.t > 1.3f) e.st = 1; }
        break;
    case E_ANGLER:
        if (!e.st) { e.p.y += sinf(e.a) * dt * .3f; if (l < 45) e.d = norm(mix(e.d, to, dt * .8f)); if (act && l < 19 && los(e.p, p.p)) { e.st = 1; e.t = 0; sfx3(S_ROAR, e.p, .8f, 2); } }
        else if (e.st == 1) { ten = mx(ten, .7f); steer(e, to, e.t < .35f ? 1.f : 20.f, 4, dt); if (l < 3.6f) { hurt(24, e.p); sfx3(S_BITE, e.p, 1.4f, .7f); e.st = 2; e.t = 0; } if (e.t > 2.4f) e.st = 2, e.t = 0; }
        else { steer(e, norm(vec3(0, .1f, 0) - to), 4, 2, dt); if (e.t > 2) { e.st = l < 45 ? 1 : 0; e.t = 0; } }
        break;
    case E_JELLY: {
        vec3 h = e.home + vec3(sinf(e.a * .13f) * 6, sinf(e.a * .21f) * 7, cosf(e.a * .11f) * 6); e.v += (norm(h - e.p) * (.5f + 1.2f * mx(0, sinf(e.a * 1.6f))) - e.v) * dt; avoid(e, dt); e.p += e.v * dt;
        if (l < 4.2f) { ten = mx(ten, .3f); if (p.inv <= 0) { hurt(12, e.p); p.energy = mx(0, p.energy - 15); sfx3(S_ZAP, e.p); burst((e.p + p.p) * .5f, vec3(.6f, 1.6f, 3), 20, 9, .12f, .4f); } } break; }
    case E_SQUID:
        if (!e.st) { steer(e, norm(e.home + vec3(cosf(e.a * .3f), .3f * sinf(e.a * .5f), sinf(e.a * .3f)) * 12.f - e.p), 3, 1, dt); if (act && l < see * 1.15f && los(e.p, p.p)) e.st = 1, e.t = 0; }
        else { ten = mx(ten, .6f); vec3 s = cross(to, vec3(0, 1, 0)) * (hf((int)(e.a * .4f), (int)e.home.x) > .5f ? 1.f : -1.f); steer(e, norm(s * .8f + to * cl((l - 20) * .2f, -1, 1)), 9, 2, dt); e.d = norm(mix(e.d, to, .4f));
            e.cd -= dt; if (e.cd < 0 && l < 42 && los(e.p, p.p)) { Ent *o = spawn(E_SHOT, e.p + to * 2.f, 9, .4f); o->v = norm(to + p.v * (l / 26 / (l + 1))) * 26.f; sfx3(S_SHOT, e.p, .8f); e.cd = e.node % 3 < 2 ? .28f : 1.7f; e.node++; }
            if (e.flash > .9f && rnd() < .3f) { FOR(i, 9) fx(e.p, rndDir() * 3, 1.6f, vec3(.004f, .003f, .01f), 4, 1, 1.4f); e.v = s * 24; } if (l > 80) e.st = 0; } break;
    case E_GUARD:
        if (!e.st) { steer(e, norm(e.home + vec3(cosf(e.a * .2f), .15f * sinf(e.a * .7f), sinf(e.a * .2f)) * 8.f - e.p), 2, 1, dt); if (act && l < see * 1.1f && los(e.p, p.p)) { e.st = 1; e.t = 0; sfx3(S_BLIP, e.p, 1, .5f); } }
        else { ten = mx(ten, .8f); steer(e, norm(to * cl((l - 16) * .2f, -1, 1) + vec3(0, .4f * sinf(e.a), 0)), 5, 1.5f, dt); e.d = norm(mix(e.d, to, dt * 4)); if (e.t > 2.2f && e.t - dt <= 2.2f) sfx3(S_BLIP, e.p, 1, .35f);
            if (e.t > 3) { if (los(e.p, p.p) && l < 50) { FOR(i, 5) { Ent *o = spawn(E_SHOT, e.p + e.d * 1.5f, 10, .4f); o->st = 1; o->v = norm(e.d + rndDir() * .09f * (float)i) * (34.f + i * 2); } sfx3(S_SHOT, e.p, 1.2f, .5f); e.v = to * -9.f; } e.t = 0; } if (l > 85) e.st = 0; } break;
    case E_MINE: e.p.y = e.home.y + sinf(e.a * .6f) * .4f; if (e.st < 2 && l < 6.5f && act) e.st = 2, e.t = 0, e.cd = 0; if (e.st == 2) { ten = mx(ten, .4f); e.cd -= dt; if (e.cd < 0) sfx3(S_BEEP, e.p, 1.5f), e.cd = .16f; if (e.t > .8f) { vec3 q = e.p; e.type = 0; explode(q, 10, 60, true); } } break;
    }
}

static void updLeviathan(float dt) {
    auto &L = g_lv; Player &p = g_pl; if (!L.on) return; L.t += dt; L.flash = mx(0, L.flash - dt * 4); FOR(i, LCORE) L.cflash[i] = mx(0, L.cflash[i] - dt * 4); vec3 to = p.p - L.p[0]; float l = len(to); to = to * (1 / (l + .1f));
    float sp = 15, turn = .7f, jaw = .08f; vec3 want = L.d;
    if (L.scripted) { sp = 21; turn = 0; if (L.t > 19) L.on = false; L.d.y = sinf(L.t * .4f) * .12f; }
    else if (L.dead > 0) {
        L.dead += dt; sp = 4; want = vec3(L.d.x, -.6f, L.d.z); jaw = .7f; if (rnd() < dt * 7) { vec3 q = L.p[rndi() % LSEG] + rndDir() * 2.f; burst(q, vec3(1, .3f, .8f) * 3, 30, 12, .5f, 1.5f); fx(q, 0, 1, vec3(1, .5f, .9f), .6f, 4, 24); g_wave = q; g_waveR = 0; g_waveS = 1; fx(q, 0, 2, 1, .7f, 5, 9); sfx3(S_BOOM, q, 1, rnd(.6f, 1)); p.shake = .6f; }
        if (L.dead > 7 && g_state == ST_PLAY) { g_state = ST_WIN; g_stT = 0; g_song = 5; say(V_WIN); p.score += 5000 + mx(0, 3600 - p.time) * 2; }
    } else {
        bool hard = !L.cores; vec3 c(WS.x / 2, 98, WS.z / 2);
        if (g_state != ST_PLAY) L.st = 0;
        if (L.st == 0) { float a = L.t * .32f + L.wave; vec3 g = c + vec3(cosf(a) * 66, sinf(a * 1.7f) * 24, sinf(a) * 66); want = norm(g - L.p[0]); L.spit -= dt; jaw = .15f;
            if (L.spit < 0 && L.t > 2 && l < 95 && g_state == ST_PLAY) { L.spit = hard ? .8f : 1.5f; Ent *o = spawn(E_ORB, L.p[0] + L.d * 6.f, 12, .8f); o->v = norm(to + rndDir() * .35f) * 13.f; sfx3(S_SHOT, o->p, 1.6f, .4f); }
            if (L.t > (hard ? 4.5f : 7.5f) && g_state == ST_PLAY) { L.st = 1; L.t = 0; L.wave++; g_wave = L.p[0]; g_waveR = 0; g_waveS = 1.6f; sfx(S_ROAR, 1.2f, 1); p.shake = mn(1, p.shake + .35f); if (L.wave % 3 == 0) FOR(i, 3 + g_diff) { Ent *v = spawn(E_VIPER, c + rndDir() * 50.f, 18, .8f); v->st = 1; } } }
        else if (L.st == 1) { sp = 7; turn = 2.6f; want = to; jaw = .75f; if (L.t > 1.5f) L.st = 2, L.t = 0; }
        else { sp = hard ? 38 : 33; turn = .55f; want = norm(to + p.v * .012f); jaw = .85f; if (L.t > 3 || (L.t > .8f && dot(to, L.d) < -.2f)) L.st = 0, L.t = 0, L.spit = 2; }
        float w = samp(g_w, L.p[0] + L.d * 9.f); if (w < 9) want = norm(want + grad(g_w, L.p[0] + L.d * 5.f, 3) * ((9 - w) * .3f)), turn = 2.4f; if (L.p[0].y < 70) want.y += .5f;
        g_tension = 1;
        if (g_state == ST_PLAY) { if (dist(p.p, L.p[0] + L.d * 3.f) < 5.5f) { hurt(L.st == 2 ? 32 : 14, L.p[0]); if (p.inv > .3f) sfx(S_BITE, 1.3f, .5f); } for (int i = 1; i < LSEG; i++) if (dist(p.p, L.p[i]) < 3.6f * segS(i)) { hurt(9, L.p[i]); p.p = L.p[i] + norm(p.p - L.p[i]) * (3.6f * segS(i)); } }
    }
    L.d = norm(L.d + (want - L.d * dot(want, L.d)) * mn(turn * dt, .5f)); L.p[0] += L.d * (sp * dt); L.p[0] += cross(L.d, vec3(0, 1, 0)) * (sinf(g_time * 2.2f) * dt * 3); L.jaw += (jaw - L.jaw) * mn(1, dt * 5); levBody();
}
static bool hitLev(vec3 q, float dmg) {               // Treffer auf den Leviathan pruefen
    auto &L = g_lv; if (!L.on || L.scripted || L.dead > 0) return false;
    FOR(i, LCORE) if (L.core[i] > 0 && dist(q, coreP(i)) < 2.2f) { L.core[i] -= dmg; L.cflash[i] = 1; g_hitMark = .25f; sfx3(S_HIT, q, 1.2f, 1.4f); if (L.core[i] <= 0) { L.cores--; vec3 c = coreP(i); explode(c, 6, 31, false); burst(c, vec3(1, .3f, .8f) * 3, 70, 15, .5f, 1.6f); sfx(S_ROAR, 1.2f, 1.3f); g_pl.score += 500; if (!L.cores) say2(-1, "ITS HIDE IS BROKEN: AIM FOR THE HEAD", 6); spawn(E_NANO, c, 1, .5f); } return true; }
    if (dist(q, L.p[0] + L.d * 2.5f) < 4.6f) { if (L.cores) sfx3(S_THUD, q, 1, .7f); else { L.hp -= dmg; L.flash = 1; g_hitMark = .25f; sfx3(S_HIT, q, 1, .8f); if (L.hp <= 0) { L.dead = .01f; g_hitMark = 1; g_wave = L.p[0]; g_waveR = 0; g_waveS = 2; sfx(S_ROAR, 1.5f, .7f); say2(-1, "IT IS OVER", 5); FOR(i, COUNT(g_en)) if (g_en[i].type == E_VIPER || g_en[i].type == E_ORB) g_en[i].type = 0; } } return true; }
    for (int i = 1; i < LSEG; i++) if (dist(q, L.p[i]) < 2.6f * segS(i)) { sfx3(S_THUD, q, .7f, .8f); return true; }
    return false;
}

static void shootTorp(vec3 from) { Ent *e = spawn(E_TORP, from, 1, .3f); e->d = norm(g_aim - from); e->v = e->d * 58.f + g_pl.v * .5f; }
static void updShots(Ent &e, float dt) {
    Player &p = g_pl; e.t += dt; vec3 o = e.p; e.a += dt;
    if (e.type == E_TORP) {
        if (p.up[U_HOMING]) { float b = .82f; vec3 w(0); FOR(i, COUNT(g_en)) { Ent &t = g_en[i]; if (t.type >= E_VIPER && t.type <= E_MINE) { vec3 d = t.p - e.p; float l = len(d), k = dot(d, e.d) / (l + .01f); if (l < 45 && k > b) b = k, w = d * (1 / l); } } if (g_lv.on && !g_lv.scripted) FOR(i, LCORE + 1) if (i == LCORE ? !g_lv.cores : g_lv.core[i] > 0) { vec3 d = (i == LCORE ? g_lv.p[0] : coreP(i)) - e.p; float l = len(d), k = dot(d, e.d) / l; if (l < 60 && k > b) b = k, w = d * (1 / l); } if (b > .82f) { e.d = norm(e.d + w * (dt * 6)); e.v = e.d * len(e.v); } }
        e.p += e.v * dt; fx(o, rndDir() * .4f, .16f, vec3(.3f, .9f, 1.2f), .35f); if (rnd() < .5f) fx(o, rndDir() * .6f + vec3(0, .8f, 0), rnd(.04f, .1f), vec3(.4f, .5f, .55f), 1.2f, 2);
        float dmg = 20; bool hit = solid(e.p) < .15f;
        FOR(k, 2) { vec3 q = mix(o, e.p, k * .5f + .5f); if (hit) break; FOR(i, COUNT(g_en)) { Ent &t = g_en[i]; if (((t.type >= E_VIPER && t.type <= E_MINE) || t.type == E_ORB) && dist(q, t.p) < t.r + .7f) { if (t.type == E_ORB) t.hp = 0; else hitEnt(t, dmg); hit = true; break; } } if (!hit) hit = hitLev(q, dmg); }
        if (hit) { FOR(i, 9) fx(e.p, rndDir() * 6, .14f, vec3(.5f, 1.2f, 1.6f), .5f); fx(e.p, 0, 1.6f, vec3(.5f, 1.4f, 2), .18f); sfx3(S_BOOM, e.p, .35f, 2.2f); e.type = 0; } else if (e.t > 2.2f) e.type = 0;
    } else {
        if (e.type == E_ORB) { vec3 to = norm(p.p - e.p); e.v += (to * 17.f - e.v) * mn(1, dt * 1.1f); fx(e.p, rndDir(), .5f, vec3(1.4f, .2f, .8f), .5f); if (e.hp <= 0) { explode(e.p, 4, 12, false); e.type = 0; return; } }
        else fx(e.p, rndDir() * .3f, .22f, e.st ? vec3(1.5f, .7f, .15f) : vec3(1.4f, .2f, .6f), .25f);
        e.p += e.v * dt; if (dist(e.p, p.p) < 1.7f + e.r) { hurt(e.hp, e.p); burst(e.p, vec3(1.5f, .4f, .5f), 14, 7, .2f, .5f); e.type = 0; } else if (samp(g_w, e.p) < .1f || e.t > (e.type == E_ORB ? 7 : 3.5f)) { burst(e.p, vec3(1, .3f, .4f), 6, 4, .15f, .4f); e.type = 0; }
    }
}
static void sonar() { Player &p = g_pl; p.sonCd = 2.4f; p.energy -= 8; g_son = 0; g_sonP = p.p; sfx(S_PING, 1); if (!p.up[U_SILENT]) aggro(p.p, 30); }

static void updPlayer(float dt) {
    Player &p = g_pl; vec3 f = dirOf(p.yaw, p.pitch), r = norm(cross(f, vec3(0, 1, 0))), a(0); float maxE = 100.f + p.up[U_ENERGY] * 50, maxH = 100.f + p.up[U_HULL] * 50;
    p.yaw -= g_mdx * .0022f * g_sens; p.pitch = cl(p.pitch - g_mdy * .0022f * g_sens, -1.4f, 1.4f);
    float fw = (float)(g_key['W'] || g_key[VK_UP]) - (float)(g_key['S'] || g_key[VK_DOWN]), sd = (float)(g_key['D'] || g_key[VK_RIGHT]) - (float)(g_key['A'] || g_key[VK_LEFT]), up = (float)g_key[VK_SPACE] - (float)(g_key['C'] || g_key[VK_CONTROL]);
    a = f * fw + r * (sd * .8f) + vec3(0, up * .8f, 0); bool bo = g_key[VK_SHIFT] && p.energy > 1 && dot(a, a) > .1f; if (dot(a, a) > 1) a = norm(a);
    p.boost += ((bo ? 1.f : 0) - p.boost) * mn(1, dt * 6); if (bo) p.energy -= 13 * dt;
    p.v += a * (dt * 30 * (1 + p.boost * .95f) * (p.up[U_SPEED] ? 1.25f : 1)); p.v = p.v * (1 / (1 + 2.3f * dt)); vec3 o = p.p; p.p += p.v * dt;
    p.thr += (sat(len(a) * .6f + p.boost * .5f) - p.thr) * mn(1, dt * 5); g_engine = p.thr; p.prop += dt * (3 + p.thr * 34);
    p.roll += (cl(sd * .3f + g_mdx * .012f, -.6f, .6f) - p.roll) * mn(1, dt * 4);
    FOR(k, 3) { float d = solid(p.p); if (d < 1.75f) { vec3 n = solidN(p.p); p.p += n * (1.75f - d); float i = -dot(p.v, n); if (i > 0) { p.v += n * (i * 1.25f); if (i > 13 && p.inv <= 0) { hurt((i - 11) * 1.3f, p.p - n); FOR(j, 8) fx(p.p - n * 1.6f, rndDir() * 3 + n * 2, .7f, vec3(g_f.sand.x, g_f.sand.y, g_f.sand.z) * .08f, 1.6f, 1, .8f); } } } }
    if (p.zone == 0 && p.p.y > 190) p.v.y -= (p.p.y - 190) * dt * 14; p.p.x = cl(p.p.x, 6, WS.x - 6); p.p.z = cl(p.p.z, 6, WS.z - 6); (void)o;
    p.energy = mn(maxE, p.energy + dt * (bo ? 0 : p.up[U_REGEN] ? 12 : 7.5f)); p.cd -= dt; p.sonCd -= dt; p.empCd -= dt; p.inv -= dt;
    if (p.zone == 2) FOR(i, g_nst) if (dist(p.p, g_st[i].p + vec3(0, 9 * g_st[i].s, 0)) < 8) p.energy = mn(maxE, p.energy + dt * 28);
    // Zielpunkt: Fels oder Gegner unter dem Fadenkreuz
    vec3 cf = g_cam.f; float d = march(g_cam.p, cf, 140), best = d; g_aimE = false;
    FOR(i, COUNT(g_en)) { Ent &e = g_en[i]; if (e.type < E_VIPER || e.type > E_MINE) continue; vec3 q = e.p - g_cam.p; float t = dot(q, cf); if (t > 6 && t < best && len(q - cf * t) < e.r + .5f + t * .012f) best = t, g_aimE = true; }
    if (g_lv.on && !g_lv.scripted) FOR(i, LCORE) if (g_lv.core[i] > 0) { vec3 q = coreP(i) - g_cam.p; float t = dot(q, cf); if (t > 6 && t < best && len(q - cf * t) < 2.5f) best = t, g_aimE = true; }
    g_aim = g_cam.p + cf * mx(best, 14);
    if (g_key[VK_LBUTTON] && p.cd <= 0 && p.energy >= 5) { p.cd = .24f; p.energy -= 4.5f; vec3 m = p.p + f * 2.2f - vec3(0, .8f, 0); if (p.up[U_TWIN]) shootTorp(m + r * .7f), shootTorp(m - r * .7f); else shootTorp(m + r * (p.side++ & 1 ? .4f : -.4f)); sfx(S_TORP, .55f, rnd(.9f, 1.1f)); p.v += f * -1.2f; aggro(p.p, 16); }
    if ((g_hit['E'] || g_hit[VK_RBUTTON]) && p.sonCd <= 0 && p.energy >= 8) sonar();
    if (g_hit['V']) g_fpv = !g_fpv;
    if (g_hit['F']) p.lamp = !p.lamp, sfx(S_UI, 1, p.lamp ? 1 : .7f);
    float ec = p.up[U_EMP] ? 22 : 45.f; if (g_hit['Q'] && p.empCd <= 0) { if (p.energy >= ec) { p.empCd = 1.5f; p.energy -= ec; g_empR = 0; g_empP = p.p; sfx(S_EMP, 1.1f); p.shake = .4f; g_wave = p.p; g_waveR = 0; g_waveS = 1.3f; fx(p.p, 0, 1, vec3(.4f, 1, 1.6f), .7f, 4, p.up[U_EMP] ? 50 : 34); } else say2(V_ENERGY, "ENERGY LOW", 2); }
    if (g_empR >= 0) { float o2 = g_empR; g_empR += dt * 45; FOR(i, COUNT(g_en)) { Ent &e = g_en[i]; float d2 = dist(e.p, g_empP); if (d2 >= o2 && d2 < g_empR) { if (e.type >= E_VIPER && e.type <= E_MINE) { e.stun = 3; e.v = norm(e.p - g_empP) * 9; hitEnt(e, 38); } else if (e.type == E_SHOT || e.type == E_ORB) e.type = 0; } } if (g_empR > (p.up[U_EMP] ? 34 : 23)) g_empR = -1; }
    if (g_son >= 0) { float o2 = g_son; g_son += dt * 62; FOR(i, COUNT(g_en)) { Ent &e = g_en[i]; float d2 = dist(e.p, g_sonP); if (e.type && d2 >= o2 && d2 < g_son) { e.seen = 11; if (e.type == E_ECHO) sfx3(S_BLIP, e.p, 1.6f); } } if (g_son > 170) g_son = -1; }
    if (p.thr > .3f && rnd() < p.thr * dt * 50) fx(p.p - f * 3.1f + rndDir() * .5f, f * -3.f + rndDir() + vec3(0, 1, 0), rnd(.03f, .1f), vec3(.4f, .55f, .6f), 1.6f, 2);
    // Propeller wirbelt Sediment auf
    { vec3 q = p.p + f * rnd(2, 12); float h = march(q, vec3(0, -1, 0), 14); if (h < 13 && rnd() < p.thr * (14 - h) * dt * 8) fx(q + vec3(rnd(-1, 1), .3f - h, rnd(-1, 1)), p.v * .35f + vec3(rnd(-2, 2), rnd(.8f, 2.6f), rnd(-2, 2)), rnd(.8f, 1.8f), hex(g_z->sand) * 2.f, rnd(1.6f, 3.4f), 6, 1); }
    p.hull = mn(p.hull, maxH); p.time += dt;
}

static void updWorld(float dt) {
    g_waveR += dt * 45;
    Player &p = g_pl; float ten = 0;
    FOR(i, COUNT(g_en)) { Ent &e = g_en[i]; if (!e.type) continue;
        if (e.type <= E_MINE) updEnemy(e, dt, ten); else if (e.type >= E_TORP) updShots(e, dt);
        else {                                               // Fundstuecke
            e.a += dt; e.seen -= dt; float l = dist(e.p, p.p), k = p.up[U_MAGNET] ? 1.5f : 1; if (g_state != ST_PLAY) continue;
            if (e.type != E_ECHO && l < (p.up[U_MAGNET] ? 26 : 8)) e.p += (p.p - e.p) * mn(1, dt * 3.5f); else if (e.type == E_ECHO) { e.t += dt; if (e.t > cl(l * .035f, .25f, 3) && l < 90) e.t = 0, sfx3(S_BLIP, e.p, .8f, .75f); }
            if (l < 3.1f + e.r * 1.4f) {
                if (e.type == E_CELL) p.energy = mn(100.f + p.up[U_ENERGY] * 50, p.energy + 35 * k), sfx(S_PICK, .7f, 1.2f), burst(e.p, vec3(.3f, 1, 1.6f), 14, 5, .15f, .6f);
                else if (e.type == E_NANO) p.hull = mn(100.f + p.up[U_HULL] * 50, p.hull + 22 * k), sfx(S_PICK, .7f, .9f), burst(e.p, vec3(.3f, 1.6f, .5f), 14, 5, .15f, .6f);
                else { g_wave = e.p; g_waveR = 0; g_waveS = .6f; p.echoes++; p.score += 1000; sfx(S_PICK, 1, .5f); sfx(S_WHALE, .7f); burst(e.p, vec3(.4f, 1.6f, 1.3f), 50, 9, .25f, 1.4f); g_log = g_logText[p.zone * 3 + p.echoes - 1]; g_logT = 15; g_logN = 0;
                    if (p.echoes == 3) { g_gateOpen = true; say2(V_GATE, "ALL ECHOES RECOVERED: THE SEAL IS OPEN", 7); sfx3(S_GATE, g_gate, 3); p.shake = .4f; } else say2(V_ECHO, p.echoes == 1 ? "ECHO RECOVERED: 1 OF 3" : "ECHO RECOVERED: 2 OF 3"); }
                e.type = 0; } }
    }
    updLeviathan(dt); if (!(g_lv.on && !g_lv.scripted)) g_tension += (ten - g_tension) * dt * (ten > g_tension ? 1.5f : .25f);
    FOR(i, COUNT(g_fx)) { Fx &f = g_fx[i]; if (f.t > 0) { f.t -= dt; f.p += f.v * dt; f.v = f.v * (1 - mn(1, dt * 1.6f)); f.s += f.grow * dt; if (f.type == 2) f.v.y += dt * 3; } }
    if (g_state != ST_PLAY) return;
    if (p.zone == 0 && p.time > 24 && p.time - dt <= 24) { vec3 d = norm(vec3(cosf(p.yaw), 0, -sinf(p.yaw)) * -1.f); vec3 c = p.p + dirOf(p.yaw, 0) * 38.f; c.y = cl(p.p.y + 14, 140, 196); levInit(c - d * 170.f, d); g_lv.scripted = true; say2(V_BIO, "WARNING: MASSIVE BIOLOGICAL SIGNATURE", 6); }
    if (g_lv.on && g_lv.scripted && g_lv.t > 5 && g_lv.t - dt <= 5) sfx(S_ROAR, .8f, .8f), p.shake = .5f;
    if (p.zone == 4 && !g_lv.on && g_stT > 9 && p.p.y < 150) { levInit(vec3(WS.x / 2, 70, WS.z / 2 - 60), vec3(0, .3f, .95f)); g_song = 6; sfx(S_ROAR, 1.5f, .8f); p.shake = .8f; say2(V_BIO, "SHE IS AWAKE. DESTROY THE FIVE CORES", 7); }
    // Siegel: Barriere oder Durchgang
    if (p.zone < 4) { vec3 d = p.p - g_gate; float h = sqr(d.x * d.x + d.z * d.z); if (h < 12 && d.y < 3) { if (!g_gateOpen) { p.p.y = g_gate.y + 3; if (p.v.y < 0) { if (p.v.y < -4) { sfx(S_ZAP, .6f); say2(-1, "SEAL LOCKED: RECOVER THREE ECHOES", 3); } p.v.y = 6; } } else if (d.y < -4) { g_state = ST_DIVE; g_stT = 0; sfx(S_EMP, .8f, .6f); } } }
}

static void updCamera(float dt) {
    Player &p = g_pl; static float yaw, pit, dst = 8; vec3 f = dirOf(p.yaw, p.pitch), up = norm(vec3(0, 1, 0) - f * f.y); (void)yaw; (void)pit;
    vec3 a = p.p + up * 3.1f; float want = 10.5f + p.boost * 1.6f, d = 0; while (d < want && solid(a - f * d) > .55f) d += .25f; dst += (mn(d, want) - dst) * mn(1, dt * (d < dst ? 18 : 3));
    p.shake = mx(0, p.shake - dt * 1.3f); float s = p.shake * p.shake * .5f; g_cam.p = (g_fpv ? p.p + up * .5f + f * 1.4f : a - f * mx(dst, .3f)) + vec3(sinf(g_time * 41), sinf(g_time * 37 + 1), sinf(g_time * 43 + 2)) * s;
    g_cam.f = f; g_cam.u = norm(up + cross(f, up) * (p.roll * .12f + s * .1f * sinf(g_time * 31))); g_cam.fov = 1.12f + p.boost * .16f; g_ear = p.p; g_earR = norm(cross(f, vec3(0, 1, 0)));
}

// ---- alles in die Zeichenlisten eintragen ----
static mat4 at(const mat4 &m, vec3 p, float ax = 0, int axis = 0) { return mul(m, ax != 0 ? mul(trans(p), rot(axis, ax)) : trans(p)); }
static void drawLev() {
    auto &L = g_lv; if (!L.on) return; float fl = L.flash * .6f; mat4 h = orient(L.d, vec3(0, 1, 0), L.p[0]); vec4 c(1, 1, 1, L.scripted ? 0 : .5f); float gl = L.cores ? 0 : .12f + .1f * sinf(g_time * 9);
    draw(M_LHEAD, at(h, vec3(0), -L.jaw * .3f), vec4(0, 0, 0, fl + gl), c); draw(M_LJAW, at(h, vec3(0, -.2f, .4f), L.jaw * .55f), vec4(0, 0, 0, fl + gl), c);
    light(L.p[0] + L.d * 5.f + vec3(0, 1, 0), 28, vec3(1, .2f, .1f) * (L.st == 1 ? 40.f : 14.f)); if (L.jaw > .4f && !L.scripted) light(L.p[0] + L.d * 3.f, 18, vec3(1, .2f, .7f) * 20);
    for (int i = 1; i < LSEG; i++) { vec3 d = norm(L.p[i - 1] - L.p[i + 1]); draw(M_LSEG, orient(d, vec3(sinf(g_time * 1.4f - i * .4f) * .15f, 1, 0), L.p[i], segS(i)), vec4(0, 0, 0, fl * .4f), c); }
    draw(M_LTAIL, orient(norm(L.p[LSEG - 1] - L.p[LSEG]), vec3(0, 1, 0), L.p[LSEG], .8f), vec4(1, g_time * 3, .9f, 0), c);
    if (!L.scripted) FOR(i, LCORE) if (L.core[i] > 0) { vec3 q = coreP(i); float s = 1.35f + .12f * sinf(g_time * 6 + i); draw(M_CORE, trans(q, s), vec4(0, 0, 0, L.cflash[i] * 2), c); light(q, 26, vec3(1, .25f, .6f) * 26); part(q, 4.5f, vec3(.5f, .1f, .28f), 0, .9f); }
}
static void drawShip(vec3 p, vec3 f, vec3 up, float prop, float thr) {
    mat4 m = orient(f, up, p); bool out = !g_fpv || g_state != ST_PLAY; g_volume = out ? 1 : .2f; if (out) draw(M_SUB, m, vec4(0, 0, 0, g_pl.inv > .1f && g_damage > .1f ? g_damage * .4f : 0), vec4(1, 1, 1, 1)); if (out) draw(M_PROP, at(m, vec3(0, 0, -2.8f), prop, 2), vec4(0, 0, 0, 0), vec4(1, 1, 1, 1));
    vec3 lp = xf(m, vec3(0, -.42f, 2.6f)).v(); g_f.sub = vec4(lp, g_pl.lamp ? 340 * (g_state == ST_PLAY && g_pl.hull < 30 && sinf(g_time * 31) * sinf(g_time * 13) > .35f ? .25f : 1) : 0); g_f.subD = vec4(norm(mix(f, g_state == ST_PLAY ? norm(g_aim - lp) : f, .6f)), .74f);
    light(xf(m, vec3(0, 2.6f, -.8f)).v(), 7, vec3(1, .15f, .1f) * (fmodf(g_time, 1.6f) < .16f ? 5.f : .3f)); light(xf(m, vec3(0, .6f, 5)).v(), 9, vec3(.6f, .75f, .8f) * (g_pl.lamp ? .8f : .2f)); light(xf(m, vec3(1.5f, 5, -6)).v(), 13, vec3(.8f, .9f, 1) * (out ? 5.f : 0)); light(xf(m, vec3(0, 0, -4.5f)).v(), 13, vec3(.3f, .7f, 1) * thr * 1.2f); part(xf(m, vec3(0, 0, -3.1f)).v(), .9f + thr * .3f, vec3(.05f, .16f, .26f) * thr, 0, .9f);
    if (g_pl.lamp && out) FOR(i, 2) part(xf(m, vec3(i ? .62f : -.62f, -.42f, 2.3f)).v(), .5f, vec3(.7f, .65f, .5f), 0, .7f);
}
static void drawWorld() {
    Player &p = g_pl; vec3 f = dirOf(p.yaw, p.pitch), up = norm(vec3(0, 1, 0) - f * f.y); vec3 r = cross(f, up);
    if (g_state == ST_PLAY || g_state == ST_WIN) drawShip(p.p, norm(f + r * (p.roll * -.0f)), norm(up + r * p.roll), p.prop, p.thr); else g_f.sub.w = 0;
    FOR(i, COUNT(g_en)) { Ent &e = g_en[i]; if (!e.type) continue; float l = dist(e.p, g_cam.p); if (l > 125) continue; vec3 u(0, 1, 0); vec4 c(1, 1, 1, .5f), q(0, 0, 0, e.flash); mat4 m = orient(e.d, u, e.p);
        switch (e.type) {
        case E_VIPER: draw(M_VIPER, orient(e.d, u, e.p, 1.35f), vec4(1, e.a * (e.st ? 13 : 6), .4f, e.flash), c); break;
        case E_ANGLER: { float j = e.st == 1 ? .75f : e.st ? .3f : .22f + .06f * sinf(e.a * 1.3f); draw(M_ANGLER, m, vec4(1, e.a * (e.st ? 8 : 2), .5f, e.flash), c); draw(M_AJAW, at(m, vec3(0, -.42f, .1f), j), q, c); vec3 k = xf(m, vec3(0, 1.62f, 2.45f)).v(); light(k, 15, vec3(.4f, 1, .7f) * (9 + 3 * sinf(e.a * 3))); part(k, .9f, vec3(.5f, 1.4f, .9f), 0, .95f); break; }
        case E_JELLY: { vec3 t = hex(g_z->flora[(int)(e.home.x) % 3]); draw(M_JELLY, trans(e.p, 1.5f), vec4(2, e.a * 1.6f + 1.6f, 1, e.flash), vec4(t * 1.2f, .5f)); light(e.p, 14, t * 6); break; }
        case E_SQUID: draw(M_SQUID, m, vec4(4, e.a * 5, .5f, e.flash), c); light(e.p + e.d, 9, vec3(1, .3f, .5f) * 2.5f); break;
        case E_GUARD: { float ch = e.st ? sat((e.t - 1.8f) * .9f) : 0; q.w += ch * .3f; draw(M_GUARD, m, q, c); draw(M_RING, at(at(m, vec3(0), e.a * 1.3f, 0), vec3(0), e.a, 1), vec4(0, 0, 0, e.flash), c); light(e.p + e.d * 1.6f, 14, vec3(1, .5f, .15f) * (3 + ch * 25)); if (ch > 0) part(e.p + e.d * 1.1f, .6f + ch * 1.4f, vec3(1.6f, .7f, .2f) * ch, 0, .9f); break; }
        case E_MINE: draw(M_MINE, m, vec4(0, 0, 0, e.st == 2 && fmodf(e.t, .16f) < .08f ? 1.f : 0), c); draw(M_CHAIN, trans(e.p)); if (e.st == 2) light(e.p, 14, vec3(1, .15f, .1f) * 14); break;
        case E_ECHO: { float b = fmodf(e.a, 1.4f) < .2f ? 1.f : .25f; draw(M_ECHO, mul(trans(e.p + vec3(0, sinf(e.a) * .15f, 0), 1.4f), rot(1, e.a * .5f)), vec4(0, 0, 0, 0), vec4(1, 1, 1, .4f)); light(e.p + vec3(0, 1.5f, 0), 22, vec3(.3f, 1, .85f) * (20 * b)); part(e.p + vec3(0, 1.45f, 0), 1.6f, vec3(.3f, 1.2f, 1) * b, 0, .95f); FOR(k, 40) part(e.p + vec3(0, 2.4f + k * .7f, 0), .9f, vec3(.012f, .075f, .06f) * (1 - k * .025f), 0, .9f); break; }
        case E_CELL: draw(M_CELL, mul(trans(e.p), rot(1, e.a))); light(e.p, 9, vec3(.2f, .8f, 1) * 5); part(e.p, 1.1f, vec3(.1f, .4f, .55f), 0, .9f); break;
        case E_NANO: draw(M_NANO, mul(trans(e.p), rot(1, e.a))); light(e.p, 9, vec3(.2f, 1, .4f) * 5); part(e.p, 1.1f, vec3(.1f, .55f, .2f), 0, .9f); break;
        case E_TORP: draw(M_TORP, orient(e.d, u, e.p, 1.6f)); light(e.p, 14, vec3(.4f, .9f, 1.2f) * 9); part(e.p, .9f, vec3(.5f, 1.3f, 1.7f), 0, .95f); break;
        default: { vec3 k = e.type == E_ORB ? vec3(1.6f, .25f, .9f) : e.st ? vec3(1.8f, .8f, .2f) : vec3(1.7f, .25f, .7f); float s = e.type == E_ORB ? 1.9f : .9f; part(e.p, s, k * 1.5f, 0, .95f); light(e.p, 13, k * 7); } } }
    FOR(i, COUNT(g_fx)) { Fx &x = g_fx[i]; if (x.t > 0) { float a = x.t / x.life; part(x.p, x.s, x.c, x.type, x.type == 1 || x.type == 6 ? a * (x.type == 6 ? .8f * mn(1, (1 - a) * 6) : .8f) : a); } }
    if (!g_worldReady) return;
    if (g_zone < 4) { draw(M_GATE, mul(trans(g_gate), rot(0, PI / 2)), vec4(0, 0, 0, 0), vec4(g_gateOpen ? vec3(.5f, 1.3f, .7f) : vec3(1), 0)); vec3 c = g_gateOpen ? vec3(.1f, .9f, .45f) : vec3(.95f, .18f, .08f); part(g_gate, 9.6f, c * .8f, 3, .95f); light(g_gate + vec3(0, 4, 0), 30, c * 26); if (g_gateOpen) FOR(k, 50) part(g_gate + vec3(0, 3 + k * 1.1f, 0), 2.6f, c * (.05f * (1 - k * .02f)), 0, .9f); }
    FOR(i, g_nst) { Static &s = g_st[i]; draw(s.mesh, mul(trans(s.p, s.s), rot(1, s.yaw)), vec4(0, 0, 0, 0), vec4(s.c, s.mesh == F_POD || s.mesh == F_CRYSTAL ? .2f : 0));
        if (s.mesh == F_VENT && dist(s.p, g_cam.p) < 100) FOR(k, 16) { float t = fmodf(g_time * .22f + k / 16.f + i * .37f, 1); vec3 q = s.p + vec3(sinf(k * 9 + t * 5) * t * 2.2f, 7 * s.s + t * 24, cosf(k * 7 + t * 4) * t * 2.2f); part(q, (.7f + t * 4.5f) * s.s, mix(vec3(.5f, .16f, .05f), vec3(.02f), sat(t * 5)), 1, .7f * (1 - t) * sat(t * 12)); if (k < 5) { t = fmodf(t * 2.7f, 1); part(s.p + vec3(sinf(k * 5 + t * 9), 7 * s.s + t * 13, cosf(k * 3 + t * 7)), .1f, vec3(3, 1.1f, .25f) * (1 - t), 0, .9f); } } }
    // Blasensaeulen aus dem Meeresgrund
    if (g_zone < 2) FOR(s, 14) { static vec3 bp[14]; static int bz = -1; if (bz != g_zone) FOR(i, 14) { bp[i] = floorAt(vec3(70 + hf(i, 5) * (WS.x - 140), g_zone ? g_n[i % g_nn].p.y : 150, 70 + hf(i, 6) * (WS.z - 140))); if (i == 13) bz = g_zone; }
        if (dist(bp[s], g_cam.p) < 90) FOR(k, 26) { float t = fmodf(g_time * (.09f + hf(k, s) * .05f) + hf(k, 9), 1); part(bp[s] + vec3(sinf(k * 7 + g_time * 1.6f) * (.2f + t * 1.4f), t * 42, cosf(k * 5 + g_time * 1.3f) * (.2f + t * 1.4f)), .05f + hf(k, 3) * .13f + t * .08f, vec3(.55f, .8f, .85f), 2, sat((1 - t) * 4)); } }
    // Fischschwaerme und Mantas
    if (g_zone < 3) FOR(s, g_zone ? 4 : 9) { Node &n = g_n[(s * 5 + 1) % g_nn]; vec3 c = n.p + vec3(0, g_zone ? 0 : 22.f + s * 3, 0); if (dist(c, g_cam.p) > 110) continue; float R = n.r * .5f + s, w = g_time * (.16f + s * .013f) + s;
        FOR(i, 46) { float a = w + hf(i, s) * .9f, q = hf(i, s, 1) - .5f, h = hf(i, s, 2) - .5f; vec3 x = c + vec3(cosf(a) * (R + q * 7), h * 6 + sinf(a * 3 + i) * 1.2f, sinf(a) * (R + q * 7)), d = x - p.p; float l = len(d); if (l < 8) x += d * ((8 - l) / (l + .1f)); draw(M_FISH, orient(vec3(-sinf(a), .1f * cosf(a * 3 + i), cosf(a)), vec3(0, 1, 0), x, .8f + hf(i) * .8f), vec4(1, g_time * 11 + i, .16f, 0), vec4(mix(hex(g_z->flora[s % 3]) * 1.3f, vec3(.8f, .95f, 1), g_zone ? .2f : .35f), 0)); } }
    if (!g_zone) FOR(s, 2) {                                 // Buckelwal mit Kalb
        float a = g_whale + g_stT * .06f - s * .16f, R = 40 + s * 9.f; vec3 c(WS.x / 2 + cosf(a) * R, 176 + sinf(a * 2) * 5 - s * 4, WS.z / 2 + sinf(a) * R), d = norm(vec3(-sinf(a), .2f * cosf(a * 2), cosf(a)));
        draw(M_WHALE, orient(d, vec3(cosf(a) * .25f, 1, sinf(a) * .25f), c, s ? .55f : 1.35f), vec4(4, g_time * (s ? 1.9f : 1.2f), s ? 1.2f : 1.5f, 0)); static float song; if (g_time > song) song = g_time + rnd(9, 17), sfx3(S_WHALE, c, 3, rnd(.7f, 1));
    }
    if (g_zone < 2) FOR(s, 3) { float a = g_time * .07f + s * 2.1f, R = 60.f + s * 22; vec3 c(WS.x / 2 + cosf(a) * R, (g_zone ? 110.f : 128.f) + s * 9 + sinf(a * 4) * 5, WS.z / 2 + sinf(a) * R); if (samp(g_w, c) > 3) draw(M_MANTA, orient(norm(vec3(-sinf(a), .1f * cosf(a * 4), cosf(a))), vec3(0, 1, 0), c, 1.5f), vec4(4, g_time * 1.7f + s, 1.7f, 0)); }
    drawLev();
}
